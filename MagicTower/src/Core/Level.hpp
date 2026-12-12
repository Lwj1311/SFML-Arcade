#pragma once

#include "Types.hpp"

#include <array>

namespace mt {

// A single floor: an 11x11 grid of tiles plus a spawn point.
// The grid is fixed-size on purpose (see magictower-level-data); variable
// floor sizes would leak into layout, save files and the balance tool.
class Level
{
public:
    Level();

    // M0 stand-in for the real ASCII loader: a bordered room with a few
    // interior walls so collision can be exercised by hand.
    static Level demo();

    [[nodiscard]] bool inBounds(Vec2i position) const;
    [[nodiscard]] bool isWalkable(Vec2i position) const;

    [[nodiscard]] const Tile& tileAt(Vec2i position) const;
    [[nodiscard]] Tile&       tileAt(Vec2i position);

    [[nodiscard]] Vec2i spawn() const { return spawn_; }
    void                setSpawn(Vec2i position) { spawn_ = position; }

private:
    std::array<Tile, kGridWidth * kGridHeight> tiles_{};
    Vec2i                                      spawn_{5, 5};
};

}  // namespace mt