# Fufu Lite

**Windows x64 原神启动器，支持国服和国际服。** 选好游戏程序后，点击「启动游戏」。成功启动后会记住路径和画质选项。启动器独立运行，无需安装插件宿主。

## 下载和使用

1. 在 [Windows 构建记录](https://github.com/kazewwk/FufuLauncher/actions?query=branch%3Alite) 打开最新一次成功的构建，下载 `Fufu-Lite-Windows-x64` 并解压到游戏目录以外的文件夹。
2. 打开根目录的 `FufuLiteLauncher.exe`，点「浏览」选择已安装的国服 `YuanShen.exe` 或国际服 `GenshinImpact.exe`。也可以直接粘贴游戏程序的完整路径。请只选择自己信任的游戏文件。
3. 按需勾选画质选项，点击「启动游戏」。如需更新或修复游戏，请先使用官方启动器。
4. 游戏运行时可最小化启动器。提前关闭启动器会结束本次跟踪，游戏会继续运行。

压缩包里的 `SOURCE.txt` 指向本次构建源码，`SHA256SUMS.txt` 列出文件摘要。也可以仅将 `FufuLiteLauncher.exe` 复制到独立目录运行。

## 本机日志与闪退排查

点击「打开日志」或在资源管理器地址栏输入 `%LOCALAPPDATA%\FufuLite\logs`。先查看最新的 `FufuLite.log`，再看 `FufuLite.1.log` 至 `FufuLite.19.log`。每卷最多 10 MiB，合计上限 200 MiB，写满后滚动淘汰最旧的分卷。日志按需写入，不会预占 200 MiB 空间。

| 日志项 | 含义 |
| --- | --- |
| `launch_requested`、`graphics_preferences` | 区服、能读到的游戏版本、选择的画质选项和写入结果 |
| `start_rejected`、`start_failed` | 无效路径、重复启动、取消授权或其他 Windows 启动错误 |
| `game_started`、`game_exit` | 本次进程 ID、创建时间、运行时长和十六进制退出码 |
| `application_error` | Windows 应用程序错误事件 1000 中匹配到的故障模块和异常代码 |
| `diagnosis` | 没有匹配事件时的检查结果和系统查询状态 |
| `monitor_unavailable`、`monitor_failed` | Windows 未返回可跟踪的进程句柄，或跟踪期间出错 |

启动器仅跟踪自己启动的游戏进程。游戏退出后，会按程序文件名、进程 ID 和进程创建时间核对系统事件。若上报延迟、没有读取权限或进程被强制结束，可能只有退出码。非零退出码本身无法证明发生了崩溃。故障模块也不一定是根本原因。

日志使用 UTC 时间，只保存在本机。程序不上传日志，不复制游戏聊天、账号数据、完整事件文本或内存转储。分享时只需截取出错那次从 `launch_requested` 开始的几行，并先检查内容。

## 启动时应用画质

两项默认关闭，只在勾选时尝试修改现有的游戏画质配置。

| 选项 | 范围 |
| --- | --- |
| 将 30 / 45 帧调至 60 帧 | 选择游戏内的 60 FPS 档位。无法解除 60 帧上限 |
| 关闭体积雾 | 关闭游戏内的体积雾选项。远景和环境雾仍可能存在 |

启动器在当前用户的注册表中记住路径和开关（`HKCU\Software\FufuLite`）。勾选后，在游戏启动前检查该区服的现有配置。仅对能识别的两份画质数据做相同修改。如配置缺失、格式不兼容或无法写入，跳过修改并继续启动。如果 Windows 返回启动失败，仅在配置未再次改变时尝试还原。

画质修改会保留。取消勾选只会停止下次应用，要恢复原来的档位，请在游戏设置里调整。离线测试使用样例配置和测试程序，尚未在真实客户端验证效果。

## 旧版插件与维护

`optional` 文件夹保留旧版的 `FufuLiteSettings.exe`、`FufuLite.dll` 和插件专用 `config.ini`。独立启动器不会加载该插件，也不会覆盖游戏的 `config.ini`。旧版插件的自定义帧率和环境去雾功能仍依赖兼容宿主，仅保留原有 7.3 兼容性检查，未经实机验证。第三方插件可能带来账号风险。

每次推送到 `lite` 后，GitHub Actions 会重新编译并运行离线测试。更新游戏后应分别核对启动、退出、两项画质设置及其他设置是否保持正常。构建成功不能证明新版本兼容。两份上游源码和历史保存在 [master](https://github.com/kazewwk/FufuLauncher/tree/master)。

## 从源码构建

首次配置会下载并校验 nlohmann/json v3.12.0 单头文件。离线构建时可预先放到 `build/deps/nlohmann/json.hpp`。Windows 需要 Visual Studio 2022 的 C++ 桌面开发工具、Windows SDK 和 CMake 3.20 以上版本。

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
cmake --install build --config Release --prefix dist
```

Linux 可以用 C++17 编译器运行配置、日志轮换和事件匹配测试。

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## 来源与许可

- 图形模块由 [UnlockerIsland 原始版本](https://github.com/kazewwk/FufuLauncher/tree/83aa338168512d34885796bd990522cd48a7fb16) 精简而来，保留上游的 [AGPL-3.0 许可](island/LICENSE)。此分支仅保留两项画面功能、原版兼容性检查和独立的本地配置。
- 启动器、设置面板、配置格式及测试沿用 [MIT 许可](panel/LICENSE)。原项目见 [芙芙启动器 1.7.3.1](https://github.com/kazewwk/FufuLauncher/tree/1f9e009bb0bd1e3134a608728b40019f5f5742fa)。
- [MinHook](island/MinHook/LICENSE.txt) 使用原仓库提供的静态库，构建前核对其文件摘要。
- [nlohmann/json v3.12.0](https://github.com/nlohmann/json/tree/v3.12.0) 使用 [MIT 许可](launcher/JSON-LICENSE.txt)。
