#pragma once

#include "Types.hpp"

#include <array>
#include <cstdint>
#include <vector>

namespace mt {

// A single floor: an 11x11 grid of tiles, an entity table, and a spawn point.
// The grid is fixed-size on purpose (see magictower-level-data); variable
// floor sizes would leak into layout, save files and the balance tool.
class Level
{
public:
    Level();

    // M0 stand-in for the real loader; kept for the tests that only need walls.
    static Level demo();

    [[nodiscard]] bool inBounds(Vec2i position) const;
    [[nodiscard]] bool isWalkable(Vec2i position) const;

    [[nodiscard]] const Tile& tileAt(Vec2i position) const;
    [[nodiscard]] Tile&       tileAt(Vec2i position);

    // Entities are addressed 1-based from Tile::entity, 0 means "no entity".
    // Ids stay valid after the entity is consumed; removing only clears the tile.
    std::uint32_t       addEntity(Entity entity);
    [[nodiscard]] const Entity* entity(std::uint32_t id) const;

    // Returns the entity on that tile (nullptr when empty or out of bounds).
    [[nodiscard]] const Entity* entityAt(Vec2i position) const;
    void                        removeEntityAt(Vec2i position);

    // Used when restoring a save: consumed entities are stored by id, not by
    // position, so map edits do not invalidate the save (see magictower-save).
    void removeEntityById(std::uint32_t id);

    [[nodiscard]] Vec2i spawn() const { return spawn_; }
    void                setSpawn(Vec2i position) { spawn_ = position; }

    [[nodiscard]] std::size_t entityCount() const { return entities_.size(); }

private:
    std::array<Tile, kGridWidth * kGridHeight> tiles_{};
    std::vector<Entity>                        entities_;
    Vec2i                                      spawn_{5, 5};
};

}  // namespace mt