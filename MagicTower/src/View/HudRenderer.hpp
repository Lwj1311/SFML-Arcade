#pragma once

#include "Core/Player.hpp"

#include <SFML/Graphics.hpp>

#include <filesystem>

namespace mt {

// Right-hand status panel plus the title line. Read-only view of Player, no
// game rules live here.
class HudRenderer
{
public:
    bool loadFont(const std::filesystem::path& fontPath);

    void draw(sf::RenderTarget& target, const Player& player, int floor) const;

private:
    sf::Font font_{};
    bool     hasFont_ = false;
};

}  // namespace mt