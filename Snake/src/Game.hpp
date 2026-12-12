#pragma once

#include "Config.hpp"
#include "Snake.hpp"
#include "SoundBank.hpp"

#include <SFML/Graphics.hpp>

#include <array>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <random>
#include <string>
#include <string_view>
#include <vector>

class Game
{
public:
    Game(std::filesystem::path executableDirectory, bool headless);
    ~Game() = default;

    void run();
    bool renderScreenshot(const std::filesystem::path& output, bool gameplayScene);

private:
    enum class State
    {
        Menu,
        Playing,
        Paused,
        GameOver
    };

    enum class Mode
    {
        Walls,
        Wrap
    };

    enum class Difficulty
    {
        Chill,
        Classic,
        Insane
    };

    enum class Align
    {
        Left,
        Center,
        Right
    };

    struct BonusFood
    {
        Cell  cell;
        float timeLeft{};
        float lifetime{};
    };

    struct Particle
    {
        sf::Vector2f position;
        sf::Vector2f velocity;
        float        life{};
        float        maxLife{};
        float        radius{};
        float        gravity{};
        sf::Color    color;
    };

    struct FloatingText
    {
        std::string  text;
        sf::Vector2f position;
        sf::Color    color;
        float        age{};
        float        life{};
        unsigned int size{};
    };

    struct Star
    {
        sf::Vector2f position;
        float        radius{};
        float        phase{};
        float        speed{};
    };

    // Window / lifecycle -------------------------------------------------
    void createWindow();
    void updateView();
    void toggleFullscreen();
    void handleEvents();
    void handleKey(sf::Keyboard::Key key);
    void handleClick(sf::Vector2f position);
    void updateMousePosition(sf::Vector2i pixelPosition);

    // Simulation ---------------------------------------------------------
    void startGame();
    void restartGame();
    void toMenu();
    void pauseGame();
    void resumeGame();
    void update(float deltaSeconds);
    void updatePlaying(float deltaSeconds);
    void tick();
    void die(std::string reason);
    void winGame();

    [[nodiscard]] Cell randomFreeCell();
    [[nodiscard]] bool isFree(Cell cell) const;
    [[nodiscard]] bool inBounds(Cell cell) const;
    [[nodiscard]] Cell wrapped(Cell cell) const;
    void               spawnFood();
    void               spawnBonus();
    void               eatFood();
    void               eatBonus();

    [[nodiscard]] float currentStepInterval() const;
    [[nodiscard]] float currentSpeedMultiplier() const;
    [[nodiscard]] int   pointsForFish() const;
    [[nodiscard]] const char* modeLabel() const;
    [[nodiscard]] const char* difficultyLabel() const;
    [[nodiscard]] float difficultyMultiplier() const;

    // Persistence --------------------------------------------------------
    void loadHighScore();
    void saveHighScore() const;

    // Assets -------------------------------------------------------------
    [[nodiscard]] std::filesystem::path findAsset(std::string_view relativePath) const;
    void                                loadFonts();

    // Rendering ----------------------------------------------------------
    void render(sf::RenderTarget& target);
    void drawBackground(sf::RenderTarget& target);
    void drawHeader(sf::RenderTarget& target);
    void drawBoard(sf::RenderTarget& target);
    void drawFood(sf::RenderTarget& target);
    void drawSnake(sf::RenderTarget& target);
    void drawParticles(sf::RenderTarget& target);
    void drawFloatingTexts(sf::RenderTarget& target);
    void drawHud(sf::RenderTarget& target);
    void drawMenu(sf::RenderTarget& target);
    void drawPause(sf::RenderTarget& target);
    void drawGameOver(sf::RenderTarget& target);
    void drawFooter(sf::RenderTarget& target);
    void drawScanlines(sf::RenderTarget& target);

    void drawText(sf::RenderTarget&        target,
                  const sf::Font&          font,
                  std::string_view         text,
                  unsigned int             size,
                  sf::Vector2f             position,
                  sf::Color                color,
                  Align                    align             = Align::Left,
                  float                    letterSpacing     = 1.f,
                  std::uint32_t            style             = sf::Text::Regular,
                  float                    outlineThickness = 0.f) const;
    void drawGlowText(sf::RenderTarget& target,
                      const sf::Font&   font,
                      std::string_view  text,
                      unsigned int      size,
                      sf::Vector2f      position,
                      sf::Color         color,
                      Align             align         = Align::Left,
                      float             letterSpacing = 1.f) const;
    void drawPanel(sf::RenderTarget&       target,
                   const sf::FloatRect&     rect,
                   float                    radius,
                   sf::Color                fill,
                   sf::Color                outline,
                   float                    outlineThickness = 1.f,
                   sf::Color                glow             = sf::Color::Transparent) const;
    void drawKeyCap(sf::RenderTarget& target, sf::Vector2f position, float width, std::string_view label) const;
    void drawChevron(sf::RenderTarget& target, sf::Vector2f center, float size, bool pointsRight, sf::Color color) const;
    void drawFishIcon(sf::RenderTarget& target,
                      sf::Vector2f      center,
                      float             scale,
                      sf::Color         color,
                      float             phase,
                      bool              golden) const;
    void drawSoundIcon(sf::RenderTarget& target, sf::Vector2f center, bool muted, sf::Color color) const;

    static sf::ConvexShape roundedRect(const sf::FloatRect& rect, float radius);

    [[nodiscard]] sf::Vector2f cellCenter(Cell cell) const;
    [[nodiscard]] sf::Vector2f boardPosition(float x, float y) const;
    [[nodiscard]] std::string  paddedScore(int score) const;
    [[nodiscard]] std::string  formatFloat(float value, int decimals) const;

    void emitBurst(sf::Vector2f position, sf::Color color, int count, float speed, float size, float life);
    void addFloatingText(std::string text, sf::Vector2f position, sf::Color color, unsigned int size = 24);
    void addShake(float amount);
    void buildStars();
    void setupDemoScene();

    // Data ---------------------------------------------------------------
    std::filesystem::path executableDirectory_;
    bool                  headless_ = false;

    sf::RenderWindow window_;
    sf::View         view_;
    sf::Clock        frameClock_;

    sf::Font displayFont_;
    sf::Font uiFont_;
    sf::Font uiBoldFont_;
    sf::Font cjkFont_;

    SoundBank sound_;

    Snake snake_;
    State state_ = State::Menu;
    Mode  mode_  = Mode::Walls;
    Difficulty difficulty_ = Difficulty::Classic;

    Cell                food_{};
    std::optional<BonusFood> bonus_;

    std::vector<Particle>      particles_;
    std::vector<FloatingText>  floatingTexts_;
    std::vector<Star>          stars_;

    std::mt19937 rng_;

    int   score_ = 0;
    int   highScore_ = 0;
    int   combo_ = 1;
    int   maxCombo_ = 1;
    int   foodsEaten_ = 0;
    float comboTimer_ = 0.f;
    float time_ = 0.f;
    float stepAccumulator_ = 0.f;
    float deathTimer_ = 0.f;
    float flash_ = 0.f;
    float shake_ = 0.f;
    sf::Vector2f shakeOffset_{0.f, 0.f};

    bool        newRecord_ = false;
    bool        won_ = false;
    bool        fullscreen_ = false;
    std::string deathReason_ = "YOU HIT THE WALL";

    int menuSelection_ = 0;
    sf::Vector2f mousePosition_{-1000.f, -1000.f};
};
