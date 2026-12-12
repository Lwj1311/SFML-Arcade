#include "Battle.hpp"

namespace mt {

BattlePreview previewBattle(PlayerStatsView hero, const MonsterDef& monster)
{
    BattlePreview preview;

    const int dealt = hero.atk - monster.def;
    const int taken = monster.atk - hero.def;

    if (dealt <= 0)
    {
        preview.verdict = BattleVerdict::CannotPierce;
        preview.rounds  = 0;
        preview.loss    = 0;
        return preview;
    }

    // Integer ceiling: the hero attacks first, so the monster gets one fewer
    // turn than the hero's attack count.
    preview.rounds = (monster.hp + dealt - 1) / dealt;
    preview.loss   = taken > 0 ? preview.rounds * taken : 0;

    preview.verdict =
        hero.hp - preview.loss > 0 ? BattleVerdict::Win : BattleVerdict::WouldDie;
    return preview;
}

bool resolveBattle(PlayerStatsView& hero, const MonsterDef& monster)
{
    const BattlePreview preview = previewBattle(hero, monster);
    if (preview.verdict != BattleVerdict::Win)
        return false;

    hero.hp -= preview.loss;
    return true;
}

}  // namespace mt