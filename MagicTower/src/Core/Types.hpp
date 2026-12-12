#pragma once

#include <cstdint>
#include <string>

namespace mt {

// ---------------------------------------------------------------------------
// Basic value types. This header must stay free of SFML includes: everything
// in Core/ has to be testable without a window.
// ---------------------------------------------------------------------------

struct Vec2i
{
    int x{};
    int y{};

    constexpr bool operator==(const Vec2i&) const = default;
};

inline constexpr int kGridWidth  = 11;
inline constexpr int kGridHeight = 11;

// Terrain is the lower axis of a cell: what occupies it structurally.
// Entities (monsters, items, NPCs) live in a second axis so that "a monster
// behind a door" stays expressible.
enum class Terrain : std::uint8_t
{
    Floor,
    Wall,
    StairsUp,
    StairsDown,
    DoorYellow,
    DoorBlue,
    DoorRed,
    Portal,
};

enum class EntityKind : std::uint8_t
{
    Monster,
    Item,
    Npc,
};

struct Entity
{
    EntityKind  kind{EntityKind::Item};
    std::string typeId;  // key into Content's monster/item tables
};

struct Keys
{
    int yellow{1};
    int blue{1};
    int red{1};
};

struct Tile
{
    Terrain       terrain{Terrain::Floor};
    std::uint32_t entity{0};  // 0 = empty; 1-based index into Level::entities
};

}  // namespace mt