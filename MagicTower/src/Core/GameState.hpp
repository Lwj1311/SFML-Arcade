#pragma once

#include "Battle.hpp"
#include "Content.hpp"
#include "Level.hpp"
#include "Player.hpp"
#include "Types.hpp"

#include <filesystem>
#include <string>
#include <utility>
#include <vector>

namespace mt {

struct MoveReport
{
    bool        moved{false};       // the hero actually entered the target tile
    bool        floorChanged{false};
    bool        turnConsumed{false};  // opening a door also costs a turn
    std::string message;            // short line for the HUD
};

// 存档要的全部内容：属性、位置、已消费集合。地图不进来，读档时重建。
struct Snapshot
{
    int                                        floor{1};
    Player                                     player{};
    std::vector<std::pair<int, std::uint32_t>> consumed;
};

// Owns the current floor, the hero and the "already consumed" bookkeeping.
// Every rule decision lives here or in Battle; the View never decides anything.
class GameState
{
public:
    bool init(const std::filesystem::path& assetsDirectory, std::string& error);

    bool loadFloor(int floor, std::string& error);

    // One keypress. Doors, items, monsters and stairs are all resolved here.
    MoveReport move(Vec2i delta);

    void resetToSpawn();

    [[nodiscard]] Snapshot snapshot() const;

    // 重建一个存档：先按 (floor, id) 剔除实体，再恢复属性，
    // 最后校验位置——关卡改过之后旧坐标可能站不住，站不住就回出生点。
    bool restore(const Snapshot& snapshot, std::string& error);

    [[nodiscard]] const Player&  player() const { return player_; }
    [[nodiscard]] Player&        player() { return player_; }
    [[nodiscard]] const Level&   level() const { return level_; }
    [[nodiscard]] const Content& content() const { return content_; }
    [[nodiscard]] int            floor() const { return floor_; }
    [[nodiscard]] const std::string& message() const { return message_; }
    [[nodiscard]] std::size_t    consumedCount() const { return consumed_.size(); }

private:
    [[nodiscard]] std::filesystem::path levelPath(int floor) const;
    MoveReport                          moveImpl(Vec2i delta);
    void                                markConsumed(std::uint32_t entityId);
    void                                applyConsumed();

    Content                    content_;
    std::filesystem::path      levelsDirectory_;
    Level                      level_;
    Player                     player_;
    int                        floor_{1};
    std::string                message_;
    // (floor, entity id) pairs: consumed items and defeated monsters stay gone
    // when the player walks back down (see magictower-save).
    std::vector<std::pair<int, std::uint32_t>> consumed_;
};

}  // namespace mt