#pragma once

#include <SFML/Graphics/Color.hpp>
#include <SFML/System/String.hpp>
#include <SFML/System/Vector2.hpp>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <random>
#include <string>

namespace util
{
inline constexpr float Pi = 3.14159265358979f;

// 源文件为 UTF-8，中文必须走 fromUtf8，否则 sf::String 会按 ANSI 解释
inline sf::String toSf(const std::string& text)
{
    return sf::String::fromUtf8(text.begin(), text.end());
}

inline float lengthSq(const sf::Vector2f& v)
{
    return v.x * v.x + v.y * v.y;
}

inline float length(const sf::Vector2f& v)
{
    return std::sqrt(lengthSq(v));
}

inline sf::Vector2f normalized(const sf::Vector2f& v)
{
    const float len = length(v);
    return len > 0.0001f ? v / len : sf::Vector2f{0.f, 0.f};
}

inline sf::Vector2f rotated(const sf::Vector2f& v, float degrees)
{
    const float radians = degrees * Pi / 180.f;
    const float c = std::cos(radians);
    const float s = std::sin(radians);
    return {v.x * c - v.y * s, v.x * s + v.y * c};
}

inline sf::Vector2f fromAngle(float degrees)
{
    const float radians = degrees * Pi / 180.f;
    return {std::cos(radians), std::sin(radians)};
}

inline float angleDegrees(const sf::Vector2f& v)
{
    return std::atan2(v.y, v.x) * 180.f / Pi;
}

inline float distance(const sf::Vector2f& a, const sf::Vector2f& b)
{
    return length(b - a);
}

inline float clampf(float value, float low, float high)
{
    return std::max(low, std::min(high, value));
}

inline sf::Vector2f clampToRect(sf::Vector2f point, float margin, sf::Vector2f size)
{
    return {clampf(point.x, margin, size.x - margin), clampf(point.y, margin, size.y - margin)};
}

inline std::mt19937& rng()
{
    static std::mt19937 engine{std::random_device{}()};
    return engine;
}

inline float randomFloat(float low, float high)
{
    std::uniform_real_distribution<float> dist(low, high);
    return dist(rng());
}

inline int randomInt(int low, int high)
{
    std::uniform_int_distribution<int> dist(low, high);
    return dist(rng());
}

inline bool chance(float probability)
{
    return randomFloat(0.f, 1.f) < probability;
}

// 从当前目录向上寻找包含 graphics/player.png 的资源根目录
inline std::filesystem::path findAssetRoot()
{
    std::error_code ec;
    std::filesystem::path dir = std::filesystem::current_path(ec);
    if (ec)
        dir = ".";

    for (int i = 0; i < 5; ++i)
    {
        if (std::filesystem::exists(dir / "graphics" / "player.png", ec))
            return dir;

        const std::filesystem::path parent = dir.parent_path();
        if (parent.empty() || parent == dir)
            break;
        dir = parent;
    }

    return std::filesystem::current_path(ec);
}
} // namespace util

namespace theme
{
inline const sf::Color Text{236, 228, 210};
inline const sf::Color TextDim{160, 154, 140};
inline const sf::Color Accent{196, 44, 38};
inline const sf::Color AccentBright{228, 72, 52};
inline const sf::Color Panel{12, 13, 14, 190};
inline const sf::Color PanelBorder{92, 84, 70, 220};
inline const sf::Color Health{186, 46, 38};
inline const sf::Color Ammo{214, 168, 66};
inline const sf::Color Good{118, 180, 98};
} // namespace theme
