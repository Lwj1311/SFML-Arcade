#include "Game.hpp"

#include "Utils.hpp"

#include <algorithm>
#include <cmath>

namespace
{
constexpr float ArenaWidth = 1280.f;
constexpr float ArenaHeight = 720.f;
constexpr int BulletDamage = 20;
constexpr float BulletSpeed = 1250.f;
constexpr float BulletLifetime = 0.95f;

std::string waveText(int wave)
{
    return "第 " + std::to_string(wave) + " 波";
}
} // namespace

Game::Game()
    : m_window(sf::VideoMode({static_cast<unsigned>(ArenaWidth), static_cast<unsigned>(ArenaHeight)}),
               util::toSf("ZOMBIE SHOOTER · 尸潮围城"),
               sf::Style::Titlebar | sf::Style::Close),
      m_view(sf::FloatRect({0.f, 0.f}, {ArenaWidth, ArenaHeight})),
      m_shakeView(m_view),
      m_assets(util::findAssetRoot()),
      m_effects(m_assets.titleFont(), m_assets.texture("blood")),
      m_player(m_assets.texture("player")),
      m_floorTexture(m_assets.texture("background_sheet")),
      m_floor(sf::PrimitiveType::Triangles),
      m_menuBackground(m_assets.texture("background")),
      m_crosshair(m_assets.texture("crosshair")),
      m_healthTexture(m_assets.texture("health_pickup")),
      m_ammoTexture(m_assets.texture("ammo_icon"))
{
    m_window.setVerticalSyncEnabled(false);
    m_window.setFramerateLimit(120);
    m_window.setKeyRepeatEnabled(false);
    m_window.setMouseCursorVisible(true);

    const sf::Vector2u menuSize = m_menuBackground.getTexture().getSize();
    m_menuBackground.setScale({ArenaWidth / static_cast<float>(menuSize.x),
                               ArenaHeight / static_cast<float>(menuSize.y)});

    const sf::Vector2u crosshairSize = m_crosshair.getTexture().getSize();
    m_crosshair.setOrigin({crosshairSize.x / 2.f, crosshairSize.y / 2.f});
    m_crosshair.setScale({0.9f, 0.9f});
    m_crosshair.setColor(sf::Color(255, 255, 255, 225));

    buildFloor();
    buildVignette();
}

void Game::buildVignette()
{
    constexpr unsigned width = 320;
    constexpr unsigned height = 180;
    sf::Image image({width, height}, sf::Color(0, 0, 0, 0));

    const sf::Vector2f center{width / 2.f, height / 2.f};
    const float maxDistance = std::sqrt(center.x * center.x + center.y * center.y);

    for (unsigned y = 0; y < height; ++y)
    {
        for (unsigned x = 0; x < width; ++x)
        {
            const float dx = (static_cast<float>(x) + 0.5f - center.x) / maxDistance;
            const float dy = (static_cast<float>(y) + 0.5f - center.y) / maxDistance;
            const float distance = std::sqrt(dx * dx + dy * dy);
            const float t = util::clampf((distance - 0.42f) / 0.58f, 0.f, 1.f);
            const auto alpha = static_cast<std::uint8_t>(std::pow(t, 1.8f) * 215.f);
            image.setPixel({x, y}, sf::Color(4, 5, 7, alpha));
        }
    }

    (void)m_vignetteTexture.loadFromImage(image);
    m_vignetteTexture.setSmooth(true);
    m_vignette = std::make_unique<sf::Sprite>(m_vignetteTexture);
    m_vignette->setScale({ArenaWidth / static_cast<float>(width), ArenaHeight / static_cast<float>(height)});
}

int Game::run()
{
    sf::Clock clock;
    while (m_window.isOpen())
    {
        const float dt = std::min(clock.restart().asSeconds(), 0.05f);
        processEvents();
        update(dt);
        render();
    }
    return 0;
}

