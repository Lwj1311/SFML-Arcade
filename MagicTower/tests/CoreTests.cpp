#include "Core/Battle.hpp"
#include "Core/Content.hpp"
#include "Core/GameState.hpp"
#include "Core/LevelLoader.hpp"
#include "Core/SaveGame.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace {

int g_failures = 0;

void check(bool condition, const std::string& name)
{
    if (condition)
    {
        std::cout << "ok   " << name << '\n';
    }
    else
    {
        std::cerr << "FAIL " << name << '\n';
        ++g_failures;
    }
}

const std::filesystem::path kAssets{MAGICTOWER_ASSETS_DIR};

mt::MonsterDef makeMonster(int hp, int atk, int def)
{
    mt::MonsterDef monster;
    monster.id   = "test";
    monster.name = "test";
    monster.hp   = hp;
    monster.atk  = atk;
    monster.def  = def;
    monster.gold = 0;
    return monster;
}

void testBattle()
{
    const mt::PlayerStatsView hero{1000, 10, 10};

    // dealt 8, taken -2 -> 7 rounds, no damage.
    const auto slime = mt::previewBattle(hero, makeMonster(50, 8, 2));
    check(slime.verdict == mt::BattleVerdict::Win, "battle: slime is winnable");
    check(slime.rounds == 7, "battle: ceiling rounds (50 / 8 -> 7)");
    check(slime.loss == 0, "battle: no loss when taken <= 0");

    // dealt 4, taken 12 -> 38 rounds -> 456 HP.
    const auto skeleton = mt::previewBattle(hero, makeMonster(150, 22, 6));
    check(skeleton.rounds == 38, "battle: skeleton rounds");
    check(skeleton.loss == 456, "battle: skeleton loss");

    // dealt 2, taken 16 -> 100 rounds -> 1600 HP, fatal.
    const auto zombie = mt::previewBattle(hero, makeMonster(200, 26, 8));
    check(zombie.verdict == mt::BattleVerdict::WouldDie, "battle: zombie is refused");

    // atk 10 vs def 12 -> cannot pierce.
    const auto guard = mt::previewBattle(hero, makeMonster(300, 35, 12));
    check(guard.verdict == mt::BattleVerdict::CannotPierce, "battle: guard cannot be pierced");

    mt::PlayerStatsView stats = hero;
    check(!mt::resolveBattle(stats, makeMonster(300, 35, 12)), "battle: resolve refuses guard");
    check(stats.hp == 1000, "battle: refused fight leaves HP untouched");
}

void testMonsterSkills()
{
    const mt::PlayerStatsView hero{1000, 10, 10};

    // 先攻：10 回合的仗，怪物多打一下 -> 11 * 10。
    mt::MonsterDef firstStrike = makeMonster(100, 20, 0);
    firstStrike.skills.firstStrike = true;
    const auto ambush = mt::previewBattle(hero, firstStrike);
    check(ambush.rounds == 10, "skill: firstStrike keeps rounds");
    check(ambush.loss == 110, "skill: firstStrike adds one monster turn");

    // 连击：每回合伤害翻倍。
    mt::MonsterDef doubleAttack = makeMonster(100, 20, 0);
    doubleAttack.skills.doubleAttack = true;
    check(mt::previewBattle(hero, doubleAttack).loss == 200, "skill: doubleAttack doubles the loss");

    // 魔法攻击：def 2 也照 20 打，无视勇士防御。
    mt::MonsterDef magic = makeMonster(100, 20, 2);
    magic.skills.magicAttack = true;
    const auto magicPreview = mt::previewBattle(hero, magic);
    check(magicPreview.rounds == 13, "skill: magicAttack keeps rounds");
    check(magicPreview.loss == 260, "skill: magicAttack ignores hero def");

    // 不死：伤害减半 -> 10 变 5 -> 20 回合。
    mt::MonsterDef undead = makeMonster(100, 5, 0);
    undead.skills.undead = true;
    check(mt::previewBattle(hero, undead).rounds == 20, "skill: undead halves hero damage");

    // 吸血：净伤害 10 - 8 = 2 -> 50 回合。
    mt::MonsterDef drainer = makeMonster(100, 0, 0);
    drainer.skills.drain = 8;
    check(mt::previewBattle(hero, drainer).rounds == 50, "skill: drain cuts net damage");

    // 吸血量追平伤害：等于打不动。
    mt::MonsterDef vampire = makeMonster(100, 0, 0);
    vampire.skills.drain = 10;
    check(mt::previewBattle(hero, vampire).verdict == mt::BattleVerdict::CannotPierce,
          "skill: drain >= damage counts as cannot pierce");
}

