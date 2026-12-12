#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

namespace mt {

class GameState;

// 存档只保存"已经消费掉的 (层, 实体 id)"，不保存地图本身：
// 读档时先按当前关卡数据重建地图，再按集合剔除。这样改关卡不会让旧档失效
// （详见 skills/magictower-save）。
struct SaveData
{
    static constexpr int kVersion = 1;

    int  version{kVersion};
    int  floor{1};
    int  x{0};
    int  y{0};
    int  hp{1000};
    int  atk{10};
    int  def{10};
    int  gold{0};
    int  keyYellow{1};
    int  keyBlue{1};
    int  keyRed{1};
    std::vector<std::pair<int, std::uint32_t>> consumed;
};

// 先写 .tmp 再替换，避免中途崩溃留下半截 JSON。
// 目录不存在时自动创建；写失败返回 false 并填 error。
bool saveGame(const GameState& state, const std::filesystem::path& path, std::string& error);

// 版本不支持、JSON 损坏、关卡缺失都会失败并填 error，绝不返回一个半初始化的状态。
bool loadGame(GameState& state, const std::filesystem::path& path, std::string& error);

bool saveFileExists(const std::filesystem::path& path);

}  // namespace mt