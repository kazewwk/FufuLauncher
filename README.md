# Fufu Lite

**Windows x64 · 原神 7.3 · 帧率与雾气**

这个分支把芙芙的两项画面设置保留在一个独立插件里，配套一个中文设置面板。程序不管理账号、不联网更新，也不提供游戏启动或插件加载功能。使用前需要已有的兼容插件宿主。原项目的两份源码和历史保存在 [master](https://github.com/kazewwk/FufuLauncher/tree/master)。

| 设置 | 默认值 | 作用 |
| --- | --- | --- |
| 解锁帧率 | 关闭 | 开启后使用指定的目标帧率 |
| 目标帧率 | 120 FPS | 可填 1 至 1000 的整数。实际帧率取决于硬件、负载和同步设置 |
| 去除环境雾气 | 关闭 | 单独控制环境雾效，不改变视野角度 |

## 下载与使用

在 [Windows 构建记录](https://github.com/kazewwk/FufuLauncher/actions?query=branch%3Alite) 里选择成功的构建，下载 `Fufu-Lite-Windows-x64`。压缩包中的 `SOURCE.txt` 指向本次构建的源码，`SHA256SUMS.txt` 给出文件校验值。

1. 解压到独立、可写的文件夹。保留同一目录下的 `FufuLiteSettings.exe`、`FufuLite.dll` 和 `config.ini`。请勿覆盖游戏自身的同名配置文件。
2. 运行设置面板，勾选需要的效果并保存。面板只写入本插件的设置。若文件已被其他程序改写，请重新打开面板。
3. 由兼容宿主在游戏启动时加载插件。面板无需常驻。设置变更在下一次启动时读取，关闭两个开关后插件不会启用任何画面修改。

仅适用于与原始 7.3 版本资料匹配的国服或国际服 Windows x64 客户端。实际游戏兼容性尚未验证，第三方插件可能触发账号处罚。请遵守所在服务器的规则。

## 版本维护

识别不到受支持的客户端，或任一已选功能未通过初始化检查，插件都会停止启用画面修改。即使仍显示 7.3，热更新也可能改变兼容性。程序不会下载补丁或自动尝试未知版本。

每次推送到 `lite` 后，GitHub Actions 会重新编译和运行离线测试。游戏版本更新后，请先核实兼容性，再按以下清单记录验证结果。改动版本号不能证明兼容。

| 验证场景 | 应观察到的结果 |
| --- | --- |
| 两项关闭 | 游戏使用原有设置 |
| 仅开帧率 | 比较相同场景的帧率，雾效保持原状 |
| 仅开去雾 | 固定时间和视角比较雾效，目标帧率保持原状 |
| 两项同时开启 | 两项效果互不影响 |
| 无效配置或未知客户端 | 两项均停用，游戏能正常运行 |

记录客户端地区、完整版本、测试日期以及四组开关的实际结果。只有测试通过的客户端才应标为已验证。

## 从源码构建

Windows 需要 Visual Studio 2022 的 C++ 桌面开发工具、Windows SDK 和 CMake 3.20 以上版本。

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
cmake --install build --config Release --prefix dist
```

Linux 可以用 C++17 编译器运行配置测试。

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## 来源与许可

- 图形模块由 [UnlockerIsland 原始版本](https://github.com/kazewwk/FufuLauncher/tree/83aa338168512d34885796bd990522cd48a7fb16) 精简而来，保留上游的 [AGPL-3.0 许可](island/LICENSE)。此分支仅保留两项画面功能、原版兼容性检查和独立的本地配置。
- 设置面板、配置格式及测试沿用 [MIT 许可](panel/LICENSE)。原项目见 [芙芙启动器 1.7.3.1](https://github.com/kazewwk/FufuLauncher/tree/1f9e009bb0bd1e3134a608728b40019f5f5742fa)。
- [MinHook](island/MinHook/LICENSE.txt) 使用原仓库提供的静态库，构建前核对其文件摘要。
