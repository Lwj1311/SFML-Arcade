#include "GameState.hpp"

#include "LevelLoader.hpp"

#include <system_error>

namespace mt {
namespace {

int* keyForTerrain(Terrain terrain, Keys& keys)
{
    switch (terrain)
    {
        case Terrain::DoorYellow:
            return &keys.yellow;
        case Terrain::DoorBlue:
            return &keys.blue;
        case Terrain::DoorRed:
            return &keys.red;
        default:
            return nullptr;
    }
}

}  // namespace

bool GameState::init(const std::filesystem::path& assetsDirectory, std::string& error)
{
    if (!Content::load(assetsDirectory / "data", content_, error))
        return false;

    levelsDirectory_ = assetsDirectory / "levels";
    player_          = Player{};
    consumed_.clear();
    return loadFloor(1, error);
}

std::filesystem::path GameState::levelPath(int floor) const
{
    const std::string name = (floor < 10 ? "0" : "") + std::to_string(floor);
    return levelsDirectory_ / (name + ".txt");
}

bool GameState::loadFloor(int floor, std::string& error)
{
    Level     level;
    LevelInfo info;
    if (!loadLevel(levelPath(floor), content_, level, info, error))
        return false;

    level_ = std::move(level);
    floor_ = floor;
    applyConsumed();
    player_.position = level_.spawn();
    message_.clear();
    return true;
}

void GameState::applyConsumed()
{
    for (const auto& entry : consumed_)
    {
        if (entry.first == floor_)
            level_.removeEntityById(entry.second);
    }
}

void GameState::markConsumed(std::uint32_t entityId)
{
    consumed_.emplace_back(floor_, entityId);
}

void GameState::resetToSpawn()
{
    player_.position = level_.spawn();
    message_.clear();
}

MoveReport GameState::move(Vec2i delta)
{
    MoveReport report = moveImpl(delta);
    message_          = report.message;
    return report;
}

MoveReport GameState::moveImpl(Vec2i delta)
{
    MoveReport    report;
    const Vec2i   target{player_.position.x + delta.x, player_.position.y + delta.y};

    if (!level_.inBounds(target))
    {
        report.message = "那边是墙";
        return report;
    }

    Tile& tile = level_.tileAt(target);
    if (tile.terrain == Terrain::Wall)
    {
        report.message = "那边是墙";
        return report;
    }

    if (int* keys = keyForTerrain(tile.terrain, player_.keys))
    {
        report.turnConsumed = true;
        if (*keys > 0)
        {
            --*keys;
            tile.terrain   = Terrain::Floor;
            report.message = "打开了一扇门";
        }
        else
        {
            report.message = "钥匙不够";
        }
        return report;
    }

    if (tile.terrain == Terrain::StairsDown || tile.terrain == Terrain::StairsUp)
    {
        const int next = floor_ + (tile.terrain == Terrain::StairsDown ? 1 : -1);
        if (next < 1)
        {
            report.message = "这里没有向下的路";
            return report;
        }

        std::error_code error_code;
        if (!std::filesystem::exists(levelPath(next), error_code))
        {
            report.message = "这一层的楼梯还没接通";
            return report;
        }

        player_.position    = target;
        report.moved        = true;
        report.turnConsumed = true;

        std::string error;
        if (loadFloor(next, error))
        {
            report.floorChanged = true;
            report.message      = "来到第 " + std::to_string(next) + " 层";
        }
        else
        {
            report.message = error;
        }
        return report;
    }

    if (const Entity* entity = level_.entity(tile.entity))
    {
        if (entity->kind == EntityKind::Monster)
        {
            const MonsterDef* def = content_.monster(entity->typeId);
            if (def == nullptr)
            {
                report.message = "未知怪物";
                return report;
            }

            const BattlePreview preview = previewBattle(player_.stats(), *def);
            if (preview.verdict == BattleVerdict::CannotPierce)
            {
                report.message = def->name + "：无法破防";
                return report;
            }
            if (preview.verdict == BattleVerdict::WouldDie)
            {
                report.message = def->name + "：打不过，会损失 " +
                                 std::to_string(preview.loss) + " HP";
                return report;
            }

            PlayerStatsView stats = player_.stats();
            resolveBattle(stats, *def);
            player_.applyStats(stats);
            player_.gold += def->gold;

            const std::uint32_t id = tile.entity;
            level_.removeEntityAt(target);
            markConsumed(id);

            player_.position    = target;
            report.moved        = true;
            report.turnConsumed = true;
            report.message = "击败 " + def->name + "，损失 " + std::to_string(preview.loss) + " HP";
            return report;
        }

        if (entity->kind == EntityKind::Item)
        {
            const ItemDef* def = content_.item(entity->typeId);
            if (def == nullptr)
            {
                report.message = "未知道具";
                return report;
            }

            player_.applyItem(*def);

            const std::uint32_t id = tile.entity;
            level_.removeEntityAt(target);
            markConsumed(id);

            player_.position    = target;
            report.moved        = true;
            report.turnConsumed = true;
            report.message      = "拾取 " + def->name;
            return report;
        }

        report.turnConsumed = true;
        report.message      = "这个人还不会说话（M2 接入对话）";
        return report;
    }

    player_.position    = target;
    report.moved        = true;
    report.turnConsumed = true;
    return report;
}

}  // namespace mt