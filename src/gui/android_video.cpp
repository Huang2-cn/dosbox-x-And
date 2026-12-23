/*
 * DOSBox-X Android video bridge.
 *
 * SDL2's Android video backend has no software window framebuffer: every window
 * must be created with SDL_WINDOW_OPENGL and pixels must reach the screen
 * through EGL/GLES. DOSBox-X's "surface" output, however, draws into a plain
 * SDL_Surface. This file bridges the two:
 *
 *   - DBX_Android_GetWindowSurface() hands DOSBox-X an ordinary memory surface
 *     (32-bit ARGB8888) instead of SDL_GetWindowSurface().
 *   - DBX_Android_UpdateWindowSurface[Rect s]() upload that surface into a
 *     streaming SDL_Texture and present it with the SDL2 GLES renderer.
 *   - DBX_Android_DestroyWindow() tears our renderer down before the window
 *     goes away (SDL_DestroyWindow would otherwise free it behind our back).
 *
 * Presentation rules (v0.2):
 *   - The emulator surface is scaled with its aspect ratio preserved.
 *   - Screen taller than the picture (extra height) -> fit width, pinned to top.
 *   - Screen wider than the picture (extra width)   -> fit height, centred.
 *   - The renderer viewport is re-asserted to the real drawable size on every
 *     frame, so the stretch survives resolution changes (rotation, resizing,
 *     app backgrounded and resumed, surface re-creation).
 *
 * This file deliberately does NOT include sdlmain.h, so the SDL_* names are
 * the real SDL functions here.
 */
#include <SDL.h>
#include <SDL_system.h>
#include <jni.h>
#include <stdio.h>
#include <string>
#include <mutex>
#include <condition_variable>
#include <chrono>

static SDL_Window   *g_win  = NULL;
static SDL_Renderer *g_ren  = NULL;
static SDL_Texture  *g_tex  = NULL;
static SDL_Surface  *g_surf = NULL;
static int           g_w = 0, g_h = 0;

/* g_surf carries SDL_DONTFREE (see dbx_android_setup) so that SDL_FreeSurface() calls
 * from DOSBox-X code that believes it holds an ordinary window surface are harmless
 * no-ops, exactly like they are for a real SDL window surface. Our own frees must
 * therefore clear that flag first. */
static void dbx_android_free_surface(SDL_Surface *s)
{
    if (!s) return;
    s->flags &= ~SDL_DONTFREE;
    SDL_FreeSurface(s);
}

static void dbx_android_reset(void)
{
    if (g_ren) SDL_DestroyRenderer(g_ren);
    g_ren = NULL;
    g_tex = NULL;   /* owned by the renderer */
    dbx_android_free_surface(g_surf);
    g_surf = NULL;
    g_win = NULL;
    g_w = g_h = 0;
}

