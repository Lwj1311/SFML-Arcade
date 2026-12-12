#pragma once

#include "Core/Level.hpp"
#include "Core/Player.hpp"

#include <SFML/Graphics.hpp>

namespace mt {

// Draws the 11x11 grid and the hero. M0 uses flat colours on purpose: the
// two-stage art strategy keeps gameplay work unblocked until the tile atlas
// arrives in M2 (see magictower-view).
class TileRenderer
{
public:
    void draw(sf::RenderTarget& target, const Level& level, const Player& player) const;

private:
    static sf::Color terrainColor(Terrain terrain);
};

}  // namespace mt