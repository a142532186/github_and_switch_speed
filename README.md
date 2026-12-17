# 网络加速上位机（Speed Qt）

把原来的 GitHubPP（Electron 套壳 + 远程 JSON 配置的 SOCKS5 代理）用 Qt 5.14.2 Widgets 重新实现成一台本机上位机，并增加了站点切换、节点管理、故障切换与隧道重试、测速对比、实时流量监控、Git 代理引流、CSV 记录等功能。当前内置 GitHub 源码加速与任天堂香港官网加速两套规则，顶部“加速站点”下拉框一键切换。

## 一、工程结构

```
D:\Qt_templates\speed\
├─ speed.pro               qmake 工程（QT += core gui widgets network charts，链接 wininet）
├─ main.cpp                入口，支持 --selftest <秒> 自测参数
├─ dialog.h / dialog.cpp   主界面（全部代码搭建 UI，风格与 ivtest 一致）
├─ appconfig.h / .cpp      配置结构体 + speed_config.json 读写
├─ proxyserver.h / .cpp    本地 HTTP 代理（CONNECT 隧道 + 普通 HTTP 转发 + 故障切换）
├─ socks5.h / .cpp         异步 SOCKS5 客户端（无认证 / 用户名密码认证）
├─ pacserver.h / .cpp      本地 PAC 服务（按域名规则返回 PROXY / DIRECT）
├─ systemproxy.h / .cpp    WinINET 注册表（AutoConfigURL / ProxyEnable）与 git 代理读写
├─ speedtest.h / .cpp      下载测速（直连 vs 代理）+ 节点 TCP 延迟测试
└─ release\                已编译并部署好运行库的可直接运行目录（speed.exe）
```

## 二、编译方式

与之前的工程完全一致：Qt 5.14.2 MinGW 32-bit。

- Qt Creator：打开 `D:\Qt_templates\speed\speed.pro`，选 Desktop Qt 5.14.2 MinGW 32-bit 构建即可。
- 命令行：

```
qmake speed.pro -spec win32-g++ CONFIG+=release
mingw32-make -j4
```

`release\` 目录下已放好 `speed.exe` 及运行所需的 Qt5Core/Gui/Widgets/Network/Charts.dll、platforms\qwindows.dll 等，双击即可运行。

## 三、功能说明

### 1. 加速控制（顶部控制条）
- **启动 / 停止加速**：一键启动本机代理（默认 127.0.0.1:30912）并接管 Windows 系统代理；停止时把启动前的系统代理状态原样还原（AutoConfigURL / ProxyEnable / ProxyServer 三项）。
- **加速站点下拉框**：`GitHub 源码加速` / `任天堂香港官网` / `自定义域名规则`。切换后自动替换域名规则与测速文件并保存到 `speed_config.json`（字段 `site`）。任天堂香港预设包含 nintendo.com、nintendo.com.hk、nintendo.net、nintendo.co.jp、i3.ytimg.com。
- **两种模式**
  - PAC 智能模式：启动本地 PAC 服务（默认 127.0.0.1:30913），把系统 `AutoConfigURL` 指向它，只有命中域名规则的请求才走代理（与原 GitHubPP 行为一致）。
  - 全局代理模式：把系统 `ProxyEnable=1, ProxyServer=127.0.0.1:30912`，所有走系统代理的流量都进本机代理；未命中域名规则的连接由本机代理自动直连。
- **节点选择**：下拉框实时切换当前节点，运行中切换立即生效。
- **同时设置 Git 命令行代理**：勾选后启动时写入 `git config --global http.proxy/https.proxy = http://127.0.0.1:30912`，停止时自动取消——补上了原版只改 PAC 导致 Git Bash 里 `git clone` 照样慢的短板。
- **记录 CSV 流量日志**：勾选后每次启动在 `exe目录\data\yyyyMMdd_HH_mm_ss\traffic.csv` 按秒记录下行/上行速率、累计字节、活跃连接数、请求数、失败数（与你 ivtest 里"开始记录"的思路一致）。

### 2. 实时监控
- **KPI 卡片**：当前节点、下行速率、上行速率、活跃连接、累计流量、请求/失败数。
- **实时速率曲线**：QChart 双曲线（下行绿 / 上行橙），滚动显示最近 60 秒（120 个采样点，500ms 一个），Y 轴自动取整缩放。
- **连接明细表**：时间、类型（HTTPS/HTTP）、主机、端口、节点、状态、上行、下行；失败连接标红并带悬浮原因；最多保留 300 行。

