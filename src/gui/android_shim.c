/*
 * DOSBox-X Android startup shim.
 *
 * Linked into libmain.so as a constructor: it runs when SDLActivity's
 * nativeRunMain dlopen()s libmain.so, i.e. before SDL_main() is entered.
 *
 *  - chdir()s into the app's private files dir and points HOME/TMPDIR there,
 *    so DOSBox-X's "~/.config/dosbox-x" config/capture paths are writable.
 *  - redirects stdout/stderr to <files>/dosbox-x.log for adb/debugging.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>

__attribute__((constructor))
static void dbx_android_prepare(void)
{
    char pkg[256];
    char dir[600];
    FILE *f;
    size_t n;

    memset(pkg, 0, sizeof(pkg));
    f = fopen("/proc/self/cmdline", "rb");
    if (f) {
        n = fread(pkg, 1, sizeof(pkg) - 1, f);
        fclose(f);
        if (n > 0) pkg[n] = 0;
        /* cmdline may be "pkg:service" -- keep only the package name */
        char *c = strchr(pkg, ':');
        if (c) *c = 0;
    }
    if (!pkg[0]) return;

    snprintf(dir, sizeof(dir), "/data/user/0/%s/files", pkg);
    if (mkdir(dir, 0700) != 0 && chdir(dir) != 0) {
        snprintf(dir, sizeof(dir), "/data/data/%s/files", pkg);
        if (mkdir(dir, 0700) != 0 && chdir(dir) != 0) return;
    }
    if (chdir(dir) != 0) return;
    setenv("HOME", dir, 1);
    setenv("TMPDIR", dir, 1);
    /* SDL2's Android backend only (no x11/wayland here) */
    setenv("SDL_VIDEODRIVER", "android", 1);

    {
        char logpath[700];
        FILE *lf;
        snprintf(logpath, sizeof(logpath), "%s/dosbox-x.log", dir);
        lf = fopen(logpath, "a");
        if (lf) {
            dup2(fileno(lf), STDOUT_FILENO);
            dup2(fileno(lf), STDERR_FILENO);
            fclose(lf);
            setvbuf(stdout, NULL, _IONBF, 0);
            setvbuf(stderr, NULL, _IONBF, 0);
        }
    }
}
