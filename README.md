# 网络加速上位机（Speed Qt）

> [!IMPORTANT]
> ## 📦 便携运行版（免安装 · 解压即用）
> **直接下载：[SpeedQt_V7_Portable.zip](https://github.com/a142532186/github_and_switch_speed/raw/main/SpeedQt_V7_Portable.zip)**（约 14.7 MB）
>
> 已内置 Qt 5.14.2 与 OpenSSL 1.1 全部 32 位运行库，**无需安装 Qt、OpenSSL 或编译环境**；下载解压后双击 `speed.exe` 即可运行。
>
> SHA-256：`F1C81E0E0177F11FD00AD7412F14FC2999ED289B4A8F544A7D76358F90565E9D`

> 本仓库同时收录另一个独立 Qt 项目：[AIDeploy Studio —— 四合一 AI 桌面工作台（Claude Code / Codex CLI / OpenClaw / Hermes Agent）](AIDeployStudio/README.md)。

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
3. 默认节点沿用原 GitHubPP 配置里的共享节点（`119.91.62.94:52150`），属于公开共享资源，随时可能失效；失效后在“节点管理”里换自己的 SOCKS5 节点即可。V3 另外加入了 3 个联网筛选出的公共免费备用节点（公共-越南01 / 公共-韩国01 / 公共-香港01，无认证、可在节点管理中手动选择），它们仅用于任天堂站点，带宽有限且可能随时失效，不建议作为主力。
4. 测速的“直连”阶段不经过代理，若本机直连 GitHub 完全不通，该阶段会显示失败，属正常现象。
5. 关闭窗口会自动停止加速并还原系统代理、清除 Git 代理。

## 七、V3 更新：香港任天堂专项优化与免费方案实测（2026-12-17）

### 1. V3 代码改进（只影响任天堂域名）
- **节点 + 直连双路竞速**：对 `nintendo.com / nintendo.com.hk / nintendo.net / nintendo.co.jp / nintendo.hk / i3.ytimg.com` 的 HTTPS CONNECT 请求，本地代理同时启动“节点隧道”和“直连”两条路径，先返回上游首字节的路径生效，另一条立刻释放。浏览器不会再因节点“握手成功但不转发”的假连通卡 30 秒。
- **900ms 节点优先**：直连候选延迟 900ms 才发送 TLS ClientHello，节点正常时（约 0.3–0.5 秒回包）优先走节点高速链路；节点握手失败则直连立即启动；节点假死 8 秒仍无回包会自动改走纯直连重试。
- **不影响 GitHub**：非任天堂站点继续使用原来的节点优先 + 故障切换逻辑，并且公共免费备用节点不会参与 GitHub 等站点的故障切换。

### 2. 实测对比（合肥电信网络，2026-12-17）
| 方案 | 任天堂静态资源实测 | 结论 |
|---|---|---|
| 本机直连（www.nintendo.com 单资源 249 KB） | 3.3–12 秒，约 20–80 KB/s，偶发超时 | 能开但慢且波动大 |
| 原付费节点“闪游-广州” | 正常时 0.37–0.44 秒（约 560 KB/s）；5 次中约 2–3 次假连通/断连 | 质量不稳，但成功时明显最快 |
| V3 双路竞速（8 个资源并发） | 多轮全部 HTTP 200，不再卡死/报 000；节点正常时单资源 0.4–1.6 秒，节点失败时自动切直连，最快一轮约 5 秒完成；网络拥塞时个别直连大资源仍可能接近 20–25 秒 | 卡死和失败问题解决，速度受直连带宽限制 |
| V2（仅节点重试 + 1 秒超时） | 6.5–21 秒，偶发连接失败/超时 | 已明显改善但仍有失败 |
| 公共免费 SOCKS5（见下） | 17–44 KB/s，多数 15 秒内下载不完或不稳定 | 只适合当备用，不适合当主力 |

### 3. 联网搜索到的免费加速方法及实测结论
- **公共 DNS**：任天堂官方支持文档建议 Switch 改用 Google DNS `8.8.8.8 / 8.8.4.4`，Cloudflare 建议 `1.1.1.1 / 1.0.0.1`。本机实测阿里/腾讯 DNS 对 `www.nintendo.com.hk` 只返回单个 Fastly IP `146.75.45.55`；Google/Cloudflare DNS 返回 4 个 Fastly IP（`151.101.1.55 / .65.55 / .129.55 / .193.55`）。实测最快边缘 IP `151.101.193.55` 下载 249 KB 用时 4.8 秒（约 52 KB/s），比默认 5.7 秒只快约 20%，且不同 IP 波动大（部分 IP 10 秒都下不完），单独改 DNS 不能根治。
- **IPv6 直连**：`www.nintendo.com` 有 AAAA 记录 `2a04:4e42:7b::311`，但当前宽带没有分配全局 IPv6 地址，本机 IPv6 不可用。
- **Cloudflare WARP（1.1.1.1 免费版）**：原理是把流量接到 Cloudflare 最近节点再出网，海外用户可改善线路；中国大陆到 WARP 入口经常被干扰/限速，且需要额外安装客户端，本软件未集成，建议仅作为备选自行测试。
- **Watt Toolkit（原 Steam++，开源免费）**：主打 Steam/GitHub/Discord 等本地反代加速，搜索未发现针对任天堂官网的规则，不适用。
- **biubiu / 雷神 / 灵缇等商业游戏加速器**：有 Switch 港服节点和免费试用时长，但属于独立客户端/热点共享方案，不能把节点导入本软件。
- **公开免费 SOCKS5 代理**：从 ProxyCheck、Geonode、Proxifly、monosans、TheSpeedX 等公开列表抓取了香港及日/新/美/韩等地区共 8000+ 条候选，先做 SOCKS5 握手筛选出 216 条可连通任天堂 443 的节点，再实际下载测速：绝大多数无法完成 249 KB 下载，完整可用的速度仅 17–44 KB/s（如越南 `180.93.202.202:1080`、韩国 `121.169.46.116:1090`、香港 `103.106.191.252:1080`），和直连差不多甚至更慢，并且公共代理存在被记录访问域名、随时失效的风险。已把表现相对最好的 3 条加入“节点管理”作为备用，默认仍选原付费节点。

## 八、V4 更新：全局 HTTP/HTTPS 代理修复与模式说明（2026-12-17）

### 1. 两种模式分别是什么意思
- **PAC 智能模式（推荐）**：只修改 Windows 的自动代理脚本（AutoConfigURL），浏览器访问域名列表内（默认任天堂香港）的网址时走 `127.0.0.1:30912` 本地代理，其它网站和局域网连接保持原来的直连方式，不影响日常上网。
- **全局 HTTP/HTTPS 代理**：把 Windows 系统的手动代理设置为 `http=127.0.0.1:30912;https=127.0.0.1:30912`。这样**所有网站的浏览器 HTTP/HTTPS 请求**都会先进入本机代理，再由本程序判断：命中域名列表的走节点/任天堂双路竞速，未命中的由本机直连放行。它只接管 HTTP/HTTPS（浏览器、使用 WinINET/系统代理的程序），**不是 VPN**：不会接管 UDP/QUIC、游戏机、Switch 或不读取系统代理的程序，也不能让被屏蔽的境外网站自动可访问。

### 2. V4 修复内容
- **修复全局模式自环卡死的根本原因**：此前程序内部向上游发起的 Qt 连接也会读取 Windows 系统代理，开启全局模式后系统代理指向 `127.0.0.1:30912`，导致程序自己连自己，出现请求洪泛、页面全部超时、流量为 0。V4 在 `main()` 启动时关闭 Qt 的系统代理自动探测，只允许程序按代码明确指定的 SOCKS5 节点或直连出网（测速页仍使用显式代理设置）。
- 全局模式不再使用单个 `127.0.0.1:端口`，改为只声明 `http=` 和 `https=`，避免 FTP / SOCKS 等其它协议也被错误地指向本地 HTTP 代理而出现异常。
- 全局模式会把 `ProxyOverride` 设为 `localhost;127.*;<local>`，防止系统里遗留的旁路规则把任天堂域名绕过代理；停止时连 `ProxyOverride` 一起还原。
- 界面增加模式说明条和下拉框提示，明确 PAC 与全局 HTTP/HTTPS 代理的区别和适用范围；标题更新为 V4。
- 任天堂双路竞速、节点选路和 GitHub 原有逻辑均保持不变。
- V4 实测（隔离端口 30922，全局模式）：`http://www.baidu.com` 200/0.03s、`https://www.baidu.com` 200/0.06s、`https://mcs.doubao.com` 正常建立 TLS、任天堂 `main.css` 200/1.25s（约 185 KB/s），不再出现请求洪泛或 0 字节；停止后 `ProxyEnable`、`ProxyServer`、`ProxyOverride`、`AutoConfigURL` 均完整还原。

## 九、V5 更新：修复测速对比并加入内置测试功能（2026-12-18）

### 1. 为什么之前测速对比用不了
Qt 的 `QNetworkAccessManager` 走 HTTPS 依赖 OpenSSL 运行库，而程序目录没有带 `libssl-1_1.dll` / `libcrypto-1_1.dll`，因此点击测速会立刻得到 `TLS initialization failed`，直连与加速两个阶段都失败。V5 已把 32 位 OpenSSL 1.1 运行库一并放入 `release`、`dist` 和便携压缩包。

### 2. V5 改进
- 点击“开始测速”时如果加速尚未启动，会自动启动加速再进行测试，不再弹出“需要先启动加速”直接拒绝。
- 增加测速实时进度显示（当前阶段、已下载数据量、已用时间、是否收到首字节）；修正测速完成后速度提升倍率被清空的问题。
- 停止加速时会自动取消正在进行的测速并恢复按钮状态，避免按钮一直灰掉。
- 新增命令行测试模式：`speed.exe --speedtest [URL]`，无需打开窗口即可依次测试直连和经本地代理两条路径，结果写入 exe 同目录的 `speedtest_result.txt`。
- 版本号更新为 V5；任天堂节点与双路竞速逻辑保持不变。
- 实测（`main.css`）：直连约 2.7 MB/s、经本地代理约 2.2 MB/s，两阶段均成功返回数据。

## 十、V6 更新：醒目测速结论 + 测速零残留（2026-12-18）

### 1. 醒目的测速结果
- 测速页新增大幅结果横幅：
  - 绿色：加速有效，用大字号显示 `▲ 加速有效  提升 X.XX ×`，同时显示加速 / 直连速率与提升百分比。
  - 红色：加速未提升（`▼ 加速未提升 X.XX ×`、慢百分比）或任一路径失败（`✕ 测速失败`）。
- “速度提升”卡片与加速速率数值同步变绿 / 变红，测速过程中为蓝色“测速进行中”。

### 2. 测速不留垃圾文件
- GUI 测速不创建文件；测速开始、完成、取消和停止加速时会清理程序目录中旧版本遗留的 `speedtest_result.txt` 以及 `speedtest_tmp_*.txt` 临时文件。
- 命令行 `--speedtest` 改为在测速过程中写 `speedtest_tmp_XXXXXX.txt`（`QTemporaryFile`），测试结束、超时或失败退出前自动删除；同时输出 `RESULT` 与 `SUMMARY verdict=GREEN_UP/RED_DOWN/RED_FAIL ratio=...` 到标准输出。不再留下 `speedtest_result.txt`。

## 十一、V7 更新：双站点长期稳定测速 + 智能选路 + 节点补充（2026-12-18）

### 1. 联网调研的免费加速方法结论
- 重新抓取并扫描 stormsia、GeoNode、TheSpeedX、monosans、mmpx12、roosterkid、proxifly、proxyscanner、ProxyFreeOnly 等公开代理列表，共 8618 条 SOCKS5 候选，仅 13 条能完整下载；最快的香港公共节点 `101.42.108.34:1080` 实测约 422.7 KB/s（任天堂）/ 394.3 KB/s（GitHub），但短时间后即超时失效；207 条公开 HTTP 代理 0 条能完整下载。
- 结论：公共免费代理只能作备用，不能作为长期稳定主力；因此保留实测成功时可达 1–6 MB/s 的付费节点“闪游-广州”为主节点，把 `101.42.108.34:1080`（公共-香港02）、`223.254.131.51:10802`（公共-香港03）加入节点列表并默认禁用，原公共越南/韩国/香港01 仍保留但禁用。
- 修复了旧 `dist/speed_config.json` 里 `activeNode=3` 且只启用失效的“公共-香港01”、付费节点被禁用，导致开启加速实际回落到直连的问题：V7 配置改为 `activeNode=0`、启用闪游-广州、`site="both"`、域名同时包含任天堂系与 GitHub 系。

### 2. 长期稳定测速（不再是 1 秒瞬时值）
- 任天堂香港与 GitHub 各测“直连 / 经本地代理”两条路径，每条路径 3 轮；每轮先给最多 10 秒连接/节点重试/首字节宽限（首字节延迟单独统计为 ttfb），收到首字节后连续下载 5 秒稳态窗口，文件提前下完自动续下同一 URL 填满窗口。
- 每轮计算真实网络字节吞吐（请求头 `Accept-Encoding: identity`，禁止 gzip 透明压缩，避免压缩比虚增成绩），取 3 轮中位数作为“稳定值”，同时记录最小/最大轮值与成功轮次 `x/3`。
- 智能选路判定：加速中位数高于直连且至少 2/3 轮成功才显示绿色 `▲ 加速有效 提升 X.XX ×` 并对该站点应用节点；若更慢或加速成功不足 2 轮则显示红色并自动切回直连，保证“开启加速后的长期稳定值不低于不开”。
- 测速阶段临时强制 `siteOverride=node` 且 ProxyServer 禁止偷偷回落直连，确保“加速”阶段真实反映节点路径；测速结束后清除覆盖，按结果持久化 `nintendoRoute/githubRoute` 并立即应用到正在运行的代理。
- 测速页改为“任天堂香港 / GitHub”两个并排结果面板，各自显示绿色/红色结论、直连稳定值、加速稳定值、提升倍数与已应用路线；测速结束后仍清理 `speedtest_result.txt` / `speedtest_tmp_*.txt`，不留垃圾文件。

### 3. 节点与代理稳定性优化
- 节点握手失败最多重试 3 次；节点隧道建立后 1.5 秒无回包判为假连通并快速重试（最多 3 次尝试），比 3 秒超时重试更快恢复；修复测速模式下超时后回落直连导致“测速虚高”的问题。
- 保留任天堂双路竞速（节点仅提前 150ms 起跑），减少节点低延迟但持续速度低时抢占直连的问题。
- 默认测速文件：任天堂 `https://www.nintendo.com/hk/assets/css/main.css`（约 2.1 MB 未压缩）；GitHub 原 `codeload.github.com/BurntSushi/ripgrep/tar.gz/...`（581 KB 小文件）在节点路径下需频繁发新请求、易触发节点握手不稳，V7 改用 `https://raw.githubusercontent.com/torvalds/linux/master/MAINTAINERS`（约 958 KB 稳定文本文件，且 `raw.githubusercontent.com` 在节点的可用性实测更好）。

### 4. V7 实测结果（合肥电信，2026-12-18，多轮实测）
- 命令行完整双站测速（旧 GitHub codeload 文件）：任天堂直连 64.1 KB/s → 加速 1144.1 KB/s（3/3 轮，17.85 ×，绿色）；GitHub 直连 10.6 KB/s → 加速 1142.5 KB/s（2/3 轮，107.58 ×，绿色）。
- 切换 GitHub 测速文件后命令行单站测速（`raw.githubusercontent.com/.../MAINTAINERS`）：直连 44.9 KB/s → 加速 1164.5 KB/s（3/3 轮，25.95 ×，绿色，首字节中位数 351 ms）。
- 最新 GUI 完整测速（网络时段波动较大）：任天堂直连本轮异常升至 5.11 MB/s（3/3 轮），加速 563.8 KB/s（2/3 轮）→ 面板红色 `▼ 加速未提升 0.11 ×`，程序自动改走直连（保证不比不开慢）；GitHub 直连 3 轮均首字节超时，加速 886.8 KB/s（3/3 轮）→ 绿色 `▲ 加速可用（直连失败）`，自动应用节点加速。
- 结论：直连与节点的速度随运营商时段波动明显，V7 不在代码里“固定吹绿”，而是每次用 3 轮 × 5 秒稳态中位数实测，只在加速中位数更高且至少 2/3 轮成功时应用节点，否则自动直连，确保开启加速后的实际下载速度不低于不开加速。
- 测速结束后 `dist` 目录无 `speedtest*` 残留文件；完整双站点测速耗时约 1–1.5 分钟（网络慢或节点重试时略长）。
