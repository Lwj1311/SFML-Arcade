#pragma once

#include <SFML/Graphics.hpp>

namespace mt::layout {

// Logical resolution. Everything is laid out in these coordinates; the window
// adapts through a letterboxed sf::View (see main.cpp), so no drawing code ever
// multiplies by a scale factor.
inline constexpr unsigned int kWindowWidth  = 800;
inline constexpr unsigned int kWindowHeight = 600;

inline constexpr float kTileSize = 32.f;

inline constexpr float kMapOriginX = 32.f;
inline constexpr float kMapOriginY = 124.f;
inline constexpr float kMapWidth   = kTileSize * 11.f;
inline constexpr float kMapHeight  = kTileSize * 11.f;

inline constexpr float kPanelX      = kMapOriginX + kMapWidth + 32.f;
inline constexpr float kPanelY      = kMapOriginY;
inline constexpr float kPanelWidth  = 336.f;
inline constexpr float kPanelHeight = kMapHeight;

inline constexpr float kTitleY = 48.f;
inline constexpr float kHintY  = kMapOriginY + kMapHeight + 28.f;

// The single place where grid coordinates become pixels.
[[nodiscard]] inline sf::Vector2f tilePosition(int x, int y)
{
    return {kMapOriginX + static_cast<float>(x) * kTileSize,
            kMapOriginY + static_cast<float>(y) * kTileSize};
}

[[nodiscard]] inline sf::FloatRect tileRect(int x, int y)
{
    const sf::Vector2f position = tilePosition(x, y);
    return {position, {kTileSize, kTileSize}};
}

namespace palette {
inline constexpr sf::Color kBackground{0x14, 0x14, 0x1A};
inline constexpr sf::Color kFloor{0x2B, 0x2B, 0x33};
inline constexpr sf::Color kWall{0x4A, 0x4A, 0x57};
inline constexpr sf::Color kGridLine{0x1C, 0x1C, 0x23};
inline constexpr sf::Color kPanel{0x1C, 0x1C, 0x24};
inline constexpr sf::Color kPanelEdge{0x3A, 0x3A, 0x46};
inline constexpr sf::Color kHero{0xE8, 0xC1, 0x5A};
inline constexpr sf::Color kHeroEdge{0xFF, 0xF0, 0xB4};
inline constexpr sf::Color kTextPrimary{0xF0, 0xEF, 0xE6};
inline constexpr sf::Color kTextDim{0x8A, 0x8A, 0x96};
inline constexpr sf::Color kAccent{0x6F, 0xD2, 0xC0};
}  // namespace palette

}  // namespace mt::layout