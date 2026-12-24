# 芙芙启动器 Focus

从原版 1.7.3.1 的 Windows 桌面项目精简，保留原主页启动命令、游戏路径存储、启动前检查和诊断。完整的上游存档见 [master](https://github.com/kazewwk/FufuLauncher/tree/master)。这个分支不依赖 `lite`。

## 当前范围

在首页选中游戏程序，国服为 `YuanShen.exe`，国际服为 `GenshinImpact.exe`。原启动器会保存游戏目录。启动后可以最小化窗口，完全退出启动器会停止本次跟踪。

- 首页只保留路径、画面配置摘要、进程状态、启动按钮与日志入口。移除了主页的资讯、签到、便笺、快捷工具及其显示组件，收起侧栏并精简托盘。取消了额外程序联动、截图服务、帧率浮窗和多项后台任务。
- 原始画面配置仍为 120 FPS 和去雾，其余布尔选项在随附模板中关闭。已有安装的运行时配置可能不同。界面展示读取到的配置，不据此判断渲染结果。
- **不能保证独立启用上述效果。** 存档中启动器工程只附带画面配置，另一个工程保留原始模块源码。此次没有改动游戏进程加载机制、签名信任决策、游戏版本保护或原始图形模块。未随此分支发布画面模块或集成运行包，未在真实原神客户端验证 120 帧和环境雾。
- 为保留原启动服务和它所依赖的类型，部分其他页面、数据服务和原始模块源码留在仓库中。此分支不清除已有用户配置。初次运行仍有原版协议和安全检查。

## 本地日志

在主页点「打开日志」，或访问 `%LOCALAPPDATA%\FufuLauncher\Logs`。最新文件为 `Fufu.log`，历史卷从 `Fufu.1.log` 到 `Fufu.19.log`，每卷不超过 10 MiB，合计最多 200 MiB，不预分配空间。原来的 `CrashLog.txt`、旧日志及同目录其他文件不纳入管理。

| 记录 | 含义 |
| --- | --- |
| `launch_requested`、`start_failed`、`launch_cancelled` | 启动请求、失败阶段、取消 |
| `game_started`、`game_exit` | PID、创建时间、运行时长和十六进制退出码 |
| `application_error` | Windows 应用程序错误事件 1000 的故障模块和异常代码 |
| `diagnosis`、`monitor_failed` | 无匹配事件时的结论或跟踪失败 |
| `error` | 启动器错误类型、HRESULT 及可用的 Windows 错误码 |

诊断使用 UTC 时间。启动器通过程序名、PID 和进程创建时间匹配 Windows 事件，非零退出码不足以认定崩溃。进程在取得句柄前退出、系统未生成事件、权限不足、事件延迟或启动器提前关闭，都可能导致诊断信息不完整。故障模块也不一定是根因。

本地诊断不会写入启动命令行、登录票据、账号、完整路径或内存转储。已移除原有 Sentry 上报。新日志独立于原程序仍需使用的网络服务。

## 验证

[Windows 检查记录](https://github.com/kazewwk/FufuLauncher/actions?query=branch%3Afocus) 分别验证 WinUI 工程与独立的诊断测试。测试使用临时文件和普通子进程，覆盖限额、并发写入、快速退出与事件关联。测试不启动游戏。

## 上游来源

| 项目 | 源码目录 | 原始提交 | 许可证 |
| --- | --- | --- | --- |
| 芙芙启动器 | [FufuLauncher](./FufuLauncher/) | [`1f9e009`](https://github.com/ChiyukiKazama/FufuLauncher/commit/1f9e009bb0bd1e3134a608728b40019f5f5742fa) · 2026-12-21 | [MIT](./FufuLauncher/LICENSE) |
| 核心插件 | [FufuLauncher.UnlockerIsland](./FufuLauncher.UnlockerIsland/) | [`83aa338`](https://github.com/ChiyukiKazama/FufuLauncher.UnlockerIsland/commit/83aa338168512d34885796bd990522cd48a7fb16) · 2026-12-20 | [AGPL-3.0](./FufuLauncher.UnlockerIsland/LICENSE) |
