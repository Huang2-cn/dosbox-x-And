# DOSBox-X 安卓版（dosbox-x-And）

**简体中文** | [English](README.en.md)

[DOSBox-X](https://github.com/joncampbell123/dosbox-x) 的非官方 Android 移植分支，主要为了自用。

DOSBox-X 原版是面向 Windows / Linux / macOS 桌面的 DOS 模拟器，没有安卓界面。本分支在它的基础上加了安卓原生（Java）界面，让它能直接在手机 / 平板上用。

## 本项目与 DOSBox-X 的区别

- **安卓原生应用**：包名 `com.huang2.dosboxx`，最低 Android 9（API 28）；而原版只提供桌面版
- **安卓原生设置页**：把原版自绘的顶部菜单搬进了 Activity 列表（白底 + 蓝色主题、常用条目汉化、隐藏「Always on top」这类用不到的项，重置虚拟机 / 重启客户系统提到根菜单）
- **虚拟快捷键栏**：两行 14 键（ESC `\` - HOME ↑ END PGUP / TAB CTRL ALT ← ↓ → PGDN），横屏为悬浮胶囊，可被软键盘顶起；支持多套自定义预设（新建 / 编辑 / 删除 / 点一下切换，记住上次用的那套）
- **虚拟鼠标**：两种模式，长按快捷栏「🖱 鼠标」或 设置 →「🖱 鼠标模式」切换，自动记住上次选择
  - 摇杆模式：左侧摇杆推方向（轻点 = 左键）；右侧 左键｜滚轮｜右键 按素材原图比例绘制
  - 触控板模式：单指滑动移鼠标、轻点左键、按住拖动 = 左键按住、双指轻点右键、双指上下滑滚轮；从触控板里开始的手势划出边界后照样有效
- **软键盘输入适配**：IME 组词 / 候选词 / 退格 / 回车都能正确落到 DOS 里
- **原生文件 / 文件夹选择器**，以及「所有文件访问」权限申请入口
- **Drive 挂载**：挂载文件夹、挂载 .img / 光盘镜像、从磁盘镜像引导（修了共享存储上镜像因 `rb+` 只读打开失败而挂不上的问题）
- **CPU 页**：实时周期数、CPU 速度预设自动保存、手动调整不保存但可点「保存当前配置」、编辑周期数改用原生对话框
- **其它**：设置根菜单里可直接「📝 编辑配置文件」；帮助 / About 链接走系统浏览器和原生对话框；挂载 / 引导后自动回到 DOS 画面；连点两次返回退出

## 截图

| 主界面（摇杆模式） | Wolfenstein 3D | 文本编辑器 |
|---|---|---|
| ![主界面](shots/screen-1-main-joystick.jpg) | ![Wolf3D](shots/screen-2-wolf3d.jpg) | ![编辑器](shots/screen-3-editor.jpg) |

| Windows 3.1（触控板模式 + 软键盘） | 纸牌 |
|---|---|
| ![Win3.1](shots/screen-4-win31-touchpad.jpg) | ![纸牌](shots/screen-5-solitaire.jpg) |

## 下载

`dosbox-x-android-v1.0.1-universal.apk`（arm64-v8a + x86_64，debug 签名，可直接安装；更新内容见 [CHANGELOG.md](CHANGELOG.md)）。

- GitHub Releases：<https://github.com/Huang2-cn/dosbox-x-And/releases/download/v1.0.1/dosbox-x-android-v1.0.1-universal.apk>
- GitHub 访问慢的话用这个：<https://down.huang2.cn/File/DOSBOX/dosbox-x-android-v1.0.1-universal.apk>

## 说明

- 基于上游 DOSBox-X 2026.12.01（`8e9775071`），上游原始 README 见 [README.upstream.md](README.upstream.md)
- 一切权利归原 DOSBox-X 开发组及贡献者所有，遵循 GPLv2
- 使用 AI 辅助开发，**不对代码质量做保证**，请自行评估后使用
- 有问题欢迎提 [Issue](https://github.com/Huang2-cn/dosbox-x-And/issues)；一段时间没有回复可邮件 **hh1911391294@163.com**
- 欢迎随意 Fork