void Game::buildFloor()
{
    const sf::Vector2u textureSize = m_floorTexture.getSize();
    const float tile = 64.f;
    const int columns = static_cast<int>(ArenaWidth / tile) + 1;
    const int rows = static_cast<int>(ArenaHeight / tile) + 1;
    const int frameHeight = static_cast<int>(textureSize.y) / 4;

    m_floor.clear();
    m_floor.setPrimitiveType(sf::PrimitiveType::Triangles);
    m_floor.resize(static_cast<std::size_t>(columns) * static_cast<std::size_t>(rows) * 6);

    std::size_t index = 0;
    for (int row = 0; row < rows; ++row)
    {
        for (int column = 0; column < columns; ++column)
        {
            const float x = static_cast<float>(column) * tile;
            const float y = static_cast<float>(row) * tile;

            // 用哈希挑选瓦片帧，打散斜向重复的棋盘感
            std::uint32_t hash = static_cast<std::uint32_t>(column) * 73856093u ^
                                 static_cast<std::uint32_t>(row) * 19349663u;
            hash ^= hash >> 13;
            hash *= 1274126177u;
            hash ^= hash >> 16;

            const std::uint32_t roll = hash % 100u;
            int frame = 0;
            if (roll < 54)
                frame = 0;
            else if (roll < 80)
                frame = 2;
            else if (roll < 91)
                frame = 1;
            else
                frame = 3;

            const float u0 = 0.f;
            const float v0 = static_cast<float>(frame * frameHeight);
            const float u1 = static_cast<float>(textureSize.x);
            const float v1 = static_cast<float>((frame + 1) * frameHeight);

            const auto shade = static_cast<std::uint8_t>(150 + (hash >> 8) % 26);
            const sf::Color color(static_cast<std::uint8_t>(std::min(255u, static_cast<unsigned>(shade) + 12u)),
                                  static_cast<std::uint8_t>(std::min(255u, static_cast<unsigned>(shade) + 3u)),
                                  static_cast<std::uint8_t>(shade - 16));

            const auto addVertex = [&](float px, float py, float u, float v)
            {
                m_floor[index++] = sf::Vertex{sf::Vector2f(px, py), color, sf::Vector2f(u, v)};
            };

            addVertex(x, y, u0, v0);
            addVertex(x + tile, y, u1, v0);
            addVertex(x + tile, y + tile, u1, v1);

            addVertex(x, y, u0, v0);
            addVertex(x + tile, y + tile, u1, v1);
            addVertex(x, y + tile, u0, v1);
        }
    }
}

void Game::processEvents()
{
    while (const std::optional event = m_window.pollEvent())
        handleEvent(*event);
}

void Game::handleEvent(const sf::Event& event)
{
    using Key = sf::Keyboard::Key;

    if (event.is<sf::Event::Closed>())
    {
        m_window.close();
        return;
    }

    if (event.is<sf::Event::FocusLost>() && m_state == State::Playing)
    {
        setState(State::Paused);
        return;
    }

    if (const auto* key = event.getIf<sf::Event::KeyPressed>())
    {
        if (key->code == Key::M)
            m_assets.setMuted(!m_assets.isMuted());

        switch (m_state)
        {
        case State::MainMenu:
            if (key->code == Key::Enter || key->code == Key::Space)
                startNewGame();
            else if (key->code == Key::Escape)
                m_window.close();
            break;
        case State::Playing:
            if (key->code == Key::Escape)
                setState(State::Paused);
            else if (key->code == Key::R)
                tryReload();
            break;
        case State::Paused:
            if (key->code == Key::Escape)
                setState(State::Playing);
            break;
        case State::GameOver:
            if (key->code == Key::Enter || key->code == Key::Space)
                startNewGame();
            else if (key->code == Key::Escape)
                returnToMenu();
            break;
        }
        return;
    }

    if (const auto* mouse = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mouse->button == sf::Mouse::Button::Left)
            handleClick();
    }
}

void Game::handleClick()
{
    if (m_state == State::Playing)
        return;

    m_mouseUi = m_window.mapPixelToCoords(sf::Mouse::getPosition(m_window), m_view);

    std::vector<Button> buttons;
    switch (m_state)
    {
    case State::MainMenu:
        buttons = menuButtons();
        break;
    case State::Paused:
        buttons = pauseButtons();
        break;
    case State::GameOver:
        buttons = gameOverButtons();
        break;
    default:
        return;
    }

    for (const auto& button : buttons)
    {
        if (!button.bounds.contains(m_mouseUi))
            continue;

        switch (m_state)
        {
        case State::MainMenu:
            if (button.action == 0)
                startNewGame();
            else
                m_window.close();
            break;
        case State::Paused:
            if (button.action == 0)
                setState(State::Playing);
            else if (button.action == 1)
                startNewGame();
            else
                returnToMenu();
            break;
        case State::GameOver:
            if (button.action == 0)
                startNewGame();
            else
                returnToMenu();
            break;
        default:
            break;
        }
        return;
    }
}

void Game::setState(State state)
{
    m_state = state;
    m_window.setMouseCursorVisible(state != State::Playing);
    if (state != State::Playing)
        m_shakeView = m_view;
}

void Game::startNewGame()
{
    m_zombies.clear();
    m_bullets.clear();
    m_pickups.clear();
    m_effects.reset();

    m_player.reset({ArenaWidth / 2.f, ArenaHeight / 2.f});

    m_wave = 0;
    m_zombiesToSpawn = 0;
    m_spawnTimer = 0.f;
    m_waveBreak = 2.f;
    m_score = 0;
    m_kills = 0;
    m_finalWave = 0;
    m_autoReloadTimer = 0.f;
    m_elapsed = 0.f;

    showBanner("准备迎击尸潮", 2.f);
    setState(State::Playing);
}

void Game::returnToMenu()
{
    m_zombies.clear();
    m_bullets.clear();
    m_pickups.clear();
    m_effects.reset();
    m_window.setMouseCursorVisible(true);
    m_state = State::MainMenu;
}

