# AIDeploy Studio —— 四合一 AI 桌面工作台（Qt 5.14.2）

把 **Claude Code / Codex CLI / OpenClaw / Hermes Agent** 四个 AI 工具整合进同一个 Windows 桌面程序：一个窗口、左侧导航切换，内置「新手一键开始」向导，选 AI → 填 API Key → 测试连接 → 自动写配置并启动，全程点鼠标即可，不需要懂命令行。

![AIDeploy Studio 首页预览](preview.png)

## 功能亮点

- **四合一统一外壳**：四个原独立页面合并到一个 `QStackedWidget`，首页显示四个 AI 的运行环境就绪状态，左侧「功能导航」随时切换。
- **新手一键开始**：蓝色大按钮打开四步向导——选 AI → 选供应商（DeepSeek / 智谱 GLM / Kimi / 火山方舟 / 阿里百炼 / 硅基流动 / OpenRouter）/ 粘贴 API Key / 测试连接 → 自动写入配置并启动对应 AI。
- **Claude Code 页**：供应商预设、连通测试、写入 `cc-switch.db`、启动 Claude Code、设备绑定。
- **Codex CLI 页**：供应商预设、连通测试、写入 `cc-switch.db` / `auth.json` / `config.toml`、启动、设备绑定。
- **OpenClaw 页**：`openclaw.json` 可视化、模型供应商、渠道插件（飞书 / QQ / 微信等）、网关与安全、运行诊断、启动网关。
- **Hermes Agent 页**：`config.yaml` 模型块、`.env` 密钥管理、连通测试、运行诊断、启动 / 修复 / 初始化。
- **停止功能（省 Token）**：
  - 顶栏常驻红色按钮「■ 停止全部 AI（省 Token）」一键结束四个 AI 的全部后台进程；
  - 首页每张 AI 卡片都有独立的「■ 停止」；
  - 关闭主窗口时如果检测到还有 AI 在运行，会弹窗询问「停止全部并退出 / 不停止，直接退出 / 取消」；
  - 停止时按「启动时记录的 PID + `Runtime\<AI 子目录>` 路径匹配 + 子进程树」三层查找，可连带结束 `cmd / bat / node / python / claude / codex` 等整套进程，避免关了黑窗口后台还在扣 Token。
