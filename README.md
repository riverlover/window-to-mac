<div align="center">
  <img src="assets/readme-cover.svg" alt="Window to Mac：Windows 触控板手势" width="100%">

  <p><strong>给 Windows Precision Touchpad 加上 macOS 式三指拖动和四指桌面操作。</strong></p>
  <p>三指拖动与划选文字 · 整屏切页 · 全部窗口总览 · 当前应用 Exposé</p>

  [![Download for Windows](https://img.shields.io/badge/Download-WindowToMac--Setup.exe-2ea44f?style=for-the-badge&logo=windows&logoColor=white)](https://github.com/riverlover/window-to-mac/releases/latest/download/WindowToMac-Setup.exe)
  [![Windows 10/11 x64](https://img.shields.io/badge/Windows-10%20%7C%2011%20x64-0078D4?logo=windows&logoColor=white)](#兼容性)
  [![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=c%2B%2B&logoColor=white)](#从源码构建)
  [![Apache-2.0](https://img.shields.io/badge/license-Apache--2.0-blue.svg)](LICENSE)
  [![build](https://github.com/riverlover/window-to-mac/actions/workflows/build.yml/badge.svg)](https://github.com/riverlover/window-to-mac/actions/workflows/build.yml)
  [![Release](https://img.shields.io/github/v/release/riverlover/window-to-mac?color=2ea44f)](https://github.com/riverlover/window-to-mac/releases/latest)
  [![GitHub stars](https://img.shields.io/github/stars/riverlover/window-to-mac?style=social)](https://github.com/riverlover/window-to-mac/stargazers)
</div>

**Window to Mac** 让你用触控板直接操作 Windows 桌面：三指按住拖动，移动窗口、拖放文件或划选文字；四指左右滑，在最大化/全屏应用之间做 1:1 整屏切换；四指上滑，打开全部窗口总览；四指下滑，只查看当前应用的所有窗口。

它不依赖云服务，当前主链路不需要内核驱动，也不会把你的工作内容发往任何地方。项目已开源，代码和实现细节都可以审查。

本仓库是 [18156581728/window-to-mac](https://github.com/18156581728/window-to-mac) 的二次开发版本，新增 macOS 式三指拖动、通用 Precision Touchpad（含 ELAN）解码、可调拖动灵敏度和自包含构建。感谢上游作者的原始四指手势实现。

## 下载安装

<div align="center">

  [![下载一键安装包](https://img.shields.io/badge/%E2%AC%87%20%E4%B8%8B%E8%BD%BD-WindowToMac--Setup.exe-2ea44f?style=for-the-badge&logo=windows&logoColor=white)](https://github.com/riverlover/window-to-mac/releases/latest/download/WindowToMac-Setup.exe)
  [![下载便携版](https://img.shields.io/badge/%E4%BE%BF%E6%90%BA%E7%89%88-WindowToMac--Portable.zip-4053d6?style=for-the-badge)](#便携版)

</div>

普通用户不需要安装编译器、Git 或 winget。下载 `WindowToMac-Setup.exe` 后双击即可，安装到当前用户目录，不需要管理员权限。

> 当前安装包尚未购买代码签名证书。Windows SmartScreen 可能显示“未知发布者”，可选择“更多信息 > 仍要运行”。如果你不希望绕过提示，可以核对 [SHA256SUMS.txt](https://github.com/riverlover/window-to-mac/releases/latest/download/SHA256SUMS.txt)，或按本文末尾的步骤从源码构建。

## 效果预览

![四指左右滑：整屏页面切换](assets/page-slide-demo.svg)

![四指上滑：全部窗口总览；四指下滑：当前应用窗口](assets/window-overview-demo.svg)

## 为什么值得一试

- **不是虚拟桌面切换。** 左右切页直接移动当前桌面里的应用窗口，页面保持整屏 1:1 尺寸，不缩成卡片。
- **找回 Mission Control 的感觉。** 上滑查看当前桌面的全部窗口，下滑只看当前应用，单击缩略图即可返回。
- **macOS 式三指拖动。** 三指按住拖动，不需要按住触控板；窗口、文件和文字划选都支持。
- **不遮挡任务栏。** 切页和工作区严格限制在桌面工作区内，缩略图保持原始宽高比。
- **用户态实现。** 通过 Windows Raw Input 读取 Precision Touchpad 触点，当前主链路无需管理员权限、无需关闭 Secure Boot。
- **可配置、可退出。** 支持托盘、设置窗口、登录自启、暂停手势和单功能测试。

> 左右切页只纳入当前显示器、当前虚拟桌面中的最大化或全屏窗口，每个应用保留一个页面。普通窗口仍会出现在窗口总览中。

## 快速开始

### 1. 安装

1. 点击上方的 **下载一键安装包**。
2. 双击 `WindowToMac-Setup.exe`。
3. 如果出现 SmartScreen 提示，选择 **更多信息 > 仍要运行**。
4. 等待安装完成提示，点击“确定”。

安装器会自动完成以下操作：

- 复制程序到 `%LOCALAPPDATA%\PtpGestureAgent`；
- 创建开始菜单入口和卸载入口；
- 注册当前用户登录自启；
- 启动后台手势服务并打开设置窗口。

从构建目录、便携目录或临时目录勾选“登录 Windows 后自动启动”时，程序会先把自身复制到 `%LOCALAPPDATA%\PtpGestureAgent`，再登记这个稳定路径。这样清理构建目录或移动便携包不会破坏下次登录启动。

### 2. 关闭 Windows 原生三指和四指手势

打开 **设置 > 蓝牙和设备 > 触摸板 > 三指和四指手势**，把三指手势和四指手势都设为 **“无”**。

Raw Input 可以读取触点，但不能代替 Windows 取消原生手势。如果不关闭系统三指手势，三指拖动可能和系统手势同时响应；四指手势同理。

### 3. 开始使用

从开始菜单搜索并打开 **“Window to Mac”**，确认“启用手势”和“三指拖动”已勾选。也可以先在设置窗口点击“测试整屏切页”和“测试窗口总览”确认效果。

关闭设置窗口只会隐藏界面，后台手势和托盘图标会继续运行。完全退出请右键托盘图标并选择“退出”。

### 便携版

下载 `WindowToMac-Portable.zip` 并解压，双击 `gesture_agent.exe` 即可直接运行。便携版不会自动创建开始菜单入口和登录自启；如需这些能力，请运行 ZIP 内的 `install.cmd`。

### 更新与卸载

- **更新：** 再次下载并运行最新安装包即可覆盖安装，设置会保留。
- **卸载：** 开始菜单搜索 **“卸载 Window to Mac”** 并运行。

## 手势速查

| 手势 | 动作 |
| --- | --- |
| 三指按住拖动 | 移动窗口、拖放文件、划选文字（macOS 式三指拖移） |
| 四指左滑 / 右滑 | 切换到上一个 / 下一个应用页面 |
| 四指上滑 | 打开当前桌面的全部窗口总览 |
| 四指下滑 | 打开当前应用自己的窗口总览 |
| 单击窗口缩略图 | 切回对应窗口 |
| `Esc` 或单击空白处 | 关闭总览 |

支持按住四指并连续拖动，切页动画会跟随手势进度移动；松手后吸附到目标页面。

## 三指拖动

三指拖动复刻 macOS 的“三指拖移”：

- 三指按下后直接移动手指，不需要按住触控板，也不需要“轻触两次”；
- 窗口标题栏上三指拖移即移动窗口；文件上三指拖移即拖放；文本上三指拖移即划选；
- 三指轻放不移动不会触发点击；
- 先按两指滚动再补第三指不会误触发（三指必须几乎同时落下）。

实现链路：Windows Raw Input 收到 Precision Touchpad 触点 → 用 `HidP` 解析标准 PTP 报告（兼容 ELAN、Synaptics 等）→ 三指状态机 → 以**绝对坐标**注入左键按下、移动和抬起。绝对坐标注入会绕过 Windows 的指针加速曲线，因此划选文字时指针 1:1 跟随手指，不会随速度忽快忽慢。

可在设置窗口或托盘菜单里单独开关“三指拖动”。灵敏度存放在注册表 `HKCU\Software\PtpGesture\Settings` 的 `DragGainPercent`（DWORD，20–400，默认 100）：100 表示手指走满整块触控板宽度时，指针走满起始显示器宽度；调大更快，调小更精细。修改后需要重启后台进程。

已知限制：

- 需要三指拖动时，Windows 原生三指手势必须设为“无”。
- 注入输入受 Windows 完整性级别限制：普通权限运行的 Agent 无法把鼠标事件注入到以管理员身份运行的窗口；UAC 安全桌面也不支持。
- 仅支持 Precision Touchpad（PTP）。
- 松手即释放拖动；不支持“三指拖动中抬手换一次位置继续拖”的二次抓取。

## 设置与日常使用

`gesture_agent.exe` 同时提供后台手势服务和设置窗口：

- 开启或暂停触控板手势；
- 单独开启或暂停三指拖动；
- 分别开启整屏切页和窗口总览；
- 设置登录 Windows 后自动启动；
- 测试整屏切页和窗口总览；
- 直接打开 Windows 触摸板设置。

以下任一方式都可打开设置：

- 开始菜单搜索 **“Window to Mac”**；
- 双击系统托盘里的程序图标；
- 再次运行已安装的 `gesture_agent.exe`。

再次启动不会产生第二个后台服务，而是通知已有实例打开设置窗口。

如果曾在任务管理器里禁用过本程序，重新勾选“登录 Windows 后自动启动”会同步清除 Windows 的禁用记录并重新启用启动项。

### 卸载

开始菜单搜索 **“卸载 Window to Mac”**。源码目录中的卸载命令如下：

```powershell
.\scripts\uninstall-agent.ps1
```

脚本会停止后台进程、删除开始菜单入口、移除登录自启，并清理 `%LOCALAPPDATA%\PtpGestureAgent`。

## 常见问题

**关闭设置窗口后手势失效？**

如果直接从 `build` 目录运行，某些开发、沙箱或打包工作区可能给生成文件附加低完整性级别标记。建议运行 `.\scripts\install-agent.ps1`，从普通用户目录启动。安装脚本会部署到 `%LOCALAPPDATA%\PtpGestureAgent`。

**手势没有反应？**

依次检查：

1. 触摸板是否支持 Windows Precision Touchpad；
2. 设置窗口里“启用手势”是否已勾选；
3. 设置窗口里“三指拖动”是否已勾选；
4. Windows 原生三指和四指手势是否已设为“无”；
5. 托盘进程是否仍在运行；
6. 左右切页至少需要两个符合条件的最大化/全屏应用。

**为什么还能触发 Windows 自己的三指/四指手势？**

当前版本尚未实现原生手势抑制。请手动关闭系统三指和四指手势，这是目前最重要的一步配置。

**支持几根手指？**

三指用于拖动/划选，四指用于桌面动作。底层 Raw Input 和 PTP 解析能接收 1–5 指触点，五指的桌面动作尚未开放。

**它会接管键盘或记录我的内容吗？**

主程序只解析 Precision Touchpad 的触点报告，不读取键盘输入，也不包含联网上报逻辑。窗口总览会使用 DWM 缩略图显示当前桌面中的窗口。

**支持多虚拟桌面吗？**

当前只读取正在使用的虚拟桌面，不会跨虚拟桌面汇总窗口。

## 兼容性与已知限制

| 项目 | 当前情况 |
| --- | --- |
| Windows 版本 | Windows 10 / 11 x64 |
| 输入设备 | Windows Precision Touchpad，已在 ELAN067D（ELAN I2C）上验证；保留 Synaptics 回退解码 |
| 安装权限 | 安装手势 Agent 无需管理员权限 |
| 内核驱动 | 当前主链路不需要；实验驱动已归档 |
| 原生手势抑制 | 尚未完成，需要手动关闭 Windows 三指和四指手势 |
| 三指拖动 | 支持；需关闭原生三指手势；无法注入管理员窗口 / UAC 安全桌面 |
| 虚拟桌面 | 仅当前虚拟桌面 |
| 多显示器 | 切页作用于目标显示器；跨屏行为仍在完善 |
| 受保护窗口 / 远程桌面 | 尚未提供完整降级支持 |
| 连续跨多页、边界回弹 | 仍在打磨 |
| 安装包与签名 | 已提供预编译一键安装包；尚未购买代码签名证书 |

## 分发与兼容性

本程序不绑定当前电脑或当前触控板型号：

- 构建产物是普通 Windows x64 可执行文件，安装只写入当前用户的 `%LOCALAPPDATA%`、HKCU 注册表和开始菜单，不需要管理员权限；MSVC 构建已静态链接 C/C++ 运行库，目标电脑不需要另装 VC++ Redistributable。
- 触控板通过 Windows 通用 PTP HID 接口识别：没有写死硬件 ID 或设备路径，面板尺寸从 HID 描述符读取。已在 ELAN067D 上验证，Synaptics PTP 保留回退解码；不支持没有 Precision Touchpad 的旧式私有驱动触控板。
- 每台目标电脑仍需要在“设置 > 蓝牙和设备 > 触摸板 > 三指和四指手势”里关闭对应的系统原生手势；代理的开关和灵敏度按当前用户保存，不随安装包复制。
- 目前只提供 x64 构建；Windows 11 ARM64 可尝试 x64 模拟运行，但未验证；32 位系统不支持。
- 默认以普通权限运行的实例无法拖动任务管理器等管理员窗口；需要时以管理员身份启动即可（UAC 安全桌面仍不可注入）。

生成可分发的安装包和便携包：

```powershell
.\scripts\package-release.ps1 -Version 0.2.0
```

产物在 `dist/WindowToMac-Setup.exe`、`dist/WindowToMac-Portable.zip` 和 `dist/SHA256SUMS.txt`。

## 从源码构建

发行版使用 LLVM-MinGW 构建，普通用户不需要执行本节。

先安装构建工具：

```powershell
winget install --id MartinStorsjo.LLVM-MinGW.UCRT -e --scope user
winget install --id Kitware.CMake -e --scope user
winget install --id Ninja-build.Ninja -e --scope user
```

构建脚本会优先使用 `PATH` 中的工具，也会自动查找由 winget 安装的 LLVM-MinGW、CMake 和 Ninja：

```powershell
git clone https://github.com/riverlover/window-to-mac.git
cd window-to-mac
.\scripts\build.ps1 -Configuration Release
```

直接运行开发版本：

```powershell
.\build\dev\gesture_agent.exe
```

只启动后台服务：

```powershell
.\build\dev\gesture_agent.exe --background
```

限时诊断并写入日志：

```powershell
.\build\dev\gesture_agent.exe --background --diagnostic --seconds 45 --log .\build\agent.log
```

生成 GitHub Release 使用的安装包和便携版：

```powershell
.\scripts\package-release.ps1 -Version 0.2.0
```

项目使用 LLVM-MinGW、CMake 和 Ninja 构建；普通用户不需要安装这些工具。

也可以使用 Visual Studio 的 MSVC 工具链构建（已在 Windows 11 + VS 18 Community + CMake 3.30 + Ninja 1.13 下验证）：先用 `vcvars64.bat` 准备 x64 编译环境，把 VS 自带的 Ninja 目录加入 `PATH`，然后执行同样的维护命令：

```powershell
cmake -S . -B build\dev -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_CXX_FLAGS=/utf-8"
cmake --build build\dev
```

## 工作原理

![从 Precision Touchpad 到桌面动作的输入链路](assets/architecture.svg)

当前主链路分为五层：

1. **Precision Touchpad** 上报标准 PTP 触点；
2. **Windows Raw Input** 在用户态后台接收触点帧；
3. **PTP Decoder** 用 `HidP` 解析任意标准 PTP 报告（ELAN、Synaptics 等），解析失败时回退到内置 Synaptics 布局；
4. **Three Finger Drag** 完成三指落点/新鲜度判定、死区、滤波和防跳变检测，并通过绝对坐标注入左键拖动；
5. **Gesture Engine / Desktop Actions** 完成四指方向锁定、1:1 进度和松手判定，驱动 PageSlide、全部窗口总览和当前应用窗口总览。

自动测试覆盖 PTP 描述符与报告解析、三指拖动状态机、四指状态机、页面几何、窗口目录和协议布局。核心实现位于：

| 路径 | 用途 |
| --- | --- |
| [`tools/gesture-agent`](tools/gesture-agent) | 正式 Agent、设置窗口、托盘和桌面动作 |
| [`src/common`](src/common) | 四指检测、PageSlide 几何和公共类型 |
| [`src/ptp`](src/ptp) | Precision Touchpad 报告与描述符解析 |
| [`src/agent`](src/agent) | 窗口目录、覆盖层和设置持久化 |
| [`src/agent/mouse_drag.cpp`](src/agent/mouse_drag.cpp) | 三指拖动的绝对坐标左键注入 |
| [`src/agent/ptp_hid_decoder.cpp`](src/agent/ptp_hid_decoder.cpp) | 用 Windows HID 解析器解码 PTP 报告 |
| [`tools/drag-preview`](tools/drag-preview) | 合成三指拖动并验证文本划选的集成测试 |
| [`tools/raw-input-probe`](tools/raw-input-probe) | 枚举设备并输出 Raw Input 触点 |
| [`tools/raw-input-agent`](tools/raw-input-agent) | 只识别手势，不执行桌面动作 |
| [`tools/page-preview`](tools/page-preview) | 用鼠标预览 PageSlide 动画 |
| [`tests`](tests) | 核心与 Windows 窗口目录测试 |

## 项目状态

这是一个已经可以在真机上工作的版本，当前公开版本为 [`v0.2.0`](https://github.com/riverlover/window-to-mac/releases/tag/v0.2.0)，主要能力已经打通：

- 四指横向切页和 Windows 桌面动画；
- 全部窗口总览与当前应用窗口总览；
- macOS 式三指拖动与划选文字（绝对坐标注入，无指针加速抖动）；
- 设置窗口、托盘、自启和安装/卸载脚本；
- PTP 解析、状态机、窗口目录和几何测试。

仍在推进的工作包括原生手势抑制、连续跨页与边界回弹体验、三指拖动抬手续拖和正式代码签名。

## 参与贡献

欢迎提交 Issue 和 Pull Request。开始之前请先阅读：

- [更新日志](CHANGELOG.md)
- [贡献指南](CONTRIBUTING.md)
- [安全策略](SECURITY.md)
- [行为准则](CODE_OF_CONDUCT.md)
- [Discussions](https://github.com/riverlover/window-to-mac/discussions)

反馈触摸板失效时，请附上：

- Windows 版本；
- 触摸板型号和驱动信息；
- 是否已关闭系统原生三指和四指手势；
- `%LOCALAPPDATA%\PtpGestureAgent\agent.log` 中的相关片段；
- 设置窗口中是否能触发“测试整屏切页”和“测试窗口总览”。

如果你希望这个项目继续完善，欢迎点一个 **Star**，也欢迎把它分享给使用 Windows 触摸板的朋友。

## 上游与致谢

- 四指手势、桌面层与原始架构来自 [18156581728/window-to-mac](https://github.com/18156581728/window-to-mac)（Apache-2.0）。
- 三指拖动的交互设计参考了 [ClementGre/ThreeFingerDragOnWindows](https://github.com/ClementGre/ThreeFingerDragOnWindows)（MIT）；本仓库中的 C++ 实现为独立编写。
- 感谢所有提交 Issue、测试和贡献代码的社区成员。

## English

**Window to Mac** brings macOS-like gestures to Windows Precision Touchpads: three-finger drag to move windows, drag files and select text, plus four-finger gestures to slide between maximized/full-screen app pages, show a Mission Control-style window overview, and reveal windows from the current app. The main input path runs in user mode through Windows Raw Input and does not require a kernel driver.

Keywords: `Windows`, `Precision Touchpad`, `trackpad gestures`, `Mission Control`, `Exposé`, `window overview`, `C++20`, `Win32`, `Raw Input`, `productivity`.

## License

[Apache License 2.0](LICENSE)