void Game::update(float dt)
{
    m_mouseWorld = m_window.mapPixelToCoords(sf::Mouse::getPosition(m_window), m_view);
    m_mouseUi = m_mouseWorld;

    if (m_state == State::MainMenu)
    {
        m_menuTime += dt;
        return;
    }

    if (m_state == State::Playing)
        updatePlaying(dt);
}

void Game::updatePlaying(float dt)
{
    m_elapsed += dt;
    m_bannerTimer = std::max(0.f, m_bannerTimer - dt);
    m_autoReloadTimer = std::max(0.f, m_autoReloadTimer - dt);
    m_effects.update(dt);

    sf::Vector2f move{0.f, 0.f};
    using Key = sf::Keyboard::Key;
    if (sf::Keyboard::isKeyPressed(Key::A) || sf::Keyboard::isKeyPressed(Key::Left))
        move.x -= 1.f;
    if (sf::Keyboard::isKeyPressed(Key::D) || sf::Keyboard::isKeyPressed(Key::Right))
        move.x += 1.f;
    if (sf::Keyboard::isKeyPressed(Key::W) || sf::Keyboard::isKeyPressed(Key::Up))
        move.y -= 1.f;
    if (sf::Keyboard::isKeyPressed(Key::S) || sf::Keyboard::isKeyPressed(Key::Down))
        move.y += 1.f;

    m_player.update(dt, move, m_mouseWorld, {ArenaWidth, ArenaHeight});

    if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left))
    {
        if (m_player.canShoot())
        {
            if (m_player.shoot())
                fireBullet();
        }
        else if (!m_player.isReloading() && m_player.magazine() == 0 && m_autoReloadTimer <= 0.f)
        {
            tryReload();
            m_autoReloadTimer = 0.5f;
        }
    }

    updateWaves(dt);
    updateBullets(dt);
    updateZombies(dt);
    updatePickups(dt);

    std::erase_if(m_zombies, [](const Zombie& zombie) { return !zombie.alive(); });
    std::erase_if(m_bullets, [](const Bullet& bullet) { return !bullet.alive; });

    if (!m_player.isAlive())
    {
        m_finalWave = m_wave;
        m_effects.bloodBurst(m_player.position(), {0.f, 1.f}, 46);
        m_effects.bloodDecal(m_player.position(), 1.8f);
        m_effects.bloodDecal(m_player.position() + sf::Vector2f(18.f, 12.f), 1.2f);
        m_effects.addShake(1.f);
        m_effects.flash(sf::Color(130, 10, 10), 0.75f);
        m_assets.play("splat", 90.f, 0.75f);
        setState(State::GameOver);
    }
}

void Game::updateWaves(float dt)
{
    if (m_waveBreak > 0.f)
    {
        m_waveBreak -= dt;
        if (m_waveBreak <= 0.f)
            spawnWave();
        return;
    }

    if (m_zombiesToSpawn > 0)
    {
        m_spawnTimer -= dt;
        if (m_spawnTimer <= 0.f && static_cast<int>(m_zombies.size()) < maxAliveZombies())
        {
            spawnZombie(pickZombieType());
            --m_zombiesToSpawn;
            m_spawnTimer = std::max(0.14f, 0.8f - static_cast<float>(m_wave) * 0.045f);
        }
    }

    if (m_zombiesToSpawn == 0 && m_wave > 0 && !anyZombieAlive())
    {
        const int bonus = 60 + m_wave * 30;
        addScore(bonus);
        showBanner("第 " + std::to_string(m_wave) + " 波已清空   +" + std::to_string(bonus) + " 分", 2.6f);
        spawnPickup(PickupKind::Ammo,
                    m_player.position() + sf::Vector2f(util::randomFloat(-90.f, 90.f), util::randomFloat(-90.f, 90.f)));
        m_waveBreak = 4.f;
        m_assets.play("powerup", 55.f, 1.1f);
    }
}

void Game::spawnWave()
{
    ++m_wave;
    m_zombiesToSpawn = 4 + m_wave * 2;
    m_spawnTimer = 0.3f;
    showBanner(waveText(m_wave) + "来袭", 2.2f);
    m_assets.play("powerup", 60.f, 0.85f);
}

void Game::spawnZombie(ZombieType type)
{
    sf::Vector2f position;
    switch (util::randomInt(0, 3))
    {
    case 0:
        position = {util::randomFloat(40.f, ArenaWidth - 40.f), -60.f};
        break;
    case 1:
        position = {ArenaWidth + 60.f, util::randomFloat(40.f, ArenaHeight - 40.f)};
        break;
    case 2:
        position = {util::randomFloat(40.f, ArenaWidth - 40.f), ArenaHeight + 60.f};
        break;
    default:
        position = {-60.f, util::randomFloat(40.f, ArenaHeight - 40.f)};
        break;
    }

    m_zombies.emplace_back(type, position, zombieTexture(type), m_wave);
    m_effects.dust(position, 5);
}

ZombieType Game::pickZombieType() const
{
    const float roll = util::randomFloat(0.f, 1.f);
    if (m_wave >= 5 && roll < 0.14f)
        return ZombieType::Bloater;
    if (m_wave >= 2 && roll < 0.62f)
        return ZombieType::Crawler;
    return ZombieType::Chaser;
}