### 3. 节点管理
- 表格显示所有节点的启用状态、名称、地址、端口、用户名、密码、延迟。
- 双击行回填下方表单；支持添加、修改选中、删除选中、设为当前节点。
- **测试全部节点延迟**：对每个启用节点做 TCP 握手测延迟（3 秒超时），按 <100ms 绿 / <250ms 橙 / 其余红显示。
- **从远程配置导入**：从 `importUrl`（默认为原 GitHubPP 使用的配置地址）拉取 JSON，自动解析 `socks5`（`ip:port:user:pass`）和 `domainList`（字符串或 `{host,ip}`），去重后加入节点与域名规则。
- **多节点故障切换**：当前节点连接失败时自动按顺序尝试下一个启用节点，并同步更新下拉框与 KPI 节点名，日志里有记录。
- **假连通检测与隧道重试**：SOCKS5 握手超时 2.5 秒，失败自动重试一次；隧道建立后若 1 秒内收不到节点任何回包（典型“握手成功但不转发”的假连通），立即断开该隧道并对节点重试，最多尝试 3 次；仍无回包或在收到首个字节前断开的，会把缓存的客户端数据（如 TLS ClientHello）原样重放到直连链路，对浏览器无感，且不会因单次失败把后续所有请求都切去直连。

### 4. 域名规则
- 纯文本编辑，每行一个域名，子域名自动匹配（`github.com` 同时匹配 `raw.github.com`）；留空表示全部走代理。
- 提供“任天堂香港规则”“GitHub 规则”快捷按钮；手动点“保存并应用”会切换为自定义规则。顶部下拉框与这里保持同步。

### 5. 测速对比
- 测速文件默认 `codeload.github.com/BurntSushi/ripgrep/tar.gz/refs/tags/14.1.1`（约 580KB，可改）。
- 先直连下载 15 秒，再经本机代理下载同一文件，显示直连/加速速率、首字节时间、提升倍数，并在下方输出明细。

### 6. 运行日志
- 所有启停、切换、导入、失败、测速事件带时间戳记录，可清空、另存为 txt。

## 四、实现要点（与原 GitHubPP 的对应关系）

| 原 GitHubPP（Electron） | 本 Qt 上位机 |
|---|---|
| Electron 渲染进程里用 Node 的 http/net 起本地代理 | `ProxyServer`：QTcpServer + QTcpSocket 事件驱动，原生实现 HTTP 代理与 CONNECT 隧道 |
| 第三方 `SocksClient` 连上游 SOCKS5 | `Socks5Connector`：手写 SOCKS5 握手状态机（支持无认证与用户名密码） |
| 远程 JSON 只有 1 个节点、写死共享账号 | 多节点表持久化、延迟测试、故障切换、支持远程导入 |
| 只写 `AutoConfigURL`，停止时清空 | 启动前快照三项注册表，停止时原样还原，并调用 `InternetSetOption` 立即生效 |
| 加速不了 git 命令行 | 可选联动 `git config --global http.proxy / https.proxy` |
| 无任何观测界面 | KPI + 速率曲线 + 连接明细 + CSV 记录 + 日志 |
| 无法衡量效果 | 一键直连/加速对比测速 |
| 包内带根证书私钥（未使用） | 完全没有证书相关代码，不做 HTTPS 中间人解密 |

## 五、配置与数据文件

- `release\speed_config.json`：首次运行自动生成，位于 exe 同目录。字段：
  - `localProxyPort` / `pacPort`：本地代理与 PAC 端口（默认 30912 / 30913）
  - `mode`：`pac` 或 `global`
  - `gitProxy` / `csvRecord`：两个勾选项
  - `activeNode`：当前节点下标
  - `importUrl` / `speedTestUrl`：远程导入与测速地址
  - `nodes`：节点数组（name/host/port/user/pass/enabled）
  - `domains`：域名规则数组
- `release\data\...\traffic.csv`：开启记录后生成。
- `release\selftest.log`：仅 `--selftest` 自测模式生成，正常使用不会产生。

## 六、注意事项

1. 首次运行若 Windows 防火墙弹窗，允许"专用网络"即可（只监听 127.0.0.1，不对外网开放）。
2. 程序被任务管理器强杀时来不及还原系统代理：重新打开本程序点一次"启动"再"停止"即可还原，或手动把 `HKCU\...\Internet Settings` 下 `AutoConfigURL` 清空、`ProxyEnable` 置 0。
3. 默认节点沿用原 GitHubPP 配置里的共享节点（`119.91.62.94:52150`），属于公开共享资源，随时可能失效；失效后在"节点管理"里换自己的 SOCKS5 节点即可。
4. 测速的"直连"阶段不经过代理，若本机直连 GitHub 完全不通，该阶段会显示失败，属正常现象。
5. 关闭窗口会自动停止加速并还原系统代理、清除 Git 代理。