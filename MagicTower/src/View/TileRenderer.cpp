#include "TileRenderer.hpp"

#include "Layout.hpp"

namespace mt {

sf::Color TileRenderer::terrainColor(Terrain terrain)
{
    switch (terrain)
    {
        case Terrain::Wall:
            return layout::palette::kWall;
        case Terrain::StairsUp:
        case Terrain::StairsDown:
            return {0x3C, 0x4A, 0x5A};
        case Terrain::DoorYellow:
            return {0xB8, 0x8B, 0x2E};
        case Terrain::DoorBlue:
            return {0x2E, 0x5C, 0xB8};
        case Terrain::DoorRed:
            return {0xB8, 0x33, 0x33};
        case Terrain::Portal:
            return {0x6F, 0x3F, 0xA8};
        case Terrain::Floor:
        default:
            return layout::palette::kFloor;
    }
}

void TileRenderer::draw(sf::RenderTarget& target, const Level& level, const Player& player) const
{
    // Backdrop of the board, slightly larger than the grid so the map reads as
    // a framed plate.
    sf::RectangleShape plate({layout::kMapWidth + 8.f, layout::kMapHeight + 8.f});
    plate.setPosition({layout::kMapOriginX - 4.f, layout::kMapOriginY - 4.f});
    plate.setFillColor(layout::palette::kGridLine);
    target.draw(plate);

    for (int y = 0; y < kGridHeight; ++y)
    {
        for (int x = 0; x < kGridWidth; ++x)
        {
            const Tile&        tile = level.tileAt({x, y});
            sf::RectangleShape cell({layout::kTileSize, layout::kTileSize});
            cell.setPosition(layout::tilePosition(x, y));
            cell.setFillColor(terrainColor(tile.terrain));
            cell.setOutlineThickness(1.f);
            cell.setOutlineColor(layout::palette::kGridLine);
            target.draw(cell);
        }
    }

    // Entities: flat colour blocks with a dark edge. M2 replaces these with
    // atlas sprites; the tile -> entity lookup stays identical.
    for (int y = 0; y < kGridHeight; ++y)
    {
        for (int x = 0; x < kGridWidth; ++x)
        {
            const Entity* entity = level.entity(level.tileAt({x, y}).entity);
            if (entity == nullptr)
                continue;

            sf::Color color{};
            float     inset = 8.f;
            switch (entity->kind)
            {
                case EntityKind::Monster:
                    color = {0xC0, 0x39, 0x39};
                    inset = 7.f;
                    break;
                case EntityKind::Item:
                    color = layout::palette::kAccent;
                    inset = 11.f;
                    break;
                case EntityKind::Npc:
                    color = {0x9B, 0x6B, 0xD8};
                    inset = 9.f;
                    break;
            }

            const sf::Vector2f origin = layout::tilePosition(x, y);
            sf::RectangleShape marker(
                {layout::kTileSize - inset * 2.f, layout::kTileSize - inset * 2.f});
            marker.setPosition({origin.x + inset, origin.y + inset});
            marker.setFillColor(color);
            marker.setOutlineThickness(1.f);
            marker.setOutlineColor(layout::palette::kGridLine);
            target.draw(marker);
        }
    }

    // Hero: inset square with a bright edge, the classic "you are here" marker.
    constexpr float    kInset     = 6.f;
    const sf::Vector2f heroOrigin = layout::tilePosition(player.position.x, player.position.y);
    sf::RectangleShape hero({layout::kTileSize - kInset * 2.f, layout::kTileSize - kInset * 2.f});
    hero.setPosition({heroOrigin.x + kInset, heroOrigin.y + kInset});
    hero.setFillColor(layout::palette::kHero);
    hero.setOutlineThickness(2.f);
    hero.setOutlineColor(layout::palette::kHeroEdge);
    target.draw(hero);
}

}  // namespace mt