int Game::maxAliveZombies() const
{
    return std::min(16 + m_wave * 3, 48);
}

const sf::Texture& Game::zombieTexture(ZombieType type) const
{
    switch (type)
    {
    case ZombieType::Chaser:
        return m_assets.texture("chaser");
    case ZombieType::Crawler:
        return m_assets.texture("crawler");
    case ZombieType::Bloater:
        return m_assets.texture("bloater");
    }
    return m_assets.texture("chaser");
}

bool Game::anyZombieAlive() const
{
    return std::any_of(m_zombies.begin(), m_zombies.end(), [](const Zombie& zombie) { return zombie.alive(); });
}

void Game::fireBullet()
{
    const float spread = util::randomFloat(-2.f, 2.f);
    const sf::Vector2f direction = util::fromAngle(m_player.aimAngle() + spread);

    Bullet bullet;
    bullet.position = m_player.muzzlePosition() + direction * 12.f;
    bullet.velocity = direction * BulletSpeed;
    bullet.life = BulletLifetime;
    m_bullets.push_back(bullet);

    m_effects.muzzleFlash(m_player.muzzlePosition(), m_player.aimAngle());
    m_effects.addShake(0.055f);
    m_assets.play("shoot", 55.f, util::randomFloat(0.92f, 1.08f));
}

void Game::updateBullets(float dt)
{
    for (auto& bullet : m_bullets)
    {
        if (!bullet.alive)
            continue;

        bullet.position += bullet.velocity * dt;
        bullet.life -= dt;

        if (bullet.life <= 0.f || bullet.position.x < -80.f || bullet.position.x > ArenaWidth + 80.f ||
            bullet.position.y < -80.f || bullet.position.y > ArenaHeight + 80.f)
        {
            bullet.alive = false;
            continue;
        }

        for (auto& zombie : m_zombies)
        {
            if (!zombie.alive())
                continue;

            const float hitRadius = zombie.radius() + 4.f;
            if (util::lengthSq(zombie.position() - bullet.position) > hitRadius * hitRadius)
                continue;

            m_effects.sparks(bullet.position, util::angleDegrees(bullet.velocity), 4);
            const bool killed = zombie.takeDamage(BulletDamage, bullet.velocity);
            m_effects.bloodBurst(bullet.position, bullet.velocity, 10);
            m_effects.damageNumber(zombie.position() - sf::Vector2f(0.f, 12.f), BulletDamage,
                                   sf::Color(255, 232, 172));
            m_assets.play("hit", 34.f, util::randomFloat(0.9f, 1.15f));

            bullet.alive = false;
            if (killed)
                killZombie(zombie);
            break;
        }
    }
}

void Game::updateZombies(float dt)
{
    for (auto& zombie : m_zombies)
    {
        if (zombie.alive())
            zombie.update(dt, m_player.position());
    }

    // 僵尸之间简单分离，避免完全重叠
    const std::size_t count = m_zombies.size();
    for (std::size_t i = 0; i < count; ++i)
    {
        if (!m_zombies[i].alive())
            continue;

        for (std::size_t j = i + 1; j < count; ++j)
        {
            if (!m_zombies[j].alive())
                continue;

            const sf::Vector2f delta = m_zombies[j].position() - m_zombies[i].position();
            const float minDistance = m_zombies[i].radius() + m_zombies[j].radius();
            const float distanceSq = util::lengthSq(delta);
            if (distanceSq >= minDistance * minDistance || distanceSq <= 0.001f)
                continue;

            const float distance = std::sqrt(distanceSq);
            const sf::Vector2f push = util::normalized(delta) * ((minDistance - distance) * 0.5f);
            m_zombies[i].push(-push);
            m_zombies[j].push(push);
        }
    }

    for (auto& zombie : m_zombies)
    {
        if (!zombie.alive())
            continue;

        const float reach = zombie.radius() + m_player.radius() + 2.f;
        if (util::lengthSq(zombie.position() - m_player.position()) > reach * reach)
            continue;
        if (!zombie.attackReady())
            continue;

        zombie.resetAttack();
        if (m_player.damage(zombie.damage()))
        {
            m_effects.flash(sf::Color(150, 18, 18), 0.5f);
            m_effects.addShake(0.42f);
            m_effects.bloodBurst(m_player.position(), m_player.position() - zombie.position(), 8);
            m_assets.play("hit", 80.f, 0.72f);
        }
    }
}

void Game::updatePickups(float dt)
{
    auto it = m_pickups.begin();
    while (it != m_pickups.end())
    {
        it->life -= dt;
        it->bob += dt;

        if (it->life <= 0.f)
        {
            it = m_pickups.erase(it);
            continue;
        }

        if (util::lengthSq(it->position - m_player.position()) < 36.f * 36.f)
        {
            if (it->kind == PickupKind::Ammo)
            {
                m_player.addAmmo(18);
                m_effects.floatingText(it->position - sf::Vector2f(0.f, 18.f), "+18 弹药", theme::Ammo, 20);
                m_assets.play("pickup", 60.f, 1.f);
            }
            else
            {
                m_player.heal(25);
                m_effects.floatingText(it->position - sf::Vector2f(0.f, 18.f), "+25 生命", theme::Good, 20);
                m_assets.play("powerup", 60.f, 1.15f);
            }
            it = m_pickups.erase(it);
            continue;
        }

        ++it;
    }
}

