#include "Level.hpp"

#include <array>

namespace mt {
namespace {

constexpr std::array<const char*, kGridHeight> kDemoRows{
    "###########",
    "#.........#",
    "#.###.###.#",
    "#.#...#...#",
    "#.#.#.#.#.#",
    "#...#...#.#",
    "#.###.#.#.#",
    "#.....#...#",
    "#.###.###.#",
    "#....@....#",
    "###########",
};

}  // namespace

Level::Level()
{
    for (auto& tile : tiles_)
        tile.terrain = Terrain::Floor;
}

Level Level::demo()
{
    Level level;
    for (int y = 0; y < kGridHeight; ++y)
    {
        for (int x = 0; x < kGridWidth; ++x)
        {
            const char glyph = kDemoRows[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)];
            Tile&      tile  = level.tileAt({x, y});
            switch (glyph)
            {
                case '#':
                    tile.terrain = Terrain::Wall;
                    break;
                case '@':
                    tile.terrain = Terrain::Floor;
                    level.spawn_ = {x, y};
                    break;
                default:
                    tile.terrain = Terrain::Floor;
                    break;
            }
        }
    }
    return level;
}

bool Level::inBounds(Vec2i position) const
{
    return position.x >= 0 && position.x < kGridWidth && position.y >= 0 && position.y < kGridHeight;
}

bool Level::isWalkable(Vec2i position) const
{
    if (!inBounds(position))
        return false;
    return tileAt(position).terrain != Terrain::Wall;
}

const Tile& Level::tileAt(Vec2i position) const
{
    static const Tile kOutOfBounds{Terrain::Wall, 0};
    if (!inBounds(position))
        return kOutOfBounds;
    return tiles_[static_cast<std::size_t>(position.y * kGridWidth + position.x)];
}

Tile& Level::tileAt(Vec2i position)
{
    // Callers are expected to check inBounds() first; clamp to the origin so a
    // stray index can never corrupt memory in a release build.
    const int x = position.x < 0 ? 0 : (position.x >= kGridWidth ? kGridWidth - 1 : position.x);
    const int y = position.y < 0 ? 0 : (position.y >= kGridHeight ? kGridHeight - 1 : position.y);
    return tiles_[static_cast<std::size_t>(y * kGridWidth + x)];
}

}  // namespace mt