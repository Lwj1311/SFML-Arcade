---
name: magictower-architecture
description: 50 层魔塔的代码架构与工程接入——Core/View/Audio 分层、单向依赖、各文件职责、CMake 与仓库约定（SFML 3.1.0 + vcpkg 经典安装树）、主循环写法、以及 M0–M3 里程碑与每阶段验收标准。当需要新建源文件、决定某段逻辑放哪一层、修改 CMakeLists、接入根构建、或判断当前阶段是否达标时使用。
---

# 架构与工程接入

## 分层与依赖方向

```
main.cpp  →  View/  →  Core/
                ↘  Audio/
```

**严格单向**：`Core` 不 include 任何 `SFML/` 头文件。这不是洁癖——它让 50 层关卡可以在命令行里被模拟和测试，是项目能否做完的技术前提。任何"这一步允不允许"的判断在 `Core` 里出结果，`View` 只负责画出来。

| 层 | 文件 | 职责 |
| --- | --- | --- |
| `main.cpp` | 唯一接触 `sf::RenderWindow` 的地方 | 建窗口、主循环、把按键翻译成 `Command` |
| `Core/Types.hpp` | 基础类型 | `Vec2i`、`Terrain`、`EntityKind`、`Entity`、`Keys` |
| `Core/Level` | 网格与实体表 | 越界检查、`tileAt()`、实体表与按 id 移除 |
| `Core/LevelLoader` | 见 magictower-level-data | ASCII + 图例 → `Level` |
| `Core/Content` | JSON 全局表 | `monsters.json` / `items.json`，按 id 查询 |
| `Core/Player` | 属性、库存 | `applyItem()` 单一路径 |
| `Core/Battle` | 纯函数 | `previewBattle()` / `resolveBattle()` |
| `Core/GameState` | 当前层、玩家、已消费集合 | `move()` 六分派、楼层切换 |
| `Core/SaveGame` | 见 magictower-save | 序列化 |
| `View/TileRenderer` | 网格绘制 | 只读 `Level` |
| `View/HudRenderer` | 状态栏 | 只读 `Player` |
| `View/SpriteAtlas` | 图集切分与缓存 | 32×32 单元 |
| `View/FloatText` | 飘字 | 伤害、拾取提示 |
| `Audio/SoundBank` | 音效 | 照抄 `Snake` 的写法 |

## 主循环

回合制**不需要固定步长**，按键事件驱动即可；渲染限 60 FPS 防空转。

SFML 3 的坑（照此写，别按 2.x 教程）：

- 事件是 `std::optional<sf::Event>`，`while (auto e = window.pollEvent())`。
- 按键要 `e->getIf<sf::Event::KeyPressed>()`，`sf::Event::KeyPressed` 不再是枚举值。
- 走 `setFrameLimit(60)`，不要 `sleep`。

一次按键 = 一次完整回合：读键 → `Core` 结算 → 更新 `GameState` → 重绘。不要引入"动画进行中屏蔽输入"的中间态，除非真的做逐回合战斗动画。

## CMake 接入（照 `Snake/` 抄）

1. `MagicTower/CMakeLists.txt`：`add_executable(MagicTower ...)`，链接 `SFML::Graphics SFML::Audio`。
2. MSVC 三个选项不可漏：`/W4 /permissive- /utf-8`（`/utf-8` 少了中文全乱）。
3. `POST_BUILD` 复制 `assets/` 到 `$<TARGET_FILE_DIR:MagicTower>/assets`。
4. 根 `CMakeLists.txt` 末尾加 `add_subdirectory(MagicTower)`。
5. `Core` 的单元测试用 `add_test` 挂到已有 `enable_testing()` 上，**不链接 Graphics**；balancecheck 同理，只链 `Core`。
6. 构建：`cmake --preset debug` → `cmake --build --preset debug --target MagicTower`。

本仓库用 vcpkg **经典安装树**（不是 manifest 模式），`CMakePresets.json` 里的路径按本机硬编码；不要自作主张改成 `vcpkg.json` 清单模式，那会改变整个仓库的构建方式。

## 里程碑与验收

### M0 骨架

窗口、11×11 空网格、勇士方块、方向键移动、墙碰撞、CMake 接入与资源复制。

**验收**：`cmake --build --preset debug --target MagicTower` 出窗口；勇士在边界内走动，撞墙不动。

### M1 核心闭环

ASCII 载入、实体表、六分派、战斗预估与结算、钥匙与门、上下楼、HUD。

**验收**：手工 3–5 层，能从 1 层走到 5 层，属性数值正确变化；无法破防的怪确实拦在门外。M1 结束**同时**把 balancecheck 搭起来（见 magictower-balance）。

### M2 完整内容

50 层、怪物表含技能、道具全表、NPC 与商店、特殊道具。

**验收**：1 层通到 50 层触发结局；中途存读档一次，状态一致。

### M3 打磨

图集替换、飘字与闪白、音效、菜单（新游戏/继续/退出）、调试快捷键（跳层、加钱、无敌）。

**验收**：无程序生成色块残留；全流程无异常；跨两次启动可续档。

## 常见越界（要主动拦住）

- 在 `View` 里写"血不够就不让走"——判断必须回 `Core`。
- 在 `Core` 里 `#include <SFML/Graphics.hpp>` 图省事。
- 把窗口尺寸、tile 像素写进 `Core` 常量。
- 为一个 NPC 或一只怪写单独的子类。

## 当前状态

**M1 核心闭环已完成**（2026-12-12），**M2 进行中**：

- `MagicTowerCore`：`Level` / `LevelLoader` / `Content` / `Player` / `Battle` / `GameState` / `SaveGame`，零 SFML 依赖。
- `MagicTower`：`main.cpp` 事件驱动（含存档键位）+ `View/TileRenderer`（含实体色块）+ `View/HudRenderer`（含消息行）。
- 内容：`assets/levels/01..15.txt` 十五层、`assets/data/monsters.json`（17 种怪，含五个技能位）、`items.json`（9 种道具）。
- 存档：`saves/magictower-save.json`（exe 旁），启动自动读、换层自动存、F5/F9 手动存读，`--fresh` 跳过读档。
- 测试：`magictower_core_tests`，73 项断言，覆盖战斗三态、五个怪物技能、载入器报错、拾取、开门、下楼、无法破防、存档往返与三类坏档。
- 工具：`magictower_balancecheck`（只链 Core），01–15 层跑通，秒级出曲线。
- `ctest --test-dir build/debug -R magictower` 通过。

开发期开关（`main.cpp`）：`--dump`（地形/实体转储）、`--headless --walk LRUD`（纯逻辑跑位）、`--screenshot <path>`（离屏 PNG）、`--frames N`（冒烟）。

注意：只要创建渲染上下文（窗口或离屏渲染），进程的 stdio 句柄就会丢，输出只剩 `--dump` 与纯 `--headless` 可用。

M2 待做：16–50 层地图、NPC 与商店、特殊道具、图集替换。