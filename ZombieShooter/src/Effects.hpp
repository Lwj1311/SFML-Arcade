#pragma once

#include <SFML/Graphics.hpp>

#include <deque>
#include <string>

// 集中管理所有“打击感”效果：屏幕震动、粒子、血迹、伤害数字、受击闪屏
class Effects
{
public:
    Effects(const sf::Font& damageFont, const sf::Texture& bloodTexture);

    void reset();
    void update(float dt);

    void drawDecals(sf::RenderTarget& target) const;
    void drawParticles(sf::RenderTarget& target);
    void drawFloatingTexts(sf::RenderTarget& target) const;
    void drawOverlay(sf::RenderTarget& target) const;

    void bloodBurst(sf::Vector2f position, sf::Vector2f direction, int count = 12);
    void bloodDecal(sf::Vector2f position, float scale = 1.f);
    void muzzleFlash(sf::Vector2f position, float angleDegrees);
    void sparks(sf::Vector2f position, float angleDegrees, int count = 6);
    void dust(sf::Vector2f position, int count = 6);
    void damageNumber(sf::Vector2f position, int amount, sf::Color color);
    void floatingText(sf::Vector2f position, const std::string& text, sf::Color color, unsigned size = 22);
    void addShake(float amount);
    void flash(sf::Color color, float strength);

    sf::Vector2f shakeOffset() const { return m_shakeOffset; }

private:
    struct Particle
    {
        sf::Vector2f position;
        sf::Vector2f velocity;
        float life = 0.f;
        float maxLife = 1.f;
        float radius = 2.f;
        float drag = 2.f;
        sf::Color color;
        bool glow = false;
    };

    struct Decal
    {
        sf::Sprite sprite;
    };

    struct FloatingText
    {
        sf::Text text;
        sf::Vector2f velocity;
        float life = 1.f;
        float maxLife = 1.f;
        sf::Color baseColor;
    };

    void updateShake(float dt);
    void addParticle(const Particle& particle);

    const sf::Font& m_damageFont;
    const sf::Texture& m_bloodTexture;

    std::deque<Particle> m_particles;
    std::deque<Decal> m_decals;
    std::deque<FloatingText> m_floatingTexts;

    float m_trauma = 0.f;
    sf::Vector2f m_shakeOffset{0.f, 0.f};

    sf::Color m_flashColor{255, 255, 255};
    float m_flashAlpha = 0.f;
    float m_flashDecay = 0.f;
};