- **运行环境自动识别**：自动在 exe 同级查找 `Runtime\` 目录，四个 AI 就绪后卡片显示「✓ 运行程序已内置，可以直接用」。
- **纯 Qt 5.14.2 Widgets**：HTTPS 连通测试使用 Windows 自带 WinHTTP，SQLite 使用 Qt 自带 QSQLITE 驱动，启动外部程序使用 `ShellExecuteExW` 并记录 PID，不依赖 Python / Node 全局环境。

## 工程结构

```text
AIDeployStudio/
├── aideploy_studio.pro        qmake 工程文件（TARGET = AIDeployStudio，QT += core gui widgets sql）
├── main.cpp                   程序入口与命令行测试参数
├── mainwindow.h / .cpp        统一外壳：顶栏 + 左侧导航 + 首页 + 嵌入四个页面
├── guide_dialog.h / .cpp      新手向导（四步引导、配置写入、启动）
├── runtime_control.h / .cpp   进程追踪与停止（记录 PID、按目录/进程树结束、运行检测）
├── httpwin.h / .cpp           新手向导用的 WinHTTP 客户端
├── src/
│   ├── claude/                Claude Code 页面（命名空间 claude_page）
│   ├── codex/                 Codex CLI 页面（命名空间 codex_page）
│   ├── openclaw/              OpenClaw 页面（命名空间 openclaw_page）
│   └── hermes/                Hermes Agent 页面（命名空间 hermes_page）
├── app.rc / app.manifest      图标资源与高 DPI 清单
├── build.bat                  一键编译脚本（Qt 5.14.2 MinGW 7.3 32 位）
├── preview.png                首页预览图
├── 新手指南.md                给最终用户的零基础说明
└── 使用说明.md                工程使用 / 编译 / 命令行说明
```

## 编译方式

环境：**Qt 5.14.2 MinGW 7.3 32 位**。

- Qt Creator：打开 `aideploy_studio.pro`，选择 `Desktop Qt 5.14.2 MinGW 32-bit` 构建即可。
- 命令行：

```bat
set PATH=D:\Qt\5.14.2\mingw73_32\bin;D:\Qt\Tools\mingw730_32\bin;%PATH%
cd /d AIDeployStudio
mkdir build && cd build
qmake ..\aideploy_studio.pro
mingw32-make -j4
```

产物位于 `build\dist\AIDeployStudio.exe`，复制到「运行版」文件夹（与 `Runtime\` 及 Qt DLL 同级）覆盖旧 exe 即可。

也可以直接双击工程目录下的 `build.bat`。

## 运行版说明（不在本仓库内）

完整运行版 `AIDeployStudio-运行版\` 约 **1.2 GB**，其中 `Runtime\` 内置了四个 AI 的运行程序：

```text
AIDeployStudio-运行版/
├── AIDeployStudio.exe
├── Qt5Core.dll / Qt5Gui.dll / Qt5Widgets.dll / Qt5Sql.dll
├── libgcc_s_dw2-1.dll / libstdc++-6.dll / libwinpthread-1.dll
├── platforms/qwindows.dll
├── sqldrivers/qsqlite.dll
├── styles/qwindowsvistastyle.dll
├── Runtime/
│   ├── ClaudeCodePortable/
│   ├── CodexPortable-windows-x64/
│   ├── OpenClaw/
│   └── Hermes/
└── 新手指南.md
```

> 由于 GitHub 对单个文件有 100 MB 限制（运行版里 `codex.exe` 约 293 MB、`claude.exe` 约 235 MB），完整运行版无法通过普通 Git 仓库上传，因此本仓库只保存 Qt 源码工程和文档。需要分发时把整个运行版文件夹压缩后通过网盘 / U 盘分享即可；对方**不需要安装 Qt、Python 或 Node**，解压双击 `AIDeployStudio.exe` 就能用。

## 新手使用三步

1. 准备一个 API Key（新手推荐 DeepSeek，官网注册创建 Key 并充少量费用）。
2. 双击运行版里的 `AIDeployStudio.exe` → 点首页「新手一键开始（选 AI → 填 API Key → 直接用）」→ 选 AI、粘贴 Key、测试连接 → 「保存配置并启动」。
3. 用完点右上角红色「■ 停止全部 AI（省 Token）」，或直接关窗口并在提示里选「停止全部并退出」。

更详细的零基础步骤见 [`新手指南.md`](新手指南.md)。

## 命令行参数

| 参数 | 说明 |
|---|---|
| `--runtime <dir>` | 指定 Runtime 目录（默认自动查找 exe 同级或上级的 `Runtime`） |
| `--page <0..4>` | 启动后直接切页：0 首页 / 1 Claude / 2 Codex / 3 OpenClaw / 4 Hermes |
| `--wizard` | 启动后直接弹出新手向导 |
| `--snapshot <png>` | 抓主窗口截图后退出 |
| `--quit-after <ms>` | 显示若干毫秒后退出 |
| `--guide-shot <png>` | 打开新手向导首页截图后退出 |
| `--apply-test <app> <runtimeRoot> <providerId> <providerName> <baseUrl> <model> <apiKey>` | 只写配置并输出结果到 `<runtimeRoot>\_apply_test_result.txt` |
| `--stop-test <appIndex> <outFile>` | 停止指定 AI 进程（0 Claude / 1 Codex / 2 OpenClaw / 3 Hermes），并把结束进程数写入 `<outFile>` |

## 注意事项

- 整个运行版文件夹必须一起保留，不要只把 `AIDeployStudio.exe` 单独拿出去；`Runtime\` 与 exe 必须同级。
- API Key 和配置保存在运行版 `Runtime\` 对应子目录中，本仓库源码不包含任何明文 API Key 或写死 token，分享运行版前请确认已清理自己的配置。
- 首次运行若 Windows 弹出「已保护你的电脑」，点「更多信息」→「仍要运行」即可。
- 配置文件中的 OpenClaw 模板每次写入时随机生成 40 位本地 token。

## 相关文档

- [新手指南（零基础版）](新手指南.md)
- [使用说明（工程 / 编译 / 实现细节）](使用说明.md)

## 更新记录

- **2026-12-18**：四个原独立 Qt 上位机整合为单一工程 `AIDeployStudio`；加入内置 Runtime 自动识别与「新手一键开始」向导；新增「停止全部 AI / 单独停止 / 关窗提示」防 Token 持续消耗功能。