static int dbx_android_setup(SDL_Window *win)
{
    int w = 0, h = 0;

    SDL_GetWindowSize(win, &w, &h);
    if (w <= 0 || h <= 0) return 0;

    if (!g_ren) {
        g_ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
        if (!g_ren) g_ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);
        if (!g_ren) g_ren = SDL_CreateRenderer(win, -1, 0);
        if (!g_ren) {
            fprintf(stderr, "[android_video] SDL_CreateRenderer failed: %s\n", SDL_GetError());
            return 0;
        }
        {
            SDL_RendererInfo info;
            if (SDL_GetRendererInfo(g_ren, &info) == 0)
                fprintf(stderr, "[android_video] renderer=%s flags=0x%x\n",
                        info.name ? info.name : "?", (unsigned)info.flags);
        }
        SDL_SetRenderDrawColor(g_ren, 0, 0, 0, 255);
    }

    if (!g_tex || g_w != w || g_h != h) {
        if (g_tex) SDL_DestroyTexture(g_tex);
        g_tex = SDL_CreateTexture(g_ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, w, h);
        if (!g_tex) {
            fprintf(stderr, "[android_video] SDL_CreateTexture %dx%d failed: %s\n", w, h, SDL_GetError());
            return 0;
        }
        g_w = w; g_h = h;
        fprintf(stderr, "[android_video] texture %dx%d created\n", w, h);
    }

    if (!g_surf || g_surf->w != w || g_surf->h != h) {
        dbx_android_free_surface(g_surf);
        g_surf = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
        if (!g_surf) {
            fprintf(stderr, "[android_video] SDL_CreateRGBSurfaceWithFormat failed: %s\n", SDL_GetError());
            return 0;
        }
        /* Mark it like a genuine SDL window surface. DOSBox-X's self-drawn GUIs take
         * the surface returned by SDL_GetWindowSurface() (== g_surf) and call
         * SDL_FreeSurface() on it when they close (see sdl_gui.cpp UI_Shutdown());
         * for a real window surface that call is a no-op because of SDL_DONTFREE.
         * Without the flag the GUI frees g_surf behind our back and the next resize
         * frees it again -> double free -> Scudo abort ("invalid chunk state"). */
        g_surf->flags |= SDL_DONTFREE;
        SDL_FillRect(g_surf, NULL, 0);
        fprintf(stderr, "[android_video] surface %dx%d created\n", w, h);
    }

    return 1;
}

extern "C" SDL_Surface *DBX_Android_GetWindowSurface(SDL_Window *win)
{
    if (!win) return NULL;
    if (win != g_win) {
        /* A new window: the previous one (and its renderer) is already gone. */
        g_ren = NULL; g_tex = NULL; g_surf = NULL; g_w = g_h = 0;
        g_win = win;
    }
    if (!dbx_android_setup(win)) return NULL;
    return g_surf;
}

/* Real size in pixels of the surface we are presenting to. Can change at any
 * moment: rotation, split-screen / freeform resize, resume from background. */
static int dbx_android_drawable_size(int *dw, int *dh)
{
    *dw = 0; *dh = 0;
    if (g_win) SDL_GL_GetDrawableSize(g_win, dw, dh);   /* patched SDL2: ANativeWindow size */
    if (*dw <= 0 || *dh <= 0) SDL_GetWindowSize(g_win, dw, dh);
    if (*dw <= 0 || *dh <= 0) return 0;
    return 1;
}

static int dbx_android_present(void)
{
    int dw = 0, dh = 0;
    int tw, th;
    SDL_Rect full, dst;

    if (!g_win || !g_ren || !g_tex || !g_surf) return -1;
    if (!dbx_android_drawable_size(&dw, &dh)) return -1;

    /* SDL resets the renderer viewport whenever it believes the window was
     * resized (DOSBox-X's SDL_SetWindowSize, rotation, restore, ...). Put the
     * viewport back to the full drawable on every frame, so the picture is
     * always stretched across the real surface no matter what happened before. */
    full.x = 0; full.y = 0; full.w = dw; full.h = dh;
    SDL_RenderSetViewport(g_ren, &full);

    if (SDL_UpdateTexture(g_tex, NULL, g_surf->pixels, g_surf->pitch) != 0) {
        fprintf(stderr, "[android_video] SDL_UpdateTexture failed: %s\n", SDL_GetError());
        return -1;
    }

    /* Aspect-preserving stretch of the whole emulator surface:
     *   screen taller than picture (extra height) -> fit width, pin to top;
     *   screen wider  than picture (extra width)  -> fit height, centre horizontally. */
    tw = g_surf->w;
    th = g_surf->h;
    if (tw <= 0 || th <= 0) return -1;

    if ((Sint64)dw * th >= (Sint64)dh * tw) {
        /* width is the extra dimension */
        dst.h = dh;
        dst.w = (int)(((Sint64)dh * tw + th / 2) / th);
        if (dst.w > dw) dst.w = dw;
        dst.x = (dw - dst.w) / 2;
        dst.y = 0;
    } else {
        /* height is the extra dimension */
        dst.w = dw;
        dst.h = (int)(((Sint64)dw * th + tw / 2) / tw);
        if (dst.h > dh) dst.h = dh;
        dst.x = 0;
        dst.y = 0;
    }

    SDL_RenderClear(g_ren);
    SDL_RenderCopy(g_ren, g_tex, NULL, &dst);
    SDL_RenderPresent(g_ren);
    return 0;
}

