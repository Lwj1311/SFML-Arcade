#pragma once

#include <SFML/Graphics.hpp>

enum class ZombieType
{
    Chaser,
    Crawler,
    Bloater,
};

class Zombie
{
public:
    Zombie(ZombieType type, sf::Vector2f position, const sf::Texture& texture, int wave);

    void update(float dt, sf::Vector2f target);
    void draw(sf::RenderTarget& target) const;

    // 返回是否被击杀
    bool takeDamage(int amount, sf::Vector2f direction);
    void push(sf::Vector2f offset);

    ZombieType type() const { return m_type; }
    bool alive() const { return m_alive; }
    sf::Vector2f position() const { return m_position; }
    float radius() const { return m_radius; }
    int damage() const { return m_damage; }
    int scoreValue() const { return m_scoreValue; }
    bool attackReady() const { return m_attackTimer <= 0.f; }
    void resetAttack() { m_attackTimer = 0.8f; }

private:
    ZombieType m_type;
    sf::Sprite m_sprite;

    sf::Vector2f m_position{};
    float m_angle = 0.f;
    float m_walkTime = 0.f;

    int m_hp = 1;
    int m_maxHp = 1;
    float m_speed = 80.f;
    float m_radius = 16.f;
    int m_damage = 5;
    int m_scoreValue = 50;
    float m_attackTimer = 0.f;
    float m_hitFlash = 0.f;
    float m_spriteScale = 1.f;
    float m_rotationOffset = 0.f;
    float m_pulse = 0.f;

    bool m_alive = true;
};
