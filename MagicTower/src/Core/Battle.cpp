#include "Battle.hpp"

#include <algorithm>

namespace mt {
namespace {

// 一次攻击的实际伤害；不死怪让勇士的伤害减半（最少 1，破防了就不该是 0）。
int heroHit(int atk, const MonsterDef& monster)
{
    int dealt = atk - monster.def;
    if (dealt <= 0)
        return 0;
    if (monster.skills.undead)
        dealt = std::max(1, dealt / 2);
    return dealt;
}

// 怪物回合一回合的实际伤害；魔法攻击无视防御，连击打两下。
int monsterHit(int def, const MonsterDef& monster)
{
    int taken = monster.skills.magicAttack ? monster.atk : monster.atk - def;
    if (taken < 0)
        taken = 0;
    if (monster.skills.doubleAttack)
        taken *= 2;
    return taken;
}

}  // namespace

BattlePreview previewBattle(PlayerStatsView hero, const MonsterDef& monster)
{
    BattlePreview preview;

    const int dealt   = heroHit(hero.atk, monster);
    const int perTurn = monsterHit(hero.def, monster);

    if (dealt <= 0)
    {
        preview.verdict = BattleVerdict::CannotPierce;
        preview.rounds  = 0;
        preview.loss    = 0;
        return preview;
    }

    // 吸血把"净伤害"削掉：每回合回 drain 点，等于勇士每回合只推进 dealt - drain。
    const int net = dealt - monster.skills.drain;
    if (net <= 0)
    {
        preview.verdict = BattleVerdict::CannotPierce;
        preview.rounds  = 0;
        preview.loss    = 0;
        return preview;
    }

    // Integer ceiling: the hero attacks first, so the monster gets one fewer
    // turn than the hero's attack count.
    preview.rounds = (monster.hp + net - 1) / net;

    // 先攻的怪在开打前先吃一下，等于多一个回合的伤害。
    const int monsterTurns = preview.rounds + (monster.skills.firstStrike ? 1 : 0);
    preview.loss           = monsterTurns * perTurn;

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