void testContentAndLoader()
{
    mt::Content content;
    std::string error;
    check(mt::Content::load(kAssets / "data", content, error), "content: json loads (" + error + ")");
    check(content.monster("slime") != nullptr, "content: slime exists");
    check(content.item("key_yellow") != nullptr, "content: key_yellow exists");

    mt::Level     level;
    mt::LevelInfo info;
    check(mt::loadLevel(kAssets / "levels" / "01.txt", content, level, info, error),
          "loader: 01.txt parses (" + error + ")");
    check(info.floor == 1, "loader: @floor honoured");
    check(level.spawn() == mt::Vec2i{5, 9}, "loader: spawn glyph located");
    check(level.entityCount() == 3, "loader: three entities from the legend");
    check(level.tileAt({9, 8}).terrain == mt::Terrain::DoorYellow, "loader: yellow door");
    check(level.tileAt({9, 7}).terrain == mt::Terrain::StairsDown, "loader: down stairs");

    // A glyph with no legend entry must be rejected, not silently skipped.
    const auto badPath = std::filesystem::temp_directory_path() / "mt_bad_level.txt";
    {
        std::ofstream out(badPath, std::ios::binary);
        out << "@floor 1\n";
        for (int y = 0; y < mt::kGridHeight; ++y)
            out << (y == 0 ? "###########" : (y == 1 ? "#@..x.....#" : "#.........#")) << '\n';
    }
    mt::Level     badLevel;
    mt::LevelInfo badInfo;
    error.clear();
    check(!mt::loadLevel(badPath, content, badLevel, badInfo, error), "loader: unknown glyph rejected");
    check(!error.empty(), "loader: error message present");
}

void testGameState()
{
    mt::GameState state;
    std::string   error;
    check(state.init(kAssets, error), "state: init (" + error + ")");
    check(state.floor() == 1, "state: starts on floor 1");
    check(state.player().position == mt::Vec2i{5, 9}, "state: spawn at (5, 9)");

    // Pick up the yellow key at (1, 9): LLLL from the spawn.
    const int keysBefore = state.player().keys.yellow;
    for (int i = 0; i < 4; ++i)
        state.move({-1, 0});
    check(state.player().position == mt::Vec2i{1, 9}, "state: walked to the key");
    check(state.player().keys.yellow == keysBefore + 1, "state: key picked up");
    check(state.level().entityAt({1, 9}) == nullptr, "state: key removed from the map");

    // Fight the slime at (3, 1): free win, HP untouched.
    const int hpBefore = state.player().hp;
    state.player().position = {3, 2};
    const auto report = state.move({0, -1});
    check(report.moved, "state: slime defeated and passed");
    check(state.player().hp == hpBefore, "state: slime costs no HP");
    check(state.player().gold == 5, "state: slime gold credited");

    // Walking into a wall changes nothing.
    const mt::Vec2i before = state.player().position;
    state.move({0, -1});
    check(state.player().position == before, "state: wall blocks movement");
}

void testDoorAndStairs()
{
    mt::GameState state;
    std::string   error;
    check(state.init(kAssets, error), "stairs: init");

    // (9, 9) -> door at (9, 8) -> stairs at (9, 7).
    for (int i = 0; i < 4; ++i)
        state.move({1, 0});
    check(state.player().position == mt::Vec2i{9, 9}, "stairs: walked to the door column");

    state.player().keys.yellow = 0;
    const auto blocked = state.move({0, -1});
    check(!blocked.moved, "stairs: door refuses without a key");
    check(state.level().tileAt({9, 8}).terrain == mt::Terrain::DoorYellow, "stairs: door still closed");

    state.player().keys.yellow = 1;
    state.move({0, -1});
    check(state.level().tileAt({9, 8}).terrain == mt::Terrain::Floor, "stairs: door opened");
    check(state.player().keys.yellow == 0, "stairs: key consumed");

    state.move({0, -1});  // step onto the former door tile
    const auto down = state.move({0, -1});
    check(down.floorChanged, "stairs: descended");
    check(state.floor() == 2, "stairs: now on floor 2");
    check(state.player().position == mt::Vec2i{5, 9}, "stairs: placed on floor 2 spawn");
}