extern "C" int DBX_Android_UpdateWindowSurface(SDL_Window *win)
{
    (void)win;
    return dbx_android_present();
}

extern "C" int DBX_Android_UpdateWindowSurfaceRects(SDL_Window *win, const SDL_Rect *rects, int numrects)
{
    (void)win; (void)rects; (void)numrects;
    return dbx_android_present();
}

extern "C" void DBX_Android_DestroyWindow(SDL_Window *win)
{
    if (win && win == g_win) {
        dbx_android_reset();
    }
    SDL_DestroyWindow(win);
}

/* ---- Soft keyboard (IME) bridge, called from org.libsdl.app.DbxActivity -------------
 * SDL_StartTextInput() enables SDL_TEXTINPUT/TEXTEDITING and asks the Android video
 * backend to show the system IME (SDLActivity.showTextInput -> InputMethodManager).
 * Typed text comes back through SDLInputConnection: ASCII characters as synthetic
 * scancode key events, non-ASCII text as SDL_TEXTINPUT (handled in sdlmain.cpp). */
extern "C" {

JNIEXPORT void JNICALL Java_org_libsdl_app_DbxActivity_nativeStartTextInput(JNIEnv *env, jclass cls)
{
    (void)env; (void)cls;
    SDL_StartTextInput();
    fprintf(stderr, "[android_video] SDL_StartTextInput()\n");
}

JNIEXPORT void JNICALL Java_org_libsdl_app_DbxActivity_nativeStopTextInput(JNIEnv *env, jclass cls)
{
    (void)env; (void)cls;
    SDL_StopTextInput();
    fprintf(stderr, "[android_video] SDL_StopTextInput()\n");
}

JNIEXPORT jboolean JNICALL Java_org_libsdl_app_DbxActivity_nativeIsKeyboardShown(JNIEnv *env, jclass cls)
{
    (void)env; (void)cls;
    if (!g_win) return JNI_FALSE;
    return SDL_IsScreenKeyboardShown(g_win) ? JNI_TRUE : JNI_FALSE;
}

} /* extern "C" */

/* ---- "Restart" bridge, called from DOSBox-X's RebootConfig()/RebootLanguage() ----------
 * On the desktop those build a command line "<exe> -conf foo.conf &", hand it to a
 * shell and then throw(0) to end this instance. On Android there is no executable to
 * exec: the old instance just exits and nothing comes back ("Save & Restart" closes
 * the app and it never restarts).
 * Here the command-line tail is passed to DbxActivity.restartApp(), which schedules an
 * AlarmManager relaunch of the activity with exactly those arguments and then lets
 * this process die; the alarm starts a fresh DOSBox-X instance with the new arguments
 * (e.g. -conf "dosbox-x.conf"). */
extern "C" void DBX_Android_RestartApp(const char *args)
{
    JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
    if (!env) return;
    jclass cls = env->FindClass("org/libsdl/app/DbxActivity");
    if (!cls) { env->ExceptionClear(); return; }
    jmethodID mid = env->GetStaticMethodID(cls, "restartApp", "(Ljava/lang/String;)V");
    if (mid) {
        jstring js = env->NewStringUTF(args ? args : "");
        if (js) {
            env->CallStaticVoidMethod(cls, mid, js);
            env->DeleteLocalRef(js);
        }
    }
    if (env->ExceptionCheck()) env->ExceptionClear();
    env->DeleteLocalRef(cls);
}

