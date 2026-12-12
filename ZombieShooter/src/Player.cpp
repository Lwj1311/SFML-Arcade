#include "Player.hpp"

#include "Utils.hpp"

#include <algorithm>
#include <cmath>

namespace
{
constexpr float SpriteScale = 1.35f;
constexpr float MuzzleDistance = 36.f;
} // namespace

Player::Player(const sf::Texture& texture)
    : m_texture(texture), m_sprite(texture)
{
    const sf::Vector2u size = texture.getSize();
    m_sprite.setOrigin({size.x / 2.f, size.y / 2.f});
    m_sprite.setScale({SpriteScale, SpriteScale});
    reset({640.f, 360.f});
}

void Player::reset(sf::Vector2f position)
{
    m_position = position;
    m_health = m_maxHealth;
    m_magazine = m_magazineSize;
    m_reserve = 60;
    m_reloading = false;
    m_reloadTimer = 0.f;
    m_fireTimer = 0.f;
    m_recoil = 0.f;
    m_invulnTimer = 0.f;
    m_hitFlash = 0.f;
    m_walkTime = 0.f;
    m_aimAngle = 0.f;
    m_sprite.setPosition(position);
    m_sprite.setRotation(sf::degrees(0.f));
    m_sprite.setColor(sf::Color::White);
}

void Player::update(float dt, sf::Vector2f moveDirection, sf::Vector2f aimPoint, sf::Vector2f arenaSize)
{
    m_fireTimer = std::max(0.f, m_fireTimer - dt);
    m_invulnTimer = std::max(0.f, m_invulnTimer - dt);
    m_hitFlash = std::max(0.f, m_hitFlash - dt);
    m_recoil = std::max(0.f, m_recoil - dt * 46.f);

    if (m_reloading)
    {
        m_reloadTimer -= dt;
        if (m_reloadTimer <= 0.f)
        {
            m_reloading = false;
            const int needed = m_magazineSize - m_magazine;
            const int loaded = std::min(needed, m_reserve);
            m_magazine += loaded;
            m_reserve -= loaded;
        }
    }

    const sf::Vector2f aimVector = aimPoint - m_position;
    if (util::lengthSq(aimVector) > 1.f)
        m_aimAngle = util::angleDegrees(aimVector);

    sf::Vector2f direction = util::normalized(moveDirection);
    if (util::lengthSq(direction) > 0.001f)
    {
        float speed = m_speed;
        if (m_reloading)
            speed *= 0.82f;
        m_position += direction * speed * dt;
        m_walkTime += dt;
    }
    else
    {
        m_walkTime = 0.f;
    }

    m_position = util::clampToRect(m_position, 20.f, arenaSize);

    const sf::Vector2f recoilOffset = util::fromAngle(m_aimAngle) * (-m_recoil * 0.45f);
    m_sprite.setPosition(m_position + recoilOffset);
    m_sprite.setRotation(sf::degrees(m_aimAngle));

    const float bob = (util::lengthSq(direction) > 0.001f) ? std::sin(m_walkTime * 15.f) * 0.02f : 0.f;
    m_sprite.setScale({SpriteScale + bob, SpriteScale - bob});

    if (m_hitFlash > 0.f)
        m_sprite.setColor(sf::Color(255, 120, 110));
    else if (m_invulnTimer > 0.f && std::fmod(m_invulnTimer, 0.16f) < 0.08f)
        m_sprite.setColor(sf::Color(255, 255, 255, 130));
    else
        m_sprite.setColor(sf::Color::White);
}

void Player::draw(sf::RenderTarget& target) const
{
    sf::CircleShape shadow(19.f);
    shadow.setOrigin({19.f, 19.f});
    shadow.setPosition(m_position + sf::Vector2f(0.f, 4.f));
    shadow.setScale({1.f, 0.55f});
    shadow.setFillColor(sf::Color(0, 0, 0, 80));
    target.draw(shadow);

    target.draw(m_sprite);
}

bool Player::canShoot() const
{
    return !m_reloading && m_fireTimer <= 0.f && m_magazine > 0 && m_health > 0;
}

bool Player::shoot()
{
    if (!canShoot())
        return false;

    --m_magazine;
    m_fireTimer = 0.132f;
    m_recoil = 4.6f;
    return true;
}

bool Player::startReload()
{
    if (m_reloading || m_magazine >= m_magazineSize || m_reserve <= 0 || m_health <= 0)
        return false;

    m_reloading = true;
    m_reloadTimer = m_reloadDuration;
    return true;
}

void Player::addAmmo(int amount)
{
    m_reserve = std::min(180, m_reserve + amount);
}

void Player::heal(int amount)
{
    m_health = std::min(m_maxHealth, m_health + amount);
}

bool Player::damage(int amount)
{
    if (m_invulnTimer > 0.f || m_health <= 0)
        return false;

    m_health = std::max(0, m_health - amount);
    m_invulnTimer = 0.75f;
    m_hitFlash = 0.3f;
    return true;
}

float Player::reloadProgress() const
{
    if (!m_reloading)
        return 0.f;
    return util::clampf(1.f - m_reloadTimer / m_reloadDuration, 0.f, 1.f);
}

sf::Vector2f Player::muzzlePosition() const
{
    return m_position + util::fromAngle(m_aimAngle) * MuzzleDistance;
}