void testUnbeatableMonster()
{
    mt::GameState state;
    std::string   error;
    check(state.init(kAssets, error), "guard: init");
    check(state.loadFloor(3, error), "guard: floor 3 loads");

    // The guard sits at (8, 3); approach it from (7, 3).
    state.player().position = {7, 3};
    const auto report = state.move({1, 0});
    check(!report.moved, "guard: movement refused");
    check(report.message.find("无法破防") != std::string::npos, "guard: message explains why");
    check(state.level().entityAt({8, 3}) != nullptr, "guard: monster stays on the map");
    check(state.player().hp == 1000, "guard: no HP lost for a refused fight");
}

void testSaveRoundTrip()
{
    mt::GameState state;
    std::string   error;
    check(state.init(kAssets, error), "save: init");

    // 走到 (1, 9) 捡黄钥匙，再往上一层，制造 "有 consumed + 不在出生点" 的存档。
    for (int i = 0; i < 4; ++i)
        state.move({-1, 0});
    check(state.player().position == mt::Vec2i{1, 9}, "save: walked to the key");

    const std::filesystem::path savePath =
        std::filesystem::temp_directory_path() / "magictower-test-save.json";
    std::error_code code;
    std::filesystem::remove(savePath, code);

    check(mt::saveGame(state, savePath, error), "save: write succeeds (" + error + ")");
    check(mt::saveFileExists(savePath), "save: file exists");

    mt::GameState reloaded;
    check(reloaded.init(kAssets, error), "save: reload init");
    check(mt::loadGame(reloaded, savePath, error), "save: read succeeds (" + error + ")");

    check(reloaded.floor() == state.floor(), "save: floor restored");
    check(reloaded.player().position == state.player().position, "save: position restored");
    check(reloaded.player().hp == state.player().hp, "save: hp restored");
    check(reloaded.player().keys.yellow == state.player().keys.yellow, "save: keys restored");
    check(reloaded.consumedCount() == state.consumedCount(), "save: consumed count restored");
    check(reloaded.level().entityAt({1, 9}) == nullptr, "save: consumed item stays gone");

    // 版本不匹配必须明确报错，不能静默加载成初始状态。
    const std::filesystem::path badVersion = savePath.parent_path() / "magictower-test-save-v9.json";
    {
        std::ofstream stream(badVersion, std::ios::binary | std::ios::trunc);
        stream << R"({"version": 9, "player": {}, "position": {}})";
    }
    mt::GameState other;
    check(other.init(kAssets, error), "save: bad-version init");
    std::string versionError;
    check(!mt::loadGame(other, badVersion, versionError), "save: version mismatch rejected");
    check(!versionError.empty(), "save: version error message present");

    // 损坏 JSON 同样只报错，不崩。
    const std::filesystem::path broken = savePath.parent_path() / "magictower-test-save-broken.json";
    {
        std::ofstream stream(broken, std::ios::binary | std::ios::trunc);
        stream << "{ not json";
    }
    std::string brokenError;
    check(!mt::loadGame(other, broken, brokenError), "save: broken json rejected");

    // 位置失效（改关卡后旧坐标是墙）要回落到出生点而不是崩。
    mt::GameState drifted;
    check(drifted.init(kAssets, error), "save: drift init");
    mt::Snapshot snapshot = drifted.snapshot();
    snapshot.player.position = {0, 0};  // 外墙
    check(drifted.restore(snapshot, error), "save: restore tolerates a bad position");
    check(drifted.player().position == drifted.level().spawn(), "save: bad position falls back to spawn");
    check(!drifted.message().empty(), "save: fallback is reported to the player");

    std::filesystem::remove(savePath, code);
    std::filesystem::remove(badVersion, code);
    std::filesystem::remove(broken, code);
}

}  // namespace

int main()
{
    testBattle();
    testMonsterSkills();
    testContentAndLoader();
    testGameState();
    testDoorAndStairs();
    testUnbeatableMonster();
    testSaveRoundTrip();

    if (g_failures == 0)
    {
        std::cout << "\nAll Core checks passed\n";
        return 0;
    }

    std::cerr << "\n" << g_failures << " check(s) failed\n";
    return 1;
}