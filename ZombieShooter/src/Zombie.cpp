#include "Zombie.hpp"

#include "Utils.hpp"

#include <algorithm>
#include <cmath>

Zombie::Zombie(ZombieType type, sf::Vector2f position, const sf::Texture& texture, int wave)
    : m_type(type), m_sprite(texture), m_position(position)
{
    switch (type)
    {
    case ZombieType::Chaser:
        m_hp = 34;
        m_speed = 104.f;
        m_radius = 18.f;
        m_damage = 9;
        m_scoreValue = 100;
        m_spriteScale = 1.18f;
        m_rotationOffset = 90.f; // 素材头部朝上
        break;
    case ZombieType::Crawler:
        m_hp = 20;
        m_speed = 168.f;
        m_radius = 14.f;
        m_damage = 6;
        m_scoreValue = 80;
        m_spriteScale = 1.05f;
        m_rotationOffset = 180.f; // 素材头部朝左
        break;
    case ZombieType::Bloater:
        m_hp = 175;
        m_speed = 50.f;
        m_radius = 31.f;
        m_damage = 24;
        m_scoreValue = 320;
        m_spriteScale = 1.02f;
        m_rotationOffset = 0.f; // 素材头部朝右
        m_pulse = util::randomFloat(0.f, 6.28f);
        break;
    }

    // 波次成长
    const float hpScale = 1.f + static_cast<float>(wave - 1) * 0.10f;
    m_hp = static_cast<int>(static_cast<float>(m_hp) * hpScale);
    m_maxHp = m_hp;
    m_speed *= 1.f + std::min(0.32f, static_cast<float>(wave) * 0.015f);

    const sf::Vector2u size = texture.getSize();
    m_sprite.setOrigin({size.x / 2.f, size.y / 2.f});
    m_sprite.setPosition(position);
    m_sprite.setScale({m_spriteScale, m_spriteScale});
}

void Zombie::update(float dt, sf::Vector2f target)
{
    m_attackTimer = std::max(0.f, m_attackTimer - dt);
    m_hitFlash = std::max(0.f, m_hitFlash - dt);
    m_walkTime += dt;

    const sf::Vector2f toTarget = target - m_position;
    if (util::lengthSq(toTarget) > 1.f)
    {
        const sf::Vector2f direction = util::normalized(toTarget);
        m_position += direction * m_speed * dt;
        m_angle = util::angleDegrees(direction);
    }

    m_sprite.setPosition(m_position);

    const float sway = std::sin(m_walkTime * (m_type == ZombieType::Crawler ? 11.f : 7.f)) * 4.f;
    m_sprite.setRotation(sf::degrees(m_angle + m_rotationOffset + sway));

    if (m_type == ZombieType::Bloater)
    {
        const float pulse = 1.f + std::sin(m_walkTime * 5.f + m_pulse) * 0.035f;
        m_sprite.setScale({m_spriteScale * pulse, m_spriteScale * (2.f - pulse)});
    }

    m_sprite.setColor(m_hitFlash > 0.f ? sf::Color(255, 245, 235) : sf::Color::White);
}

void Zombie::draw(sf::RenderTarget& target) const
{
    sf::CircleShape shadow(m_radius * m_spriteScale);
    shadow.setOrigin({m_radius * m_spriteScale, m_radius * m_spriteScale});
    shadow.setPosition(m_position + sf::Vector2f(0.f, 4.f));
    shadow.setScale({1.f, 0.5f});
    shadow.setFillColor(sf::Color(0, 0, 0, 70));
    target.draw(shadow);

    target.draw(m_sprite);
}

bool Zombie::takeDamage(int amount, sf::Vector2f direction)
{
    if (!m_alive)
        return false;

    m_hp -= amount;
    m_hitFlash = 0.09f;
    m_position += util::normalized(direction) * 6.f;

    if (m_hp <= 0)
    {
        m_alive = false;
        return true;
    }
    return false;
}

void Zombie::push(sf::Vector2f offset)
{
    m_position += offset;
    m_sprite.setPosition(m_position);
}