void Game::killZombie(Zombie& zombie)
{
    const bool bloater = zombie.type() == ZombieType::Bloater;

    addScore(zombie.scoreValue());
    ++m_kills;

    m_effects.bloodBurst(zombie.position(), {0.f, 1.f}, bloater ? 28 : 14);
    m_effects.bloodDecal(zombie.position(), bloater ? 1.6f : 1.f);
    m_effects.addShake(bloater ? 0.45f : 0.12f);
    m_assets.play("splat", bloater ? 75.f : 48.f, util::randomFloat(0.9f, 1.1f));

    dropLoot(zombie.position());

    if (bloater)
        bloaterExplosion(zombie.position());
}

void Game::bloaterExplosion(sf::Vector2f position)
{
    constexpr float radius = 118.f;

    m_effects.bloodBurst(position, {0.f, 1.f}, 32);
    for (int i = 0; i < 3; ++i)
        m_effects.bloodDecal(position + sf::Vector2f(util::randomFloat(-28.f, 28.f), util::randomFloat(-28.f, 28.f)),
                             1.4f);
    m_effects.dust(position, 16);
    m_effects.addShake(0.65f);

    for (auto& other : m_zombies)
    {
        if (!other.alive())
            continue;

        const sf::Vector2f delta = other.position() - position;
        const float distance = util::length(delta);
        if (distance < radius && distance > 0.01f)
            other.push(util::normalized(delta) * ((radius - distance) * 0.6f));
    }

    if (util::distance(m_player.position(), position) < radius && m_player.damage(20))
    {
        m_effects.flash(sf::Color(160, 30, 20), 0.6f);
        m_effects.addShake(0.5f);
        m_assets.play("hit", 85.f, 0.65f);
    }
}

void Game::dropLoot(sf::Vector2f position)
{
    const float roll = util::randomFloat(0.f, 1.f);
    if (roll < 0.10f)
        spawnPickup(PickupKind::Ammo, position);
    else if (roll < 0.17f)
        spawnPickup(PickupKind::Health, position);
}

void Game::spawnPickup(PickupKind kind, sf::Vector2f position)
{
    Pickup pickup;
    pickup.kind = kind;
    pickup.position = util::clampToRect(position, 40.f, {ArenaWidth, ArenaHeight});
    pickup.life = 22.f;
    pickup.bob = util::randomFloat(0.f, 6.28f);
    m_pickups.push_back(pickup);
}

void Game::addScore(int points)
{
    m_score += points;
}

void Game::showBanner(const std::string& text, float duration)
{
    m_bannerText = text;
    m_bannerTimer = duration;
    m_bannerDuration = duration;
}

void Game::tryReload()
{
    if (m_player.startReload())
        m_assets.play("reload", 65.f);
    else
        m_assets.play("reload_failed", 50.f);
}

std::vector<Game::Button> Game::menuButtons() const
{
    return {
        Button{sf::FloatRect({490.f, 382.f}, {300.f, 58.f}), "开始游戏", 0, true},
        Button{sf::FloatRect({490.f, 458.f}, {300.f, 58.f}), "退出游戏", 1, false},
    };
}

std::vector<Game::Button> Game::pauseButtons() const
{
    return {
        Button{sf::FloatRect({490.f, 300.f}, {300.f, 58.f}), "继续游戏", 0, true},
        Button{sf::FloatRect({490.f, 376.f}, {300.f, 58.f}), "重新开始", 1, false},
        Button{sf::FloatRect({490.f, 452.f}, {300.f, 58.f}), "返回主菜单", 2, false},
    };
}

std::vector<Game::Button> Game::gameOverButtons() const
{
    return {
        Button{sf::FloatRect({490.f, 452.f}, {300.f, 58.f}), "重新开始", 0, true},
        Button{sf::FloatRect({490.f, 528.f}, {300.f, 58.f}), "返回主菜单", 1, false},
    };
}

void Game::render()
{
    m_window.clear(sf::Color(8, 9, 10));

    if (m_state == State::MainMenu)
    {
        m_window.setView(m_view);
        drawMainMenu();
    }
    else
    {
        m_shakeView = m_view;
        if (m_state == State::Playing)
            m_shakeView.move(m_effects.shakeOffset());
        m_window.setView(m_shakeView);
        drawWorld();
        m_window.setView(m_view);
        drawHud();

        if (m_state == State::Paused)
            drawPauseOverlay();
        else if (m_state == State::GameOver)
            drawGameOverOverlay();
    }

    m_window.display();
}

