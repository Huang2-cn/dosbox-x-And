# 更新日志 / Changelog

## v1.0.1

- 触控板透明度改成和左右键一致（填充 alpha 140，外框保持原样）；按下时略微变亮作为反馈
- 触控板和左右键 / 滚轮分开一点：边距 20dp → 8dp（触控板 / 摇杆更靠左，按键簇更靠右，摇杆模式仍左右对称）
- 左右键支持同时按下：按键簇按手指分别跟踪，可以一根手指按住左键、另一根同时按住右键或滚轮
- 新增测试程序 `testdata/mousetest/TEST7`（背景色实时显示 INT 33h 按键位：蓝=无 / 绿=左 / 青=右 / 红=同时）

### English

- Touchpad transparency now matches the left/right buttons (fill alpha 140, rim unchanged); slightly brighter while pressed
- Touchpad and the button/wheel cluster moved apart: margins 20dp → 8dp
- Left and right buttons can now be held at the same time (per-finger tracking inside the button cluster)
- New test program TEST7 (background colour shows the live INT 33h button bits)

## v1.0

- 首个正式版：安卓原生界面（原生设置页、虚拟快捷键栏多预设、虚拟鼠标摇杆 / 触控板两种模式、原生文件选择器、软键盘输入适配等）

### English

- First release: native Android UI (native settings page, custom quick-key bar presets, virtual mouse in joystick / touchpad modes, native file picker, soft-keyboard input fixes, etc.)
