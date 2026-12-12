#pragma once

#include "Content.hpp"
#include "Types.hpp"

namespace mt {

enum class BattleVerdict
{
    Win,           // the hero can take this fight
    CannotPierce,  // dealt <= 0, no damage at all
    WouldDie,      // the hero would not survive
};

struct BattlePreview
{
    BattleVerdict verdict{BattleVerdict::Win};
    int           rounds{0};
    int           loss{0};  // HP the hero would lose
};

struct PlayerStatsView
{
    int hp{};
    int atk{};
    int def{};
};

// Deterministic, no randomness: the classic game shows the projected loss
// before the player commits (see magictower-rules).
[[nodiscard]] BattlePreview previewBattle(PlayerStatsView hero, const MonsterDef& monster);

// Applies the fight. Returns false (and leaves HP untouched) when the preview
// said No. A dead hero is possible here, so callers must check hp afterwards.
bool resolveBattle(PlayerStatsView& hero, const MonsterDef& monster);

}  // namespace mt