void Game::drawWorld()
{
    sf::RenderStates floorStates;
    floorStates.texture = &m_floorTexture;
    m_window.draw(m_floor, floorStates);
    m_effects.drawDecals(m_window);

    for (const auto& pickup : m_pickups)
    {
        const bool isAmmo = pickup.kind == PickupKind::Ammo;
        const sf::Texture& texture = isAmmo ? m_ammoTexture : m_healthTexture;
        const sf::Vector2u size = texture.getSize();

        sf::CircleShape glow(26.f);
        glow.setOrigin({26.f, 26.f});
        glow.setPosition(pickup.position + sf::Vector2f(0.f, std::sin(pickup.bob * 3.2f) * 4.f));
        glow.setFillColor(isAmmo ? sf::Color(220, 170, 60, 26) : sf::Color(110, 190, 100, 26));
        m_window.draw(glow);

        sf::Sprite sprite(texture);
        sprite.setOrigin({size.x / 2.f, size.y / 2.f});
        sprite.setPosition(pickup.position + sf::Vector2f(0.f, std::sin(pickup.bob * 3.2f) * 4.f));
        sprite.setScale({0.82f, 0.82f});

        if (pickup.life < 4.f)
        {
            const auto alpha = static_cast<std::uint8_t>(120.f + 135.f * std::abs(std::sin(pickup.life * 7.f)));
            sprite.setColor(sf::Color(255, 255, 255, alpha));
        }
        m_window.draw(sprite);
    }

    sf::RenderStates additive;
    additive.blendMode = sf::BlendAdd;

    for (const auto& bullet : m_bullets)
    {
        const float angle = util::angleDegrees(bullet.velocity);

        sf::RectangleShape glow({30.f, 8.f});
        glow.setOrigin({15.f, 4.f});
        glow.setPosition(bullet.position);
        glow.setRotation(sf::degrees(angle));
        glow.setFillColor(sf::Color(255, 150, 60, 70));
        m_window.draw(glow, additive);

        sf::RectangleShape core({20.f, 3.f});
        core.setOrigin({10.f, 1.5f});
        core.setPosition(bullet.position);
        core.setRotation(sf::degrees(angle));
        core.setFillColor(sf::Color(255, 242, 205, 235));
        m_window.draw(core);
    }

    std::vector<const Zombie*> sortedZombies;
    sortedZombies.reserve(m_zombies.size());
    for (const auto& zombie : m_zombies)
    {
        if (zombie.alive())
            sortedZombies.push_back(&zombie);
    }
    std::sort(sortedZombies.begin(), sortedZombies.end(), [](const Zombie* a, const Zombie* b)
              { return a->position().y < b->position().y; });

    for (const Zombie* zombie : sortedZombies)
        zombie->draw(m_window);

    m_player.draw(m_window);
    m_effects.drawParticles(m_window);
    m_effects.drawFloatingTexts(m_window);

    if (m_vignette)
        m_window.draw(*m_vignette);
}

