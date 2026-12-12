#pragma once

#include <SFML/Graphics.hpp>

class Player
{
public:
    explicit Player(const sf::Texture& texture);

    void reset(sf::Vector2f position);
    void update(float dt, sf::Vector2f moveDirection, sf::Vector2f aimPoint, sf::Vector2f arenaSize);
    void draw(sf::RenderTarget& target) const;

    bool canShoot() const;
    bool shoot();
    bool startReload();
    void addAmmo(int amount);
    bool damage(int amount);
    void heal(int amount);

    sf::Vector2f position() const { return m_position; }
    sf::Vector2f muzzlePosition() const;
    float aimAngle() const { return m_aimAngle; }
    float radius() const { return 17.f; }

    int health() const { return m_health; }
    int maxHealth() const { return m_maxHealth; }
    int magazine() const { return m_magazine; }
    int magazineSize() const { return m_magazineSize; }
    int reserve() const { return m_reserve; }
    bool isReloading() const { return m_reloading; }
    bool isAlive() const { return m_health > 0; }
    float reloadProgress() const;

private:
    const sf::Texture& m_texture;
    sf::Sprite m_sprite;

    sf::Vector2f m_position{};
    float m_aimAngle = 0.f;

    int m_health = 100;
    int m_maxHealth = 100;
    int m_magazine = 12;
    int m_magazineSize = 12;
    int m_reserve = 60;

    bool m_reloading = false;
    float m_reloadTimer = 0.f;
    float m_reloadDuration = 1.35f;
    float m_fireTimer = 0.f;
    float m_recoil = 0.f;
    float m_invulnTimer = 0.f;
    float m_hitFlash = 0.f;
    float m_walkTime = 0.f;
    float m_speed = 252.f;
};
