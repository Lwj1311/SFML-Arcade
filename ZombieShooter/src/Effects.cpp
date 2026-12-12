#include "Effects.hpp"

#include "Utils.hpp"

#include <algorithm>

Effects::Effects(const sf::Font& damageFont, const sf::Texture& bloodTexture)
    : m_damageFont(damageFont), m_bloodTexture(bloodTexture)
{
}

void Effects::reset()
{
    m_particles.clear();
    m_decals.clear();
    m_floatingTexts.clear();
    m_trauma = 0.f;
    m_shakeOffset = {0.f, 0.f};
    m_flashAlpha = 0.f;
    m_flashDecay = 0.f;
}

void Effects::addParticle(const Particle& particle)
{
    if (m_particles.size() >= 500)
        m_particles.pop_front();
    m_particles.push_back(particle);
}

void Effects::update(float dt)
{
    for (auto& particle : m_particles)
    {
        particle.life -= dt;
        particle.velocity *= std::max(0.f, 1.f - particle.drag * dt);
        particle.position += particle.velocity * dt;
    }

    std::erase_if(m_particles, [](const Particle& particle) { return particle.life <= 0.f; });

    for (auto& floating : m_floatingTexts)
    {
        floating.life -= dt;
        floating.text.move(floating.velocity * dt);
        floating.velocity *= std::max(0.f, 1.f - 2.4f * dt);

        const float ratio = util::clampf(floating.life / floating.maxLife, 0.f, 1.f);
        const auto alpha = static_cast<std::uint8_t>(255.f * ratio);
        sf::Color fill = floating.baseColor;
        fill.a = alpha;
        floating.text.setFillColor(fill);

        sf::Color outline = sf::Color::Black;
        outline.a = alpha;
        floating.text.setOutlineColor(outline);
    }

    std::erase_if(m_floatingTexts, [](const FloatingText& floating) { return floating.life <= 0.f; });

    if (m_flashAlpha > 0.f)
    {
        m_flashAlpha = std::max(0.f, m_flashAlpha - m_flashDecay * dt);
    }

    updateShake(dt);
}

void Effects::updateShake(float dt)
{
    m_trauma = std::max(0.f, m_trauma - dt * 1.9f);
    const float strength = m_trauma * m_trauma * 15.f;
    m_shakeOffset = {util::randomFloat(-strength, strength), util::randomFloat(-strength, strength)};
}

void Effects::drawDecals(sf::RenderTarget& target) const
{
    for (const auto& decal : m_decals)
        target.draw(decal.sprite);
}

void Effects::drawParticles(sf::RenderTarget& target)
{
    for (const auto& particle : m_particles)
    {
        if (particle.glow)
            continue;

        const float ratio = util::clampf(particle.life / particle.maxLife, 0.f, 1.f);
        sf::CircleShape shape(particle.radius);
        shape.setOrigin({particle.radius, particle.radius});
        shape.setPosition(particle.position);
        sf::Color color = particle.color;
        color.a = static_cast<std::uint8_t>(std::min(255.f, color.a * ratio));
        shape.setFillColor(color);
        target.draw(shape);
    }

    sf::RenderStates additive;
    additive.blendMode = sf::BlendAdd;

    for (const auto& particle : m_particles)
    {
        if (!particle.glow)
            continue;

        const float ratio = util::clampf(particle.life / particle.maxLife, 0.f, 1.f);
        sf::CircleShape shape(particle.radius);
        shape.setOrigin({particle.radius, particle.radius});
        shape.setPosition(particle.position);
        sf::Color color = particle.color;
        color.a = static_cast<std::uint8_t>(std::min(255.f, color.a * ratio * ratio));
        shape.setFillColor(color);
        target.draw(shape, additive);
    }
}

void Effects::drawFloatingTexts(sf::RenderTarget& target) const
{
    for (const auto& floating : m_floatingTexts)
        target.draw(floating.text);
}

void Effects::drawOverlay(sf::RenderTarget& target) const
{
    if (m_flashAlpha <= 0.f)
        return;

    const sf::Vector2f size(target.getSize());
    sf::RectangleShape overlay(size);
    sf::Color color = m_flashColor;
    color.a = static_cast<std::uint8_t>(util::clampf(m_flashAlpha, 0.f, 255.f));
    overlay.setFillColor(color);
    target.draw(overlay);
}

void Effects::bloodBurst(sf::Vector2f position, sf::Vector2f direction, int count)
{
    const sf::Vector2f base = util::normalized(direction);
    const float baseAngle = util::angleDegrees(base);

    for (int i = 0; i < count; ++i)
    {
        const float angle = baseAngle + util::randomFloat(-55.f, 55.f);
        const float speed = util::randomFloat(70.f, 300.f);

        Particle particle;
        particle.position = position;
        particle.velocity = util::fromAngle(angle) * speed;
        particle.maxLife = util::randomFloat(0.28f, 0.72f);
        particle.life = particle.maxLife;
        particle.radius = util::randomFloat(1.4f, 4.2f);
        particle.drag = 3.8f;
        particle.color = sf::Color(static_cast<std::uint8_t>(util::randomInt(105, 170)),
                                   static_cast<std::uint8_t>(util::randomInt(8, 28)),
                                   static_cast<std::uint8_t>(util::randomInt(10, 30)), 235);
        addParticle(particle);
    }
}

