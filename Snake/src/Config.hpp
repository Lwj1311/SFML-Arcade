#pragma once

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <cstdint>

namespace cfg
{
inline constexpr unsigned int kWindowWidth  = 1180;
inline constexpr unsigned int kWindowHeight = 800;

inline constexpr int   kCols = 26;
inline constexpr int   kRows = 20;
inline constexpr float kCell = 30.f;

inline constexpr float kBoardX = 48.f;
inline constexpr float kBoardY = 112.f;
inline constexpr float kBoardW = static_cast<float>(kCols) * kCell;
inline constexpr float kBoardH = static_cast<float>(kRows) * kCell;

inline constexpr float kSideX = kBoardX + kBoardW + 36.f;
inline constexpr float kSideW = 268.f;

inline const sf::Color kBg        = sf::Color(6, 9, 18);
inline const sf::Color kBgDeep    = sf::Color(4, 6, 13);
inline const sf::Color kPanel     = sf::Color(12, 19, 34);
inline const sf::Color kPanelAlt  = sf::Color(16, 25, 43);
inline const sf::Color kBorder    = sf::Color(43, 63, 94);
inline const sf::Color kGrid      = sf::Color(49, 69, 102, 46);
inline const sf::Color kText      = sf::Color(231, 242, 255);
inline const sf::Color kMuted     = sf::Color(118, 143, 173);
inline const sf::Color kFaint     = sf::Color(75, 95, 123);
inline const sf::Color kCyan      = sf::Color(51, 245, 209);
inline const sf::Color kCyanDark  = sf::Color(22, 135, 129);
inline const sf::Color kBlue      = sf::Color(80, 142, 255);
inline const sf::Color kPink      = sf::Color(255, 91, 143);
inline const sf::Color kGold      = sf::Color(255, 204, 92);
inline const sf::Color kRed       = sf::Color(255, 77, 101);
inline const sf::Color kWhite     = sf::Color(255, 255, 255);

[[nodiscard]] inline sf::Color withAlpha(sf::Color color, std::uint8_t alpha)
{
    color.a = alpha;
    return color;
}

[[nodiscard]] inline sf::Color fade(sf::Color color, float alpha)
{
    if (alpha <= 0.f)
        return withAlpha(color, static_cast<std::uint8_t>(0));
    if (alpha >= 1.f)
        return color;
    return withAlpha(color, static_cast<std::uint8_t>(alpha * 255.f));
}

[[nodiscard]] inline sf::Color lerp(sf::Color a, sf::Color b, float t)
{
    t = t < 0.f ? 0.f : (t > 1.f ? 1.f : t);
    return sf::Color(static_cast<std::uint8_t>(a.r + (b.r - a.r) * t),
                     static_cast<std::uint8_t>(a.g + (b.g - a.g) * t),
                     static_cast<std::uint8_t>(a.b + (b.b - a.b) * t),
                     static_cast<std::uint8_t>(a.a + (b.a - a.a) * t));
}

[[nodiscard]] inline sf::FloatRect expand(const sf::FloatRect& rect, float amount)
{
    return sf::FloatRect({rect.position.x - amount, rect.position.y - amount},
                         {rect.size.x + amount * 2.f, rect.size.y + amount * 2.f});
}

} // namespace cfg
