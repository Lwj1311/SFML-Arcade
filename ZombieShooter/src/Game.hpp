#pragma once

#include <SFML/Graphics.hpp>

#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "AssetManager.hpp"
#include "Effects.hpp"
#include "Player.hpp"
#include "Zombie.hpp"

class Game
{
public:
    Game();
    int run();

private:
    enum class State
    {
        MainMenu,
        Playing,
        Paused,
        GameOver,
    };

    enum class PickupKind
    {
        Ammo,
        Health,
    };

    struct Bullet
    {
        sf::Vector2f position;
        sf::Vector2f velocity;
        float life = 0.9f;
        bool alive = true;
    };

    struct Pickup
    {
        PickupKind kind;
        sf::Vector2f position;
        float life = 22.f;
        float bob = 0.f;
    };

    struct Button
    {
        sf::FloatRect bounds;
        std::string label;
        int action = 0;
        bool primary = false;
    };

    void processEvents();
    void handleEvent(const sf::Event& event);
    void handleClick();
    void update(float dt);
    void updatePlaying(float dt);
    void updateWaves(float dt);
    void updateBullets(float dt);
    void updateZombies(float dt);
    void updatePickups(float dt);
    void render();

    void startNewGame();
    void returnToMenu();
    void setState(State state);
    void spawnWave();
    void spawnZombie(ZombieType type);
    void spawnPickup(PickupKind kind, sf::Vector2f position);
    void fireBullet();
    void killZombie(Zombie& zombie);
    void bloaterExplosion(sf::Vector2f position);
    void dropLoot(sf::Vector2f position);
    void addScore(int points);
    void showBanner(const std::string& text, float duration = 2.2f);
    void tryReload();
    ZombieType pickZombieType() const;
    int maxAliveZombies() const;
    const sf::Texture& zombieTexture(ZombieType type) const;
    bool anyZombieAlive() const;

    std::vector<Button> menuButtons() const;
    std::vector<Button> pauseButtons() const;
    std::vector<Button> gameOverButtons() const;

    void buildFloor();
    void buildVignette();
    void drawWorld();
    void drawHud();
    void drawMainMenu();
    void drawPauseOverlay();
    void drawGameOverOverlay();
    void drawButton(const Button& button, bool hovered);
    void drawPanel(const sf::FloatRect& rect);
    void drawText(const sf::Font& font, const std::string& text, unsigned size, sf::Color color,
                  sf::Vector2f center, float outline = 0.f);
    void drawLeftText(const sf::Font& font, const std::string& text, unsigned size, sf::Color color,
                      sf::Vector2f position, float outline = 0.f);
    // SFML 3 的文本整形开销很大，按内容缓存，避免每帧重建
    sf::Text& acquireText(const sf::Font& font, const std::string& content, unsigned size, float outline,
                          bool leftAligned);

    sf::RenderWindow m_window;
    sf::View m_view;
    sf::View m_shakeView;

    AssetManager m_assets;
    Effects m_effects;
    Player m_player;

    const sf::Texture& m_floorTexture;
    sf::VertexArray m_floor;
    sf::Sprite m_menuBackground;
    sf::Sprite m_crosshair;
    const sf::Texture& m_healthTexture;
    const sf::Texture& m_ammoTexture;

    sf::Texture m_vignetteTexture;
    std::unique_ptr<sf::Sprite> m_vignette;

    State m_state = State::MainMenu;

    std::vector<Zombie> m_zombies;
    std::vector<Bullet> m_bullets;
    std::vector<Pickup> m_pickups;
    std::unordered_map<std::string, std::unique_ptr<sf::Text>> m_textCache;

    sf::Vector2f m_mouseWorld{};
    sf::Vector2f m_mouseUi{};

    int m_wave = 0;
    int m_zombiesToSpawn = 0;
    float m_spawnTimer = 0.f;
    float m_waveBreak = 0.f;
    int m_score = 0;
    int m_kills = 0;
    int m_finalWave = 0;

    std::string m_bannerText;
    float m_bannerTimer = 0.f;
    float m_bannerDuration = 2.2f;

    float m_menuTime = 0.f;
    float m_elapsed = 0.f;
    float m_autoReloadTimer = 0.f;
};