void Effects::bloodDecal(sf::Vector2f position, float scale)
{
    if (m_decals.size() >= 90)
        m_decals.pop_front();

    Decal decal{sf::Sprite(m_bloodTexture)};
    const sf::Vector2u size = m_bloodTexture.getSize();
    decal.sprite.setOrigin({size.x / 2.f, size.y / 2.f});
    decal.sprite.setPosition(position);
    decal.sprite.setRotation(sf::degrees(util::randomFloat(0.f, 360.f)));
    const float scaleXY = scale * util::randomFloat(0.75f, 1.35f);
    decal.sprite.setScale({scaleXY, scaleXY});
    decal.sprite.setColor(sf::Color(120, 24, 20, static_cast<std::uint8_t>(util::randomInt(120, 195))));

    m_decals.push_back(decal);
}

void Effects::muzzleFlash(sf::Vector2f position, float angleDegrees)
{
    Particle flash;
    flash.position = position;
    flash.velocity = {0.f, 0.f};
    flash.maxLife = 0.055f;
    flash.life = flash.maxLife;
    flash.radius = util::randomFloat(9.f, 13.f);
    flash.drag = 0.f;
    flash.color = sf::Color(255, 214, 120, 230);
    flash.glow = true;
    addParticle(flash);

    for (int i = 0; i < 7; ++i)
    {
        const float angle = angleDegrees + util::randomFloat(-24.f, 24.f);
        Particle spark;
        spark.position = position;
        spark.velocity = util::fromAngle(angle) * util::randomFloat(180.f, 520.f);
        spark.maxLife = util::randomFloat(0.06f, 0.18f);
        spark.life = spark.maxLife;
        spark.radius = util::randomFloat(1.f, 2.4f);
        spark.drag = 6.f;
        spark.color = sf::Color(255, static_cast<std::uint8_t>(util::randomInt(180, 230)), 90, 235);
        spark.glow = true;
        addParticle(spark);
    }
}

void Effects::sparks(sf::Vector2f position, float angleDegrees, int count)
{
    for (int i = 0; i < count; ++i)
    {
        const float angle = angleDegrees + 180.f + util::randomFloat(-70.f, 70.f);
        Particle spark;
        spark.position = position;
        spark.velocity = util::fromAngle(angle) * util::randomFloat(120.f, 340.f);
        spark.maxLife = util::randomFloat(0.12f, 0.3f);
        spark.life = spark.maxLife;
        spark.radius = util::randomFloat(0.8f, 2.f);
        spark.drag = 5.f;
        spark.color = sf::Color(255, static_cast<std::uint8_t>(util::randomInt(190, 240)), 120, 220);
        spark.glow = true;
        addParticle(spark);
    }
}

void Effects::dust(sf::Vector2f position, int count)
{
    for (int i = 0; i < count; ++i)
    {
        Particle particle;
        particle.position = position + sf::Vector2f(util::randomFloat(-8.f, 8.f), util::randomFloat(-8.f, 8.f));
        particle.velocity = util::fromAngle(util::randomFloat(0.f, 360.f)) * util::randomFloat(25.f, 90.f);
        particle.maxLife = util::randomFloat(0.35f, 0.7f);
        particle.life = particle.maxLife;
        particle.radius = util::randomFloat(2.f, 5.f);
        particle.drag = 2.5f;
        particle.color = sf::Color(120, 112, 96, 120);
        addParticle(particle);
    }
}

void Effects::damageNumber(sf::Vector2f position, int amount, sf::Color color)
{
    floatingText(position, std::to_string(amount), color, 22);
}

void Effects::floatingText(sf::Vector2f position, const std::string& text, sf::Color color, unsigned size)
{
    sf::Text sfText(m_damageFont, util::toSf(text), size);
    sfText.setStyle(sf::Text::Bold);
    sfText.setFillColor(color);
    sfText.setOutlineColor(sf::Color::Black);
    sfText.setOutlineThickness(2.f);

    const sf::FloatRect bounds = sfText.getLocalBounds();
    sfText.setOrigin(bounds.position + bounds.size / 2.f);
    sfText.setPosition(position);

    FloatingText floating{
        sfText,
        sf::Vector2f(util::randomFloat(-18.f, 18.f), -58.f),
        0.85f,
        0.85f,
        color,
    };
    m_floatingTexts.push_back(floating);
}

void Effects::addShake(float amount)
{
    m_trauma = std::min(1.f, m_trauma + amount);
}

void Effects::flash(sf::Color color, float strength)
{
    m_flashColor = color;
    m_flashAlpha = util::clampf(strength, 0.f, 1.f) * 255.f;
    m_flashDecay = m_flashAlpha / 0.32f;
}
