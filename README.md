# 芙芙启动器 Focus

从原版 1.7.3.1 的 Windows 桌面项目精简，保留原主页启动命令、游戏路径存储、启动前检查和诊断。完整的上游存档见 [master](https://github.com/kazewwk/FufuLauncher/tree/master)。这个分支不依赖 `lite`。

## Windows x64 版

1. 从 [GitHub Actions](https://github.com/kazewwk/FufuLauncher/actions?query=branch%3Afocus-120) 下载成功构建的 `Fufu-Focus-120-Windows-x64`，完整解压到独立、可写的文件夹。保留同目录的运行库和资源。
2. 打开 `FufuLauncher.exe`，首次运行按引导完成设置。点「浏览」选择国服 `YuanShen.exe` 或国际服 `GenshinImpact.exe`。
3. 在「帧率预设」选择 **120 FPS** 或「跟随游戏」，选择会自动保存。新包默认选中 120 FPS。启动游戏后可最小化窗口，完全退出启动器会停止本次跟踪。
4. 「游戏体积雾」读取当前客户端的游戏画质设置。退出游戏后可点「开启」或「关闭」，下次启动时由游戏读取。此选项只控制体积雾，远景雾不受影响。

主页读取 `Plugins/FuFuPlugin/config.ini`。选择 120 FPS 时写入 `FpsUnlock=1` 和 `TargetFps=120` 对应的 Value，选择「跟随游戏」时关闭帧率覆盖。其他配置保持原样。游戏运行时暂停编辑，若文件已被其他程序修改，界面会重新读取。

**本包未包含独立画面模块。** 首页标注「仅保存」时，帧率预设和远景去雾不会改变游戏画面。启动器不测量实时帧率。

体积雾开关独立于上述预设，只在识别到国服或国际服的自定义画质设置、两份记录一致且游戏已退出时可用。点击后会检查设置是否变动，仅改动两处体积雾数值并回读核对。若游戏使用其他格式，请在游戏内调整。

## 本地日志

在主页点「日志」，或访问 `%LOCALAPPDATA%\FufuLauncher\Logs`。最新文件为 `Fufu.log`，历史卷从 `Fufu.1.log` 到 `Fufu.19.log`，每卷不超过 10 MiB，合计最多 200 MiB，不预分配空间。原来的 `CrashLog.txt`、旧日志及同目录其他文件不纳入管理。

| 记录 | 含义 |
| --- | --- |
| `graphics_status` | 模块状态、帧率预设、远景去雾请求和游戏体积雾设置。`busy` 表示游戏运行中，`unknown` 表示未能读取 |
| `native_fog_saved` | 体积雾开关已写入并核对 |
| `launch_requested`、`start_failed`、`launch_cancelled` | 启动请求、失败阶段、取消 |
| `game_started`、`game_exit` | PID、创建时间、运行时长和十六进制退出码 |
| `application_error` | Windows 应用程序错误事件 1000 的故障模块和异常代码 |
| `diagnosis`、`monitor_failed` | 无匹配事件时的结论或跟踪失败 |
| `error` | 启动器错误类型、HRESULT 及可用的 Windows 错误码 |

诊断使用 UTC 时间。启动器通过程序名、PID 和进程创建时间匹配 Windows 事件，非零退出码不足以认定崩溃。进程在取得句柄前退出、系统未生成事件、权限不足、事件延迟或启动器提前关闭，都可能导致诊断信息不完整。故障模块也不一定是根因。

本地诊断不会写入启动命令行、登录票据、账号、完整路径或内存转储。已移除原有 Sentry 上报。新日志独立于原程序仍需使用的网络服务。

## 验证

[Windows 检查记录](https://github.com/kazewwk/FufuLauncher/actions?query=branch%3Afocus-120) 包含 WinUI 发布、成品文件检查、120 FPS 配置切换与诊断测试。测试使用临时文件和普通子进程，覆盖限额、并发写入、快速退出与事件关联。测试不启动游戏。

## 上游来源

| 项目 | 源码目录 | 原始提交 | 许可证 |
| --- | --- | --- | --- |
| 芙芙启动器 | [FufuLauncher](./FufuLauncher/) | [`1f9e009`](https://github.com/ChiyukiKazama/FufuLauncher/commit/1f9e009bb0bd1e3134a608728b40019f5f5742fa) · 2026-12-21 | [MIT](./FufuLauncher/LICENSE) |
| 核心插件 | [FufuLauncher.UnlockerIsland](./FufuLauncher.UnlockerIsland/) | [`83aa338`](https://github.com/ChiyukiKazama/FufuLauncher.UnlockerIsland/commit/83aa338168512d34885796bd990522cd48a7fb16) · 2026-12-20 | [AGPL-3.0](./FufuLauncher.UnlockerIsland/LICENSE) |
