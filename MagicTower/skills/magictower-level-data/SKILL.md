---
name: magictower-level-data
description: 50 层魔塔的关卡数据格式与载入方式——11x11 Tile 网格结构、ASCII 地图加图例、怪物/道具/对话 JSON 表、assets 目录约定、以及 LevelLoader 的职责边界。当需要新增或修改关卡、设计地图字符、编辑怪物数值表、写载入器/解析器时使用。
---

# 关卡数据

## 一格的模型

```cpp
struct Tile {
    Terrain  terrain;   // Floor / Wall / Door(Yellow|Blue|Red) / StairsUp / StairsDown / Portal / FakeWall
    EntityId entity;    // 指向实体表，0 表示空
};
```

**地形与实体分两轴**，因为它们要能叠放：门后站怪、楼梯旁放钥匙、暗墙上贴机关。一个 11×11 关卡 = `Tile[11][11]` + 实体表 `{id → {kind, 参数}}`。

地图尺寸**固定 11×11**（已定），大厅类观感靠留白和暗墙实现，不引入第二种尺寸——那会连带窗口布局、存档坐标、平衡工具全部要分支。

## 地图源文件：ASCII + 图例

50 层手写 JSON 坐标数组不可维护：改一个墙要数下标。用 ASCII 图，一个字符一格：

```
###########
#@..M..K..#
#.###.###.#
#..S...D..#
#####.#####
```

基础字符集（已实现，见 `Core/LevelLoader.cpp`）：

| 字符 | 含义 |
| --- | --- |
| `#` | 墙 |
| `.` | 空地 |
| `@` | 勇士出生点（每层恰好一个） |
| `S` / `D` | 上楼梯 / 下楼梯 |
| `Y` / `B` / `R` | 黄 / 蓝 / 红门 |
| 其他任意单字符 | 实体占位，必须在 `@legend` 里定义 |

`@legend` 的每一行是 `<单字符> = <kind> <id>`，`kind` 取 `monster` / `item` / `npc`，`id` 必须在对应的 JSON 表里存在：

```
@floor 1
@legend
1 = monster slime
2 = item key_yellow
###########
#..1......#
（共 11 行地图）
```

解析器按"最后 11 个非空行是地图，之前全是头部"来切分，所以文件里不要留空行尾随地图。

## 属性放在全局表，不在关卡里

关卡只写"种类 id"，属性从全局 JSON 查：

```
MagicTower/assets/
  levels/01.txt ... 50.txt      # 地图 + 本层图例
  data/monsters.json            # 怪物属性与技能
  data/items.json               # 道具效果
  data/dialogs.json             # NPC 对话
  data/npcs.json                # NPC 站位与对话引用
  tiles/                        # 32x32 图集（见 magictower-view）
  fonts/, audio/
```

理由：调平衡只改 `monsters.json` 一处，50 张地图不动。这也是 balancecheck 能全量重算的前提。

## 载入器职责边界

`LevelLoader` 只做三件事：读文件 → 校验 → 产出 `Level`。它**不**做任何游戏规则判断，也不碰渲染。

必须校验的项（失败要报"哪一层哪个字符"，不要静默跳过）：

- 11 行 × 11 列，行长度一致。
- 恰好一个 `@`。
- 图例覆盖地图里出现的所有占位字符。
- 占位字符引用的种类 id 在 `monsters.json` / `items.json` 里存在。
- `@floor` 必须是正整数。

已实现状态：以上全部生效，错误信息带文件名与行列号（测试 `loader: unknown glyph rejected` 覆盖）。

## 数据文件约定

- 全部 UTF-8 无 BOM（MSVC 下靠 `/utf-8` 兜住源码里的中文字面量）。
- JSON 用仓库已有的 `nlohmann-json`，不要引入第二个解析库。
- 数字字段用整型，不用浮点——避免 `dealt` 出现 0.9999 这类边界。
- 每张表带 `"version": 1`，和存档的版本号各自独立。

## 验收

- 任取一层 `.txt`，肉眼能看出走廊、房间、门口摆位。
- 改一个怪物数值只动 `monsters.json`，重新运行即生效。
- 故意写错一行字符（比如 10 列），载入器报出层号与行号，程序不崩。