void Game::drawHud()
{
    m_effects.drawOverlay(m_window);

    const float healthRatio = static_cast<float>(m_player.health()) / static_cast<float>(m_player.maxHealth());

    // 低血量红屏脉冲
    if (healthRatio > 0.f && healthRatio < 0.35f)
    {
        const auto alpha = static_cast<std::uint8_t>(16.f + 20.f * (0.5f + 0.5f * std::sin(m_elapsed * 5.2f)));
        sf::RectangleShape overlay({ArenaWidth, ArenaHeight});
        overlay.setFillColor(sf::Color(130, 8, 8, alpha));
        m_window.draw(overlay);
    }

    // 生命面板
    drawPanel(sf::FloatRect({24.f, 20.f}, {320.f, 94.f}));
    drawLeftText(m_assets.uiFont(), "生命", 18, theme::TextDim, {42.f, 40.f});
    sf::RectangleShape healthBack({280.f, 16.f});
    healthBack.setPosition({42.f, 56.f});
    healthBack.setFillColor(sf::Color(42, 14, 12));
    healthBack.setOutlineThickness(1.f);
    healthBack.setOutlineColor(sf::Color(96, 52, 44));
    m_window.draw(healthBack);

    sf::RectangleShape healthFill({280.f * util::clampf(healthRatio, 0.f, 1.f), 16.f});
    healthFill.setPosition({42.f, 56.f});
    healthFill.setFillColor(healthRatio < 0.3f ? sf::Color(214, 60, 40) : theme::Health);
    m_window.draw(healthFill);
    drawLeftText(m_assets.uiFont(), std::to_string(m_player.health()) + " / " +
                                         std::to_string(m_player.maxHealth()),
                 15, theme::Text, {42.f, 90.f});

    // 弹药面板
    drawPanel(sf::FloatRect({24.f, 606.f}, {320.f, 96.f}));
    const sf::Vector2u ammoIconSize = m_ammoTexture.getSize();
    sf::Sprite ammoIcon(m_ammoTexture);
    ammoIcon.setOrigin({ammoIconSize.x / 2.f, ammoIconSize.y / 2.f});
    ammoIcon.setPosition({62.f, 654.f});
    ammoIcon.setScale({0.72f, 0.72f});
    m_window.draw(ammoIcon);

    drawLeftText(m_assets.uiFont(), "弹药", 16, theme::TextDim, {96.f, 628.f});
    drawLeftText(m_assets.titleFont(),
                 std::to_string(m_player.magazine()) + " / " + std::to_string(m_player.reserve()),
                 30, theme::Ammo, {96.f, 658.f});

    if (m_player.isReloading())
    {
        sf::RectangleShape back({280.f, 7.f});
        back.setPosition({42.f, 684.f});
        back.setFillColor(sf::Color(38, 30, 16));
        m_window.draw(back);
        sf::RectangleShape fill({280.f * m_player.reloadProgress(), 7.f});
        fill.setPosition({42.f, 684.f});
        fill.setFillColor(theme::Ammo);
        m_window.draw(fill);
        drawText(m_assets.uiFont(), "换弹中", 13, theme::TextDim, {182.f, 674.f});
    }
    else
    {
        drawLeftText(m_assets.uiFont(), "按 R 换弹", 14, theme::TextDim, {42.f, 682.f});
    }

    // 波次 / 分数面板
    drawPanel(sf::FloatRect({936.f, 20.f}, {320.f, 104.f}));
    drawLeftText(m_assets.uiFont(), waveText(m_wave), 24, theme::AccentBright, {958.f, 44.f});
    drawLeftText(m_assets.uiFont(), "分数 " + std::to_string(m_score), 19, theme::Text, {958.f, 78.f});
    drawLeftText(m_assets.uiFont(), "击杀 " + std::to_string(m_kills), 16, theme::TextDim, {958.f, 104.f});

    const int remaining = m_zombiesToSpawn + static_cast<int>(std::count_if(
                                                          m_zombies.begin(), m_zombies.end(),
                                                          [](const Zombie& zombie) { return zombie.alive(); }));
    drawLeftText(m_assets.uiFont(), "剩余 " + std::to_string(remaining), 16, theme::TextDim, {1124.f, 44.f});

    // 波次间隔倒计时
    if (m_state == State::Playing && m_waveBreak > 0.f && m_wave > 0)
    {
        drawText(m_assets.uiFont(), "下一波 " + std::to_string(static_cast<int>(std::ceil(m_waveBreak))),
                 24, theme::Text, {ArenaWidth / 2.f, 46.f}, 2.f);
    }

    // 横幅
    if (m_bannerTimer > 0.f && !m_bannerText.empty())
    {
        const float elapsed = m_bannerDuration - m_bannerTimer;
        const float alpha = util::clampf(std::min(elapsed * 6.f, m_bannerTimer * 2.f), 0.f, 1.f);
        sf::Color color = theme::AccentBright;
        color.a = static_cast<std::uint8_t>(255.f * alpha);
        drawText(m_assets.uiFont(), m_bannerText, 42, color, {ArenaWidth / 2.f, 170.f}, 3.f);
    }

    // 操作提示
    drawText(m_assets.uiFont(), "WASD 移动   ·   左键射击   ·   R 换弹   ·   ESC 暂停   ·   M 静音",
             15, sf::Color(190, 184, 168, 170), {ArenaWidth / 2.f, 698.f});

    if (m_assets.isMuted())
        drawText(m_assets.uiFont(), "已静音", 15, theme::TextDim, {ArenaWidth - 60.f, 694.f});

    if (m_state == State::Playing)
    {
        m_crosshair.setPosition(m_mouseWorld);
        // 深色描边垫底，避免准星在浅色僵尸身上看不清
        m_crosshair.setScale({1.04f, 1.04f});
        m_crosshair.setColor(sf::Color(0, 0, 0, 120));
        m_window.draw(m_crosshair);
        m_crosshair.setScale({0.9f, 0.9f});
        m_crosshair.setColor(sf::Color(255, 255, 255, 225));
        m_window.draw(m_crosshair);
    }
}

void Game::drawMainMenu()
{
    m_window.draw(m_menuBackground);

    sf::RectangleShape dark({ArenaWidth, ArenaHeight});
    dark.setFillColor(sf::Color(6, 7, 9, 128));
    m_window.draw(dark);

    // 标题投影
    drawText(m_assets.titleFont(), "ZOMBIE SHOOTER", 104, sf::Color(0, 0, 0, 210), {646.f, 216.f});
    const auto pulse = static_cast<std::uint8_t>(212.f + 34.f * std::sin(m_menuTime * 2.1f));
    drawText(m_assets.titleFont(), "ZOMBIE SHOOTER", 104, sf::Color(theme::AccentBright.r, theme::AccentBright.g,
                                                                     theme::AccentBright.b, pulse),
             {640.f, 210.f});

    drawText(m_assets.uiFont(), "尸 潮 围 城", 30, theme::Text, {640.f, 300.f});

    sf::RectangleShape line({420.f, 2.f});
    line.setPosition({430.f, 334.f});
    line.setFillColor(sf::Color(196, 44, 38, 150));
    m_window.draw(line);

    drawText(m_assets.uiFont(), "在无尽尸潮中活下去", 18, theme::TextDim, {640.f, 624.f});

    for (const auto& button : menuButtons())
        drawButton(button, button.bounds.contains(m_mouseUi));

    drawText(m_assets.uiFont(), "WASD 移动    鼠标瞄准 / 左键射击    R 换弹    ESC 暂停    M 静音",
             17, sf::Color(200, 192, 176, 190), {640.f, 572.f});
}

