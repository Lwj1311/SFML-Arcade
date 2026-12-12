# SFML Arcade

三个用 SFML 3.1.0 写的独立小游戏，放在同一个仓库里，共用一套 CMake 预设、构建脚本和调试配置。每个游戏编译成自己的可执行文件，源码互不依赖。

| 目录 | 目标 | 说明 |
| --- | --- | --- |
| `Snake/` | `NeonSnake` | 霓虹风格贪吃蛇 |
| `ZombieShooter/` | `ZombieShooter` | 俯视角僵尸射击（WIN32 子系统，无控制台） |
| `Han/` | `han_client` | 《悬泉渡》——汉代边塞题材的叙事原型，带独立的叙事引擎和 53 项单元测试 |

三道程序共用同一套 SFML 目标与构建配置，但各自持有 `src/` 和资源目录，互不干扰。

## 环境要求

- Windows x64，Visual Studio 2022（MSVC v143 工具集）
- CMake 3.21+
- Ninja
- vcpkg，且已在本机安装 SFML 3.1.0（外加 `nlohmann-json`，供 `Han` 使用）

依赖走的是 vcpkg 的 **classic 安装树**，不是清单（manifest）模式：构建时直接链接 `%VCPKG_ROOT%/installed/x64-windows`，不联网拉 baseline、不重新编译依赖。

当前 `CMakePresets.json` 里的路径是按本机环境硬编码的，换机器要改：

```json
"CMAKE_MAKE_PROGRAM": "D:/Vcpkg/ninja-win/ninja.exe",
"VCPKG_INSTALLED_DIR": "$env{VCPKG_ROOT}/installed",
"CMAKE_PREFIX_PATH": "$env{VCPKG_ROOT}/installed/x64-windows"
```

`VCPKG_ROOT` 取自环境变量；`scripts/build.bat` 里还写死了 `vcvars64.bat` 的路径，换 VS 版本时同样要改。

## 构建

Ninja 本身不是编译器，仍然要 `cl.exe` 的 `INCLUDE`/`LIB` 环境，所以命令必须在 MSVC 开发环境里执行。用脚本时会自动调 `vcvars64.bat`：

```powershell
scripts\build.bat                # 构建全部目标（Debug）
scripts\build.bat release        # Release
scripts\build.bat debug NeonSnake   # 只构建单个目标
```

也可以手动执行（需先进入 x64 Native Tools 命令提示符或 Developer PowerShell）：

```powershell
cmake --preset debug
cmake --build --preset debug
```

Ninja 是单配置生成器，Debug 与 Release 各用一个构建目录（`build/debug`、`build/release`）。

## 运行

产物按子目录摆放，资源会由 POST_BUILD 拷到对应 exe 旁边：

```
build/debug/Snake/NeonSnake.exe
build/debug/ZombieShooter/ZombieShooter.exe
build/debug/Han/han_client.exe
```

`han_client` 支持几个命令行开关，便于无头验证：

```powershell
build\debug\Han\han_client.exe --check          # 只加载剧情数据后退出
build\debug\Han\han_client.exe --frames 5       # 渲染 5 帧后退出
build\debug\Han\han_client.exe --campaign       # 章节结束自动进入下一章
```

## 调试

`.vscode/launch.json` 里为每个游戏准备了 Debug / Release 两条配置，用 `cppvsdbg`（MSVC 调试引擎），工作目录分别指向各自的产物目录；`preLaunchTask` 会先跑增量编译。VS Code 打开仓库根目录，按 F5 选配置即可。

社区版 VS Code（含 Trae 等衍生发行版）用不了 `cppvsdbg`，`Han/.vscode/launch.json` 里另备了一份 CodeLLDB 的配置。

## 测试

`Han` 的叙事引擎有独立测试目标：

```powershell
build\debug\Han\han_narrative_tests.exe
# 或
ctest --test-dir build/debug --output-on-failure
```

## 目录结构

```
SFML-Arcade/
├─ CMakeLists.txt         顶层：C++20、find_package(SFML)、add_subdirectory 三个游戏
├─ CMakePresets.json      Ninja + vcpkg 本地安装树，debug/release
├─ scripts/build.bat      载入 MSVC 环境后配置+编译
├─ .vscode/               tasks.json / launch.json
├─ Snake/                 贪吃蛇
├─ ZombieShooter/         僵尸射击
└─ Han/                   《悬泉渡》叙事原型 + 叙事引擎
```

## 许可

[MIT](LICENSE)