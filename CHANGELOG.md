# Changelog

本项目遵循 [Keep a Changelog](https://keepachangelog.com/zh-CN/1.1.0/) 和
[Semantic Versioning](https://semver.org/lang/zh-CN/)。

## [0.2.0] - 2026-12-29

首个公开发布的二次开发版本，基于上游
[18156581728/window-to-mac v0.1.0](https://github.com/18156581728/window-to-mac/releases/tag/v0.1.0)。

### Added

- macOS 风格的三指拖动与划选文字：三指按住拖动可移动窗口、拖放文件或选择文本，三指轻放不会触发点击。
- 通用 Precision Touchpad 解码：通过 Windows `HidP` API 解码标准 PTP 报告，已在 ELAN067D
  （ELAN I2C，29 字节报告、5 个触点槽）上验证；保留原 Synaptics 报告解码回退。
- 三指拖动状态机：三指落点时间窗口、移动死区、触点 ID 变化 / 报告超时处理、位置跳变防护，以及与四指手势的互斥。
- 绝对坐标鼠标注入：使用 `SendInput` 绝对移动，避开 Windows 指针加速曲线；松手、超时、关闭开关、注销和退出时释放左键。
- 设置窗口与托盘菜单的“三指拖动”开关；注册表 `HKCU\Software\PtpGesture\Settings` 中的 `ThreeFingerDrag` 与 `DragGainPercent`。
- 自包含的 MSVC 构建（静态链接 C/C++ 运行库），以及可复现的安装包 / 便携包构建脚本。
- GitHub 自动化：Windows x64 构建与测试工作流、Dependabot、Issue 模板、PR 模板与安全策略。
- `tools/drag-preview`：通过真实鼠标注入验证文本划选的合成三指拖动集成测试。

### Changed

- 设置窗口标题、托盘文字和快捷方式名称调整为“Window to Mac” / 触控板手势，并增加三指拖动一栏。
- 安装弹窗和 README 要求同时关闭 Windows 原生三指与四指手势。
- 安装脚本、卸载脚本与 README 链接指向本仓库。

### Fixed

- ELAN 等非 Synaptics Precision Touchpad 原来无法进入四指手势链路的问题。
- 三指拖动结束时左键可能残留按下状态的问题。
- 分发包在未安装 VC++ Redistributable 的机器上无法启动的问题。

### Known limitations

- 需要关闭 Windows 原生三指和四指手势；本程序不会自动修改系统触摸板设置。
- 仅支持 Windows Precision Touchpad；非 PTP 触控板不支持。
- 默认以普通权限运行，不能注入任务管理器等管理员窗口；UAC 安全桌面、SYSTEM/PPL 保护窗口不支持。
- 安装包尚未代码签名，Windows SmartScreen 可能提示“未知发布者”。
- 当前仅提供 x64 构建；Windows 11 ARM64 的 x64 模拟运行未验证。

## [0.1.0] - 2026-11-27

上游原始发布：四指整屏切页、Mission Control 风格窗口总览、当前应用 Exposé。

[0.2.0]: https://github.com/riverlover/window-to-mac/releases/tag/v0.2.0
[0.1.0]: https://github.com/18156581728/window-to-mac/releases/tag/v0.1.0
