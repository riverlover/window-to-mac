# 参与贡献

感谢你愿意改进 Window to Mac！请在提交 Issue 或 Pull Request 前阅读以下内容。

## 报告问题

- 使用问题和想法请到 [GitHub Discussions](https://github.com/riverlover/window-to-mac/discussions)。
- 可复现的错误请使用 [Bug 模板](https://github.com/riverlover/window-to-mac/issues/new/choose)。
- 安全漏洞请**不要**公开提交 Issue，按 [SECURITY.md](SECURITY.md) 私下报告。
- 反馈时请附上 Windows 版本、电脑与触控板型号（或设备管理器中的 HID 名称）、是否已关闭原生三指/四指手势，以及 `%LOCALAPPDATA%\PtpGestureAgent\agent.log` 中的相关片段。

## 开发环境

项目需要 Windows 10/11 x64、CMake 3.24+ 和支持 C++20 的编译器。当前验证过的工具链：

- LLVM-MinGW（上游脚本默认）：`.\scripts\build.ps1 -Configuration Release`
- MSVC（本仓库新增验证）：在 `vcvars64.bat` 环境中使用 CMake + Ninja：

```powershell
cmake -S . -B build\dev -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build\dev
ctest --test-dir build\dev --output-on-failure
```

也可以使用 Visual Studio 生成器：

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

运行开发版：

```powershell
.\build\dev\gesture_agent.exe --background --diagnostic --seconds 30 --log .\build\agent.log
```

### 交互测试

三指拖动需要 Windows Precision Touchpad。`build\dev\gesture_drag_preview.exe` 会打开一个测试窗口，
用合成的三指触点通过真实鼠标注入选中一段文本；它**会移动当前鼠标**，适合在交互桌面上验证注入链路。

### 不要提交

- 个人日志、本机绝对路径、凭据/token、签名证书。
- 仅针对某台电脑的硬件 ID、设备路径或注册表配置；触控板信息应来自运行时 HID 描述符。

## 代码约定

- C++20 / Win32，尽量使用现有模块边界；三指手势保持独立于四指 `GestureDetector`。
- 触控板解码优先保持通用 PTP 逻辑，不要把当前测试机的 ELAN 细节写死。
- UI 字符串使用中文时，源代码保持 UTF-8（MSVC 通过 `/utf-8` 编译）。
- 修改三指状态机时，请在 `tests/test_main.cpp` 增加或更新对应单元测试，并说明手动测试结果。

## Pull Request

1. 从 `main` 创建分支，保持改动聚焦。
2. 运行单元测试（`gesture_core_tests`、`window_catalog_tests`），如涉及拖动逻辑也运行 `gesture_drag_preview.exe`。
3. 在 PR 描述中说明：改了什么、如何测试、Windows 版本、触控板型号，以及是否影响四指手势。
4. 更新 [CHANGELOG.md](CHANGELOG.md) 的 Unreleased / 当前版本条目（如适用）。
5. 提交即表示你同意以 [Apache License 2.0](LICENSE) 授权你的贡献。
