#pragma once

#include "Battle.hpp"
#include "Content.hpp"
#include "Types.hpp"

namespace mt {

// The hero. Movement itself is driven by GameState (it owns the level and the
// interaction dispatch); Player only carries state and applies gains.
struct Player
{
    int  hp{1000};
    int  atk{10};
    int  def{10};
    int  gold{0};
    Keys keys{};

    Vec2i position{};

    [[nodiscard]] PlayerStatsView stats() const { return {hp, atk, def}; }
    void                        applyStats(const PlayerStatsView& stats) { hp = stats.hp; atk = stats.atk; def = stats.def; }

    // Consumables, gems and equipment all share this path: classic Magic Tower
    // applies effects immediately on pickup, with no inventory screen.
    void applyItem(const ItemDef& item);

    [[nodiscard]] bool isAlive() const { return hp > 0; }
};

}  // namespace mt