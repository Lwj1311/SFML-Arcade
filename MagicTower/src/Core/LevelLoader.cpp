#include "LevelLoader.hpp"

#include <cctype>
#include <fstream>
#include <map>
#include <sstream>
#include <string_view>
#include <vector>

namespace mt {
namespace {

bool isStructural(char glyph)
{
    switch (glyph)
    {
        case '#':
        case '.':
        case '@':
        case 'S':
        case 'D':
        case 'Y':
        case 'B':
        case 'R':
        case 's':
        case 'd':
        case 'r':
            return true;
        default:
            return false;
    }
}

std::string trim(std::string_view text)
{
    std::size_t begin = 0;
    std::size_t end   = text.size();
    while (begin < end && std::isspace(static_cast<unsigned char>(text[begin])))
        ++begin;
    while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1])))
        --end;
    return std::string(text.substr(begin, end - begin));
}

struct LegendEntry
{
    EntityKind  kind{EntityKind::Item};
    std::string typeId;
};

}  // namespace

bool loadLevel(const std::filesystem::path& path,
               const Content&                 content,
               Level&                         level,
               LevelInfo&                     info,
               std::string&                   error)
{
    std::ifstream stream(path, std::ios::binary);
    if (!stream)
    {
        error = "无法打开关卡文件 " + path.string();
        return false;
    }

    std::vector<std::string> lines;
    std::string              raw;
    while (std::getline(stream, raw))
    {
        if (!raw.empty() && raw.back() == '\r')
            raw.pop_back();
        lines.push_back(std::move(raw));
    }

    // The map is always the last 11 non-empty lines; everything above is header.
    std::vector<std::string> content_lines;
    for (const auto& line : lines)
        if (!trim(line).empty())
            content_lines.push_back(line);

    if (content_lines.size() < static_cast<std::size_t>(kGridHeight))
    {
        error = path.filename().string() + ": 内容不足 11 行地图";
        return false;
    }

    const std::size_t mapBegin = content_lines.size() - static_cast<std::size_t>(kGridHeight);

    Level    parsed;
    LevelInfo parsedInfo;
    std::map<char, LegendEntry> legend;

    for (std::size_t i = 0; i < mapBegin; ++i)
    {
        const std::string line = trim(content_lines[i]);
        if (line.rfind("@floor", 0) == 0)
        {
            std::istringstream parser(line.substr(6));
            int                floor = 0;
            if (!(parser >> floor) || floor <= 0)
            {
                error = path.filename().string() + ": @floor 需要一个正整数";
                return false;
            }
            parsedInfo.floor = floor;
            continue;
        }

        const auto equals = line.find('=');
        if (equals == std::string::npos)
            continue;  // free-form header noise (@legend and friends)

        const std::string key = trim(line.substr(0, equals));
        const std::string value = trim(line.substr(equals + 1));
        if (key.size() != 1)
        {
            error = path.filename().string() + ": 图例键必须是单个字符: " + line;
            return false;
        }

        std::istringstream parser(value);
        std::string        kind;
        std::string        typeId;
        if (!(parser >> kind >> typeId))
        {
            error = path.filename().string() + ": 图例格式应为 '<键> = <kind> <id>': " + line;
            return false;
        }

        LegendEntry entry;
        if (kind == "monster")
            entry.kind = EntityKind::Monster;
        else if (kind == "item")
            entry.kind = EntityKind::Item;
        else if (kind == "npc")
            entry.kind = EntityKind::Npc;
        else
        {
            error = path.filename().string() + ": 未知实体种类 '" + kind + "'";
            return false;
        }

        if (entry.kind == EntityKind::Monster && content.monster(typeId) == nullptr)
        {
            error = path.filename().string() + ": monsters.json 里没有 '" + typeId + "'";
            return false;
        }
        if (entry.kind == EntityKind::Item && content.item(typeId) == nullptr)
        {
            error = path.filename().string() + ": items.json 里没有 '" + typeId + "'";
            return false;
        }

        entry.typeId             = typeId;
        legend[key.front()]      = std::move(entry);
    }

    int spawnCount = 0;
    for (int y = 0; y < kGridHeight; ++y)
    {
        const std::string& row = content_lines[mapBegin + static_cast<std::size_t>(y)];
        if (row.size() != static_cast<std::size_t>(kGridWidth))
        {
            error = path.filename().string() + ": 第 " + std::to_string(mapBegin + y + 1) +
                    " 行长度是 " + std::to_string(row.size()) + "，应为 11";
            return false;
        }

        for (int x = 0; x < kGridWidth; ++x)
        {
            const char glyph = row[static_cast<std::size_t>(x)];
            Tile&      tile  = parsed.tileAt({x, y});

            switch (glyph)
            {
                case '#':
                    tile.terrain = Terrain::Wall;
                    continue;
                case '.':
                    tile.terrain = Terrain::Floor;
                    continue;
                case '@':
                    tile.terrain = Terrain::Floor;
                    parsed.setSpawn({x, y});
                    ++spawnCount;
                    continue;
                case 'S':
                    tile.terrain = Terrain::StairsUp;
                    continue;
                case 'D':
                    tile.terrain = Terrain::StairsDown;
                    continue;
                case 'Y':
                    tile.terrain = Terrain::DoorYellow;
                    continue;
                case 'B':
                    tile.terrain = Terrain::DoorBlue;
                    continue;
                case 'R':
                    tile.terrain = Terrain::DoorRed;
                    continue;
                default:
                    break;
            }

            const auto it = legend.find(glyph);
            if (it == legend.end())
            {
                error = path.filename().string() + ": 字符 '" + std::string(1, glyph) +
                        "' 没有图例定义（第 " + std::to_string(y + 1) + " 行第 " +
                        std::to_string(x + 1) + " 列）";
                return false;
            }

            Entity entity;
            entity.kind   = it->second.kind;
            entity.typeId = it->second.typeId;
            tile.entity   = parsed.addEntity(std::move(entity));
            tile.terrain  = Terrain::Floor;
        }
    }

    if (spawnCount != 1)
    {
        error = path.filename().string() + ": 需要恰好一个 '@'，实际 " +
                std::to_string(spawnCount) + " 个";
        return false;
    }

    level = std::move(parsed);
    info  = parsedInfo;
    return true;
}

}  // namespace mt