void Game::drawPauseOverlay()
{
    sf::RectangleShape overlay({ArenaWidth, ArenaHeight});
    overlay.setFillColor(sf::Color(5, 6, 8, 176));
    m_window.draw(overlay);

    drawText(m_assets.uiFont(), "游戏暂停", 54, theme::Text, {640.f, 186.f}, 3.f);
    drawText(m_assets.uiFont(), "按 ESC 继续游戏", 19, theme::TextDim, {640.f, 236.f});

    for (const auto& button : pauseButtons())
        drawButton(button, button.bounds.contains(m_mouseUi));
}

void Game::drawGameOverOverlay()
{
    sf::RectangleShape overlay({ArenaWidth, ArenaHeight});
    overlay.setFillColor(sf::Color(8, 4, 4, 196));
    m_window.draw(overlay);

    drawText(m_assets.uiFont(), "你已阵亡", 72, theme::AccentBright, {640.f, 170.f}, 3.f);
    drawText(m_assets.uiFont(), "存活到第 " + std::to_string(m_finalWave) + " 波", 30, theme::Text,
             {640.f, 258.f});

    drawText(m_assets.uiFont(), "得分", 18, theme::TextDim, {640.f, 314.f});
    drawText(m_assets.titleFont(), std::to_string(m_score), 58, theme::Ammo, {640.f, 362.f});
    drawText(m_assets.uiFont(), "击杀 " + std::to_string(m_kills), 20, theme::TextDim, {640.f, 404.f});

    for (const auto& button : gameOverButtons())
        drawButton(button, button.bounds.contains(m_mouseUi));
}

void Game::drawButton(const Button& button, bool hovered)
{
    sf::RectangleShape rectangle(button.bounds.size);
    rectangle.setPosition(button.bounds.position);

    sf::Color fill = button.primary ? sf::Color(88, 24, 20, 225) : sf::Color(18, 18, 19, 215);
    if (hovered)
        fill = sf::Color(178, 50, 40, 242);

    rectangle.setFillColor(fill);
    rectangle.setOutlineThickness(2.f);
    rectangle.setOutlineColor(hovered ? sf::Color(242, 186, 128) : theme::PanelBorder);
    m_window.draw(rectangle);

    drawText(m_assets.uiFont(), button.label, 25, hovered ? sf::Color::White : theme::Text,
             button.bounds.position + button.bounds.size / 2.f);
}

void Game::drawPanel(const sf::FloatRect& rect)
{
    sf::RectangleShape shape(rect.size);
    shape.setPosition(rect.position);
    shape.setFillColor(theme::Panel);
    shape.setOutlineThickness(1.5f);
    shape.setOutlineColor(theme::PanelBorder);
    m_window.draw(shape);
}

void Game::drawText(const sf::Font& font, const std::string& text, unsigned size, sf::Color color,
                    sf::Vector2f center, float outline)
{
    sf::Text& sfText = acquireText(font, text, size, outline, false);
    sfText.setFillColor(color);
    sfText.setPosition(center);
    m_window.draw(sfText);
}

void Game::drawLeftText(const sf::Font& font, const std::string& text, unsigned size, sf::Color color,
                        sf::Vector2f position, float outline)
{
    sf::Text& sfText = acquireText(font, text, size, outline, true);
    sfText.setFillColor(color);
    sfText.setPosition(position);
    m_window.draw(sfText);
}

sf::Text& Game::acquireText(const sf::Font& font, const std::string& content, unsigned size, float outline,
                            bool leftAligned)
{
    const std::string key = std::to_string(reinterpret_cast<std::uintptr_t>(&font)) + "|" +
                            std::to_string(size) + "|" + std::to_string(static_cast<int>(outline * 10.f)) +
                            (leftAligned ? "L" : "C") + "|" + content;

    if (const auto it = m_textCache.find(key); it != m_textCache.end())
        return *it->second;

    if (m_textCache.size() > 1024)
        m_textCache.clear();

    auto text = std::make_unique<sf::Text>(font, util::toSf(content), size);
    if (outline > 0.f)
    {
        text->setOutlineThickness(outline);
        text->setOutlineColor(sf::Color(0, 0, 0, 220));
    }

    const sf::FloatRect bounds = text->getLocalBounds();
    text->setOrigin(leftAligned ? sf::Vector2f{bounds.position.x, bounds.position.y + bounds.size.y / 2.f}
                                : bounds.position + bounds.size / 2.f);

    return *m_textCache.emplace(key, std::move(text)).first->second;
}