/* ---- Help menu links: open URLs in the system browser ------------------------------------
 * help_open_url_callback() in menu_callback.cpp uses ShellExecute()/xdg-open/open; on
 * Android none of them exist ("xdg-open" is not a program), so the Help -> links did
 * nothing. With __ANDROID__ the callback calls this, which asks DbxActivity.openUrl()
 * to fire an ACTION_VIEW intent (UI thread). */
extern "C" void DBX_Android_OpenURL(const char *url)
{
    JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
    if (!env || !url) return;
    jclass cls = env->FindClass("org/libsdl/app/DbxActivity");
    if (!cls) { env->ExceptionClear(); return; }
    jmethodID mid = env->GetStaticMethodID(cls, "openUrl", "(Ljava/lang/String;)V");
    if (mid) {
        jstring js = env->NewStringUTF(url);
        if (js) {
            env->CallStaticVoidMethod(cls, mid, js);
            env->DeleteLocalRef(js);
        }
    }
    if (env->ExceptionCheck()) env->ExceptionClear();
    env->DeleteLocalRef(cls);
}

/* ---- tinyfd bridge: Android replacements for DOSBox-X's file/folder/message dialogs ------
 * tinyfiledialogs (tinyfiledialogs.c) on Linux shells out to zenity/kdialog, which do not
 * exist on Android -> every tinyfd_* call silently returned NULL ("Drive -> Mount ... does
 * nothing"). With __ANDROID__ the tinyfd functions call these wrappers instead.
 *
 * The emulator (SDL) thread blocks here while DbxPicker (Java) shows a native chooser on
 * the UI thread; DbxActivity.nativePickerResult() stores the answer and wakes us up. */
static std::mutex              g_tinyfd_mtx;
static std::condition_variable g_tinyfd_cv;
static bool                    g_tinyfd_done = false;
static std::string             g_tinyfd_result;
static int                     g_tinyfd_code = 0;
static std::string             g_tinyfd_buf;

extern "C" JNIEXPORT void JNICALL Java_org_libsdl_app_DbxActivity_nativePickerResult(JNIEnv *env, jclass cls, jstring jpath, jint code)
{
    (void)cls;
    std::string r;
    if (jpath) {
        const char *s = env->GetStringUTFChars(jpath, NULL);
        if (s) { r = s; env->ReleaseStringUTFChars(jpath, s); }
    }
    {
        std::lock_guard<std::mutex> lk(g_tinyfd_mtx);
        g_tinyfd_result = r;
        g_tinyfd_code = (int)code;
        g_tinyfd_done = true;
    }
    g_tinyfd_cv.notify_all();
}

static bool dbx_tinyfd_request(int mode, const std::string &title, const std::string &defpath,
                               const std::string &patterns, const std::string &desc,
                               const std::string &message, const std::string &dialogType,
                               const std::string &defaultInput)
{
    JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
    if (!env) return false;
    jclass cls = env->FindClass("org/libsdl/app/DbxPicker");
    if (!cls) { env->ExceptionClear(); return false; }
    jmethodID mid = env->GetStaticMethodID(cls, "request",
        "(ILjava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)V");
    if (!mid) { env->ExceptionClear(); env->DeleteLocalRef(cls); return false; }

    jstring jt = env->NewStringUTF(title.c_str());
    jstring jd = env->NewStringUTF(defpath.c_str());
    jstring jp = env->NewStringUTF(patterns.c_str());
    jstring jds = env->NewStringUTF(desc.c_str());
    jstring jm = env->NewStringUTF(message.c_str());
    jstring jdt = env->NewStringUTF(dialogType.c_str());
    jstring jdi = env->NewStringUTF(defaultInput.c_str());

    {
        std::lock_guard<std::mutex> lk(g_tinyfd_mtx);
        g_tinyfd_done = false;
        g_tinyfd_result.clear();
        g_tinyfd_code = 0;
    }
    env->CallStaticVoidMethod(cls, mid, (jint)mode, jt, jd, jp, jds, jm, jdt, jdi);
    if (env->ExceptionCheck()) env->ExceptionClear();
    if (jt) env->DeleteLocalRef(jt);
    if (jd) env->DeleteLocalRef(jd);
    if (jp) env->DeleteLocalRef(jp);
    if (jds) env->DeleteLocalRef(jds);
    if (jm) env->DeleteLocalRef(jm);
    if (jdt) env->DeleteLocalRef(jdt);
    if (jdi) env->DeleteLocalRef(jdi);
    env->DeleteLocalRef(cls);

    std::unique_lock<std::mutex> lk(g_tinyfd_mtx);
    g_tinyfd_cv.wait_for(lk, std::chrono::minutes(30), [] { return g_tinyfd_done; });
    return g_tinyfd_done;
}

