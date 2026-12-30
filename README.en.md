# DOSBox-X for Android (dosbox-x-And)

[简体中文](README.md) | **English**

An unofficial Android port branch of [DOSBox-X](https://github.com/joncampbell123/dosbox-x), made mainly for personal use.

Stock DOSBox-X is a DOS emulator for Windows / Linux / macOS desktops and has no Android UI. This branch adds a native Android (Java) UI on top of it so that it can be used directly on a phone or tablet.

## How this differs from DOSBox-X

- **Native Android app**: package `com.huang2.dosboxx`, Android 9 (API 28) and up; upstream ships desktop builds only
- **Native Android settings page**: DOSBox-X's self-drawn top menu becomes an Activity list (white background, blue accent, common items localised to Chinese, useless items such as "Always on top" hidden, Reset VM / Reboot promoted to the root page)
- **Virtual quick-key bar**: two rows of 14 keys (ESC `\` - HOME ↑ END PGUP / TAB CTRL ALT ← ↓ → PGDN); a floating pill in landscape; lifted above the soft keyboard; supports multiple custom presets (new / edit / delete / tap to switch, the active one is remembered)
- **Virtual mouse**: two modes, switched by long-pressing the quick bar's 「🖱 鼠标」 button or via Settings →「🖱 鼠标模式」; the choice is remembered
  - Joystick mode: push the pad on the left (tap = left click); on the right the left button / wheel / right button drawn at the proportions of the original artwork
  - Touchpad mode: drag to move, tap = left click, press-and-hold then drag = left button held, two-finger tap = right click, two-finger vertical drag = wheel; a gesture that starts on the pad keeps counting even after the finger slides outside it
- **Soft-keyboard input**: IME composing / word candidates / backspace / Enter all land correctly in DOS
- **Native file / folder picker** plus an entry point to request "All files access"
- **Drive mounting**: mount folders, mount .img / CD images, boot from a disk image (fixes images on shared storage failing to mount because the `rb+` open is denied there)
- **CPU page**: live cycles readout, CPU speed presets saved automatically, manual adjustments not saved but a "Save current configuration" button, and "Edit cycles" as a native dialog
- **Misc**: 「📝 编辑配置文件」 at the settings root edits DOSBox-X's config file directly; Help / About links go to the system browser and a native dialog; returns to the DOS screen after mounting / booting; double-tap Back to exit

## Screenshots

| Main screen (joystick mode) | Wolfenstein 3D | Text editor |
|---|---|---|
| ![Main screen](shots/screen-1-main-joystick.jpg) | ![Wolf3D](shots/screen-2-wolf3d.jpg) | ![Editor](shots/screen-3-editor.jpg) |

| Windows 3.1 (touchpad mode + soft keyboard) | Solitaire |
|---|---|
| ![Win3.1](shots/screen-4-win31-touchpad.jpg) | ![Solitaire](shots/screen-5-solitaire.jpg) |

## Download

`dosbox-x-android-v1.0.1-universal.apk` (arm64-v8a + x86_64, debug-signed, installs directly; see [CHANGELOG.md](CHANGELOG.md) for what's new).

- GitHub Releases: <https://github.com/Huang2-cn/dosbox-x-And/releases/download/v1.0.1/dosbox-x-android-v1.0.1-universal.apk>
- If GitHub is slow for you, use this mirror: <https://down.huang2.cn/File/DOSBOX/dosbox-x-android-v1.0.1-universal.apk>

## Notes

- Based on upstream DOSBox-X 2026.12.01 (`8e9775071`); the original README is kept as [README.upstream.md](README.upstream.md)
- All rights belong to the original DOSBox-X developers and contributors; GPLv2
- Developed with AI assistance, **no guarantee is made about code quality** — use at your own discretion
- Issues are welcome at [Issues](https://github.com/Huang2-cn/dosbox-x-And/issues); if there is no reply for a while, email **hh1911391294@163.com**
- Feel free to fork it
