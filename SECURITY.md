# Security Policy

## Supported versions

| Version | Supported |
| --- | --- |
| 0.2.x | ✅ |
| < 0.2 | ❌ |

## Reporting a vulnerability

请**不要**通过公开 Issue 报告安全漏洞。请使用 GitHub 的
[Private vulnerability reporting](https://github.com/riverlover/window-to-mac/security/advisories/new)
私下提交报告，并尽量包含：

- 受影响的版本、Windows 版本和架构；
- 复现步骤或最小概念验证；
- 影响范围（例如任意输入注入、权限边界、解析崩溃）；
- 你希望公开披露的时间安排（如适用）。

维护者会尽快确认收到，并在修复可用后协调披露时间。请不要在漏洞修复前公开细节。

## 安全边界

- 程序只读取 Precision Touchpad 的 HID 报告，不监听键盘、不保存用户输入内容；当前版本不联网。
- 默认以普通用户权限运行。代理通过 `SendInput` 注入鼠标事件，受 Windows UIPI 约束，不能向
  管理员窗口、UAC 安全桌面或更高完整性级别进程注入输入。
- 安装包尚未代码签名；下载后请核对 Release 附带的 `SHA256SUMS.txt`。
- 以管理员身份运行会提高注入能力，同时扩大攻击面；只在确有需要时这样做。
- 依赖项以 Windows 系统 API 为主（`hid.dll`、`setupapi.dll`、`user32.dll` 等），升级构建工具链时请重新检查导入表。