extern "C" const char *DBX_Android_TinyFd_OpenFile(const char *title, const char *defaultPath,
        int nPatterns, const char * const *patterns, const char *desc, int multiple)
{
    std::string pat;
    for (int i = 0; i < nPatterns; i++) {
        if (patterns && patterns[i]) { if (!pat.empty()) pat += ";"; pat += patterns[i]; }
    }
    dbx_tinyfd_request(multiple ? 6 : 0, title ? title : "", defaultPath ? defaultPath : "",
                       pat, desc ? desc : "", "", "", "");
    if (!g_tinyfd_done || g_tinyfd_code == 0 || g_tinyfd_result.empty()) return NULL;
    g_tinyfd_buf = g_tinyfd_result;
    return g_tinyfd_buf.c_str();
}

extern "C" const char *DBX_Android_TinyFd_SaveFile(const char *title, const char *defaultPath,
        int nPatterns, const char * const *patterns, const char *desc)
{
    std::string pat;
    for (int i = 0; i < nPatterns; i++) {
        if (patterns && patterns[i]) { if (!pat.empty()) pat += ";"; pat += patterns[i]; }
    }
    dbx_tinyfd_request(1, title ? title : "", defaultPath ? defaultPath : "",
                       pat, desc ? desc : "", "", "", "");
    if (!g_tinyfd_done || g_tinyfd_code == 0 || g_tinyfd_result.empty()) return NULL;
    g_tinyfd_buf = g_tinyfd_result;
    return g_tinyfd_buf.c_str();
}

extern "C" const char *DBX_Android_TinyFd_SelectFolder(const char *title, const char *defaultPath)
{
    dbx_tinyfd_request(2, title ? title : "", defaultPath ? defaultPath : "", "", "", "", "", "");
    if (!g_tinyfd_done || g_tinyfd_code == 0 || g_tinyfd_result.empty()) return NULL;
    g_tinyfd_buf = g_tinyfd_result;
    return g_tinyfd_buf.c_str();
}

extern "C" int DBX_Android_TinyFd_MessageBox(const char *title, const char *message,
        const char *dialogType, const char *iconType, int defaultButton)
{
    (void)iconType; (void)defaultButton;
    dbx_tinyfd_request(3, title ? title : "", "", "", "", message ? message : "",
                       dialogType ? dialogType : "ok", "");
    return g_tinyfd_done ? g_tinyfd_code : 0;
}

extern "C" const char *DBX_Android_TinyFd_InputBox(const char *title, const char *message,
        const char *defaultInput)
{
    dbx_tinyfd_request(4, title ? title : "", "", "", "", message ? message : "", "",
                       defaultInput ? defaultInput : "");
    if (!g_tinyfd_done || g_tinyfd_code == 0) return NULL;
    g_tinyfd_buf = g_tinyfd_result;
    return g_tinyfd_buf.c_str();
}

extern "C" int DBX_Android_TinyFd_NotifyPopup(const char *title, const char *message, const char *iconType)
{
    (void)iconType;
    dbx_tinyfd_request(5, title ? title : "", "", "", "", message ? message : "", "", "");
    return 1;
}