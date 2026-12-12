# SFML Arcade

四个用 SFML 3.1.0 写的独立小游戏，放在同一个仓库里，共用一套 CMake 预设、构建脚本和调试配置。每个游戏编译成自己的可执行文件，源码互不依赖。

| 目录 | 目标 | 说明 |
| --- | --- | --- |
| `Snake/` | `NeonSnake` | 霓虹风格贪吃蛇 |
| `ZombieShooter/` | `ZombieShooter` | 俯视角僵尸射击（WIN32 子系统，无控制台） |
| `Han/` | `han_client` | 《悬泉渡》——汉代边塞题材的叙事原型，带独立的叙事引擎和 53 项单元测试 |
| `MagicTower/` | `MagicTower` | 50 层魔塔复刻（Core 不依赖 SFML，当前 M2：15 层内容、怪物技能、存档） |

四道程序共用同一套 SFML 目标与构建配置，但各自持有 `src/` 和资源目录，互不干扰。

## 学习声明

本仓库是**个人学习与技术记录**性质的代码集合，用途是练习 C++20 与 SFML 3.1 的工程组织、渲染循环、状态管理、CMake/vcpkg 构建流程等，不是可发布的产品，也不以任何形式盈利或对外分发可运行版本。

需要特别说明的几点：

- 各游戏的**玩法设计**（贪吃蛇、俯视角射击、魔塔 50 层的数值与关卡结构等）属于对既有经典作品的致敬与复刻练习，相关玩法与设定的权利归各自原作者所有。
- 仓库中的美术、音频等素材（含 `MagicTower/assets/` 下的像素图块）来自互联网公开资源，**版权归原作者所有**，此处仅作学习调试之用，不构成任何授权。若权利人认为使用不当，请通过 issue 或邮件告知，我会立即移除相关文件。
- 因此本仓库**不应被视为素材的可复用来源**：如需在你自己项目中使用这些图片，请自行确认授权或改用 CC0 / CC-BY 资源。
- 代码部分（即我自己编写的 `src/`、`CMakeLists.txt`、脚本等）以 MIT 许可发布，见下方「许可」一节。

## 环境要求

- Windows x64，Visual Studio 2022（MSVC v143 工具集）
- CMake 3.21+
- Ninja
- vcpkg，非清单模式，且已在本机安装 SFML 3.1.0（外加 `nlohmann-json`，供 `Han` 使用）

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
build/debug/MagicTower/MagicTower.exe
```

`MagicTower` 带几个开发期开关，便于无窗口验证：

```powershell
build\debug\MagicTower\MagicTower.exe --dump                  # 以 #/. 转储地形
build\debug\MagicTower\MagicTower.exe --headless --walk LRUD  # 纯逻辑跑位并打印落点
build\debug\MagicTower\MagicTower.exe --screenshot shot.png    # 离屏渲染一张 PNG
build\debug\MagicTower\MagicTower.exe --frames 3               # 渲染 3 帧后退出
build\debug\MagicTower\MagicTower.exe --fresh                  # 忽略已有存档，从第 1 层开始
```

`MagicTower` 会把手动/自动存档写在可执行文件旁边的 `saves/magictower-save.json`：启动时若存在就接着玩，换层自动存，`F5` 手动存、`F9` 读档、`Esc` 退出时再存一次。存档只记录属性、坐标和"已消费的 (层, 实体 id)"，不存地图，所以改关卡不会让旧档失效。

注意：一旦创建了渲染上下文（窗口或离屏渲染），SFML 会让进程丢掉 stdio 句柄，所以只有 `--headless`（不带 `--screenshot`）和 `--dump` 能打印信息，其余靠退出码和产物判断。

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

`Han` 的叙事引擎有独立测试目标，`MagicTower` 的 Core 层同样有：

```powershell
build\debug\Han\han_narrative_tests.exe
build\debug\MagicTower\magictower_core_tests.exe
# 或
ctest --test-dir build/debug --output-on-failure
```

`MagicTower` 另有一个不依赖窗口的平衡检查工具，会按"贪婪推进"自动走楼并报告第一处卡关：

```powershell
build\debug\MagicTower\magictower_balancecheck.exe              # 退出码 1 表示卡住
build\debug\MagicTower\magictower_balancecheck.exe <assets 目录> # 用另一套资源试调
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
├─ Han/                   《悬泉渡》叙事原型 + 叙事引擎
└─ MagicTower/            50 层魔塔（Core 无 SFML 依赖，skills/ 下是实现规范）
```

## 许可

[MIT](LICENSE)