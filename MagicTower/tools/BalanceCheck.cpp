// ---------------------------------------------------------------------------
// magictower_balancecheck -- headless progression simulator.
//
// Walks the tower with a greedy policy: take every reachable item, fight the
// cheapest winnable monster, open doors when keys allow, then descend. It is
// deliberately not a search: it answers "is there an obvious blocker", which is
// what level tuning needs. See magictower-balance.
// ---------------------------------------------------------------------------

#include "Core/Battle.hpp"
#include "Core/Content.hpp"
#include "Core/GameState.hpp"
#include "Core/Level.hpp"

#include <array>
#include <deque>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

namespace {

using namespace mt;

constexpr std::size_t kCells = static_cast<std::size_t>(kGridWidth * kGridHeight);

std::size_t indexOf(Vec2i position)
{
    return static_cast<std::size_t>(position.y * kGridWidth + position.x);
}

Vec2i positionOf(std::size_t index)
{
    return {static_cast<int>(index % kGridWidth), static_cast<int>(index / kGridWidth)};
}

bool standable(const Level& level, Vec2i position, bool allowStairs = false)
{
    if (!level.inBounds(position) || !level.isWalkable(position))
        return false;
    if (!allowStairs)
    {
        // 楼梯本身可走，但一旦踩上去就会换层。搜索时默认把它当墙，
        // 否则去捡道具的最短路径可能顺手穿过楼梯，把两层混在一次模拟里。
        const Terrain terrain = level.tileAt(position).terrain;
        if (terrain == Terrain::StairsDown || terrain == Terrain::StairsUp)
            return false;
    }
    const Entity* entity = level.entityAt(position);
    return !(entity != nullptr && entity->kind == EntityKind::Monster);
}

struct Bfs
{
    std::array<bool, kCells>   reached{};
    std::array<Vec2i, kCells>  parent{};
    std::array<bool, kCells>   hasParent{};
};

Bfs explore(const Level& level, Vec2i start, bool allowStairs = false)
{
    Bfs bfs;
    if (!standable(level, start))
        return bfs;

    std::deque<Vec2i> queue;
    bfs.reached[indexOf(start)] = true;
    queue.push_back(start);

    constexpr Vec2i kSteps[] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    while (!queue.empty())
    {
        const Vec2i current = queue.front();
        queue.pop_front();
        for (const Vec2i step : kSteps)
        {
            const Vec2i next{current.x + step.x, current.y + step.y};
            if (!standable(level, next, allowStairs))
                continue;
            const std::size_t index = indexOf(next);
            if (bfs.reached[index])
                continue;
            bfs.reached[index]  = true;
            bfs.parent[index]   = current;
            bfs.hasParent[index] = true;
            queue.push_back(next);
        }
    }
    return bfs;
}

// Rebuilds the path start -> target and replays it through GameState, so items
// collected on the way behave exactly like they do in the real game.
bool walkTo(GameState& state, const Bfs& bfs, Vec2i target)
{
    if (!bfs.reached[indexOf(target)])
        return false;

    std::vector<Vec2i> path;
    for (Vec2i cursor = target;; cursor = bfs.parent[indexOf(cursor)])
    {
        path.push_back(cursor);
        if (!bfs.hasParent[indexOf(cursor)])
            break;
    }

    for (auto it = path.rbegin() + 1; it != path.rend(); ++it)
    {
        const Vec2i previous = *(it - 1);
        const Vec2i delta{it->x - previous.x, it->y - previous.y};
        const MoveReport report = state.move(delta);
        if (report.floorChanged)
            return true;
        if (!report.moved)
            return false;
    }
    return true;
}

struct Candidate
{
    Vec2i position{};
    Vec2i from{};
    int   loss{0};
    int   gold{0};
};

// floor 单独传入：模拟结束后 state.floor() 可能已经变成下一层，直接读会错位。
void reportState(const GameState& state, int floor)
{
    const Player& player = state.player();
    std::cout << "L" << (floor < 10 ? "0" : "") << floor << " hp=" << player.hp
              << " atk=" << player.atk << " def=" << player.def << " gold=" << player.gold
              << " keys=" << player.keys.yellow << "/" << player.keys.blue << "/"
              << player.keys.red;
}

enum class FloorResult
{
    Descended,
    ClearedNoStairs,  // everything reachable is done, and the floor has no down stairs
    Stuck,
};

// Simulates one floor with the greedy policy described at the top of the file.
FloorResult simulateFloor(GameState& state, std::string& stuckReason)
{
    constexpr int kActionLimit = 400;
    for (int action = 0; action < kActionLimit; ++action)
    {
        const Level& level = state.level();
        const Bfs    bfs   = explore(level, state.player().position);

        // 1) Free loot first: any reachable item tile.
        bool moved = false;
        for (std::size_t index = 0; index < kCells && !moved; ++index)
        {
            if (!bfs.reached[index])
                continue;
            const Vec2i   position = positionOf(index);
            const Entity* entity   = level.entityAt(position);
            if (entity == nullptr || entity->kind != EntityKind::Item)
                continue;
            moved = walkTo(state, bfs, position);
        }
        if (moved)
            continue;

        // 2) Fight the cheapest winnable monster on the frontier.
        std::optional<Candidate> best;
        for (std::size_t index = 0; index < kCells; ++index)
        {
            const Vec2i   position = positionOf(index);
            const Entity* entity   = level.entityAt(position);
            if (entity == nullptr || entity->kind != EntityKind::Monster)
                continue;

            constexpr Vec2i kSteps[] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
            for (const Vec2i step : kSteps)
            {
                const Vec2i from{position.x + step.x, position.y + step.y};
                if (!level.inBounds(from) || !bfs.reached[indexOf(from)])
                    continue;

                const MonsterDef* def = state.content().monster(entity->typeId);
                if (def == nullptr)
                    continue;
                const BattlePreview preview = previewBattle(state.player().stats(), *def);
                if (preview.verdict != BattleVerdict::Win)
                    continue;

                if (!best || preview.loss < best->loss ||
                    (preview.loss == best->loss && def->gold > best->gold))
                {
                    best = Candidate{position, from, preview.loss, def->gold};
                }
            }
        }

        if (best)
        {
            if (walkTo(state, bfs, best->from))
            {
                const Vec2i delta{best->position.x - best->from.x,
                                  best->position.y - best->from.y};
                state.move(delta);
                continue;
            }
        }

        // 3) Open a door when a key is available.
        bool opened = false;
        for (std::size_t index = 0; index < kCells && !opened; ++index)
        {
            const Vec2i position = positionOf(index);
            const Tile& tile     = level.tileAt(position);
            int*        key      = nullptr;
            switch (tile.terrain)
            {
                case Terrain::DoorYellow:
                    key = &state.player().keys.yellow;
                    break;
                case Terrain::DoorBlue:
                    key = &state.player().keys.blue;
                    break;
                case Terrain::DoorRed:
                    key = &state.player().keys.red;
                    break;
                default:
                    continue;
            }
            if (*key <= 0)
                continue;

            constexpr Vec2i kSteps[] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
            for (const Vec2i step : kSteps)
            {
                const Vec2i from{position.x + step.x, position.y + step.y};
                if (!level.inBounds(from) || !bfs.reached[indexOf(from)])
                    continue;
                if (!walkTo(state, bfs, from))
                    continue;
                const Vec2i delta{position.x - from.x, position.y - from.y};
                state.move(delta);
                opened = true;
                break;
            }
        }
        if (opened)
            continue;

        // 4) Descend when there is nothing left to do.
        // 这里的 BFS 允许踩楼梯，是整段模拟里唯一会把楼梯当通路的地方。
        const Bfs stairsBfs = explore(level, state.player().position, true);
        for (std::size_t index = 0; index < kCells; ++index)
        {
            if (!stairsBfs.reached[index])
                continue;
            const Vec2i position = positionOf(index);
            if (level.tileAt(position).terrain != Terrain::StairsDown)
                continue;

            const int beforeFloor = state.floor();
            walkTo(state, stairsBfs, position);  // stepping onto the stairs switches floors
            if (state.floor() != beforeFloor)
                return FloorResult::Descended;
        }

        // Nothing left to do: distinguish "content ends here" from a real block.
        // A floor with no down stairs is only finished when nothing beatable
        // is still blocking; otherwise the blocker is the real finding.
        bool hasDownStairs   = false;
        bool blockingMonster = false;
        for (int y = 0; y < kGridHeight; ++y)
        {
            for (int x = 0; x < kGridWidth; ++x)
            {
                const Vec2i   position = {x, y};
                const Tile&   tile     = level.tileAt(position);
                const Entity* entity   = level.entity(tile.entity);

                if (tile.terrain == Terrain::StairsDown)
                    hasDownStairs = true;

                if (entity == nullptr || entity->kind != EntityKind::Monster)
                    continue;
                const MonsterDef* def = state.content().monster(entity->typeId);
                if (def == nullptr)
                    continue;
                if (previewBattle(state.player().stats(), *def).verdict == BattleVerdict::Win)
                    continue;

                constexpr Vec2i kSteps[] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
                for (const Vec2i step : kSteps)
                {
                    const Vec2i from{x + step.x, y + step.y};
                    if (level.inBounds(from) && bfs.reached[indexOf(from)])
                    {
                        blockingMonster = true;
                        break;
                    }
                }
            }
        }

        if (!hasDownStairs && !blockingMonster)
            return FloorResult::ClearedNoStairs;

        stuckReason = "没有可行动作（剩余怪物打不过 / 缺钥匙 / 下楼楼梯不可达）";
        return FloorResult::Stuck;
    }

    stuckReason = "动作数超过上限，疑似死循环";
    return FloorResult::Stuck;
}

void printStuckDetail(const GameState& state)
{
    const Level&  level  = state.level();
    const Player& player = state.player();

    for (int y = 0; y < kGridHeight; ++y)
    {
        for (int x = 0; x < kGridWidth; ++x)
        {
            const Entity* entity = level.entityAt({x, y});
            if (entity == nullptr || entity->kind != EntityKind::Monster)
                continue;
            const MonsterDef* def = state.content().monster(entity->typeId);
            if (def == nullptr)
                continue;
            const BattlePreview preview = previewBattle(player.stats(), *def);
            if (preview.verdict == BattleVerdict::Win)
                continue;
            std::cout << "      挡路: " << def->name << " (" << x << "," << y << ") ";
            if (preview.verdict == BattleVerdict::CannotPierce)
                std::cout << "无法破防 atk " << player.atk << " <= def " << def->def << '\n';
            else
                std::cout << "必败 损失 " << preview.loss << " HP > 现有 " << player.hp << '\n';
        }
    }
}

}  // namespace

int main(int argc, char** argv)
{
    std::filesystem::path assets = std::filesystem::path(argv[0]).parent_path() / "assets";
    if (argc > 1)
        assets = argv[1];

    if (!std::filesystem::exists(assets / "data"))
    {
        std::cerr << "找不到资源目录: " << assets.string() << '\n';
        return 2;
    }

    GameState   state;
    std::string error;
    if (!state.init(assets, error))
    {
        std::cerr << "初始化失败: " << error << '\n';
        return 2;
    }

    for (int floorguard = 0; floorguard < 50; ++floorguard)
    {
        const int   floorNo    = state.floor();
        std::string stuckReason;
        const FloorResult result = simulateFloor(state, stuckReason);

        if (result == FloorResult::Stuck)
        {
            reportState(state, floorNo);
            std::cout << "  STUCK: " << stuckReason << '\n';
            printStuckDetail(state);
            return 1;
        }

        reportState(state, floorNo);
        std::cout << "  OK\n";

        if (result == FloorResult::ClearedNoStairs)
        {
            std::cout << "本层已清空且没有下楼楼梯，原型内容到此结束\n";
            return 0;
        }

        // No next level file means the prototype content ends here.
        const std::string name = (state.floor() < 10 ? "0" : "") + std::to_string(state.floor());
        if (!std::filesystem::exists(assets / "levels" / (name + ".txt")))
        {
            std::cout << "没有更多关卡，原型内容到此结束\n";
            return 0;
        }
    }

    return 0;
}