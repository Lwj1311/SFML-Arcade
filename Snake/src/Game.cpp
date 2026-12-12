#include "Game.hpp"

#include <SFML/Graphics/RenderTexture.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <initializer_list>
#include <numbers>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>

namespace
{
constexpr float kPi = std::numbers::pi_v<float>;

[[nodiscard]] float clamp01(float value)
{
    return std::clamp(value, 0.f, 1.f);
}

[[nodiscard]] sf::Vector2f operator+(sf::Vector2f a, sf::Vector2f b)
{
    return {a.x + b.x, a.y + b.y};
}

[[nodiscard]] sf::Vector2f operator-(sf::Vector2f a, sf::Vector2f b)
{
    return {a.x - b.x, a.y - b.y};
}

[[nodiscard]] sf::Vector2f operator*(sf::Vector2f a, float scalar)
{
    return {a.x * scalar, a.y * scalar};
}

[[nodiscard]] float length(sf::Vector2f value)
{
    return std::sqrt(value.x * value.x + value.y * value.y);
}

void drawThickLine(sf::RenderTarget& target,
                   sf::Vector2f      start,
                   sf::Vector2f      end,
                   float             thickness,
                   sf::Color         color)
{
    const sf::Vector2f delta = end - start;
    const float        distance = length(delta);
    if (distance < 0.01f)
        return;

    sf::RectangleShape line({distance, thickness});
    line.setOrigin({0.f, thickness * 0.5f});
    line.setPosition(start);
    line.setRotation(sf::radians(std::atan2(delta.y, delta.x)));
    line.setFillColor(color);
    target.draw(line);
}
} // namespace

Game::Game(std::filesystem::path executableDirectory, bool headless)
    : executableDirectory_(std::move(executableDirectory)),
      headless_(headless),
      sound_(!headless)
{
    rng_.seed(std::random_device{}());
    buildStars();
    loadFonts();
    loadHighScore();

    setupDemoScene();
}

void Game::run()
{
    createWindow();
    frameClock_.restart();

    while (window_.isOpen())
    {
        const float deltaSeconds = std::min(frameClock_.restart().asSeconds(), 0.05f);
        time_ += deltaSeconds;

        handleEvents();
        update(deltaSeconds);

        window_.clear(cfg::kBg);
        render(window_);
        window_.display();
    }
}

void Game::createWindow()
{
    if (headless_)
        return;

    sf::ContextSettings settings;
    settings.antiAliasingLevel = 8;

    window_.create(sf::VideoMode(sf::Vector2u{cfg::kWindowWidth, cfg::kWindowHeight}),
                   "NEON SNAKE  //  SFML 3.1",
                   sf::Style::Default,
                   sf::State::Windowed,
                   settings);
    window_.setVerticalSyncEnabled(true);
    window_.setKeyRepeatEnabled(false);
    updateView();
}

void Game::updateView()
{
    if (headless_ || !window_.isOpen())
        return;

    const sf::Vector2u size = window_.getSize();
    if (size.x == 0 || size.y == 0)
        return;

    const float windowRatio = static_cast<float>(size.x) / static_cast<float>(size.y);
    const float viewRatio   = static_cast<float>(cfg::kWindowWidth) / static_cast<float>(cfg::kWindowHeight);

    sf::FloatRect viewport({0.f, 0.f}, {1.f, 1.f});
    if (windowRatio > viewRatio)
    {
        viewport.size.x     = viewRatio / windowRatio;
        viewport.position.x = (1.f - viewport.size.x) * 0.5f;
    }
    else
    {
        viewport.size.y     = windowRatio / viewRatio;
        viewport.position.y = (1.f - viewport.size.y) * 0.5f;
    }

    view_ = sf::View(sf::FloatRect({0.f, 0.f},
                                   {static_cast<float>(cfg::kWindowWidth), static_cast<float>(cfg::kWindowHeight)}));
    view_.setViewport(viewport);
    window_.setView(view_);
}

void Game::toggleFullscreen()
{
    if (headless_)
        return;

    fullscreen_ = !fullscreen_;

    sf::ContextSettings settings;
    settings.antiAliasingLevel = 8;

    const sf::VideoMode mode = fullscreen_ ? sf::VideoMode::getDesktopMode()
                                           : sf::VideoMode(sf::Vector2u{cfg::kWindowWidth, cfg::kWindowHeight});
    window_.create(mode,
                   "NEON SNAKE  //  SFML 3.1",
                   sf::Style::Default,
                   fullscreen_ ? sf::State::Fullscreen : sf::State::Windowed,
                   settings);
    window_.setVerticalSyncEnabled(true);
    window_.setKeyRepeatEnabled(false);
    updateView();
}

void Game::handleEvents()
{
    while (const std::optional event = window_.pollEvent())
    {
        if (event->is<sf::Event::Closed>())
        {
            window_.close();
        }
        else if (const auto* resized = event->getIf<sf::Event::Resized>())
        {
            (void)resized;
            updateView();
        }
        else if (const auto* key = event->getIf<sf::Event::KeyPressed>())
        {
            handleKey(key->code);
        }
        else if (const auto* mouse = event->getIf<sf::Event::MouseMoved>())
        {
            updateMousePosition(mouse->position);
        }
        else if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>())
        {
            if (mouse->button == sf::Mouse::Button::Left)
            {
                updateMousePosition(mouse->position);
                handleClick(mousePosition_);
            }
        }
        else if (const auto* focus = event->getIf<sf::Event::FocusLost>())
        {
            (void)focus;
            if (state_ == State::Playing)
                pauseGame();
        }
    }
}

void Game::updateMousePosition(sf::Vector2i pixelPosition)
{
    mousePosition_ = window_.mapPixelToCoords(pixelPosition, view_);
}

void Game::handleKey(sf::Keyboard::Key key)
{
    if (key == sf::Keyboard::Key::M)
    {
        sound_.toggleMute();
        if (!sound_.muted())
            sound_.playClick();
        return;
    }

    if (key == sf::Keyboard::Key::F11)
    {
        toggleFullscreen();
        return;
    }

    if (key == sf::Keyboard::Key::Escape)
    {
        if (state_ == State::Playing)
            pauseGame();
        else if (state_ == State::Paused || state_ == State::GameOver)
            toMenu();
        else
            window_.close();
        return;
    }

    switch (state_)
    {
        case State::Menu:
        {
            if (key == sf::Keyboard::Key::Up || key == sf::Keyboard::Key::W)
            {
                menuSelection_ = (menuSelection_ + 2) % 3;
                sound_.playClick();
            }
            else if (key == sf::Keyboard::Key::Down || key == sf::Keyboard::Key::S)
            {
                menuSelection_ = (menuSelection_ + 1) % 3;
                sound_.playClick();
            }
            else if (key == sf::Keyboard::Key::Left || key == sf::Keyboard::Key::A)
            {
                if (menuSelection_ == 1)
                    mode_ = (mode_ == Mode::Walls) ? Mode::Wrap : Mode::Walls;
                else if (menuSelection_ == 2)
                {
                    difficulty_ = static_cast<Difficulty>((static_cast<int>(difficulty_) + 2) % 3);
                }
                sound_.playClick();
            }
            else if (key == sf::Keyboard::Key::Right || key == sf::Keyboard::Key::D)
            {
                if (menuSelection_ == 1)
                    mode_ = (mode_ == Mode::Walls) ? Mode::Wrap : Mode::Walls;
                else if (menuSelection_ == 2)
                {
                    difficulty_ = static_cast<Difficulty>((static_cast<int>(difficulty_) + 1) % 3);
                }
                sound_.playClick();
            }
            else if (key == sf::Keyboard::Key::Enter || key == sf::Keyboard::Key::Space)
            {
                if (menuSelection_ == 0)
                    startGame();
                else if (menuSelection_ == 1)
                    mode_ = (mode_ == Mode::Walls) ? Mode::Wrap : Mode::Walls;
                else
                {
                    difficulty_ = static_cast<Difficulty>((static_cast<int>(difficulty_) + 1) % 3);
                }
                sound_.playClick();
            }
            break;
        }

        case State::Playing:
        {
            if (key == sf::Keyboard::Key::Up || key == sf::Keyboard::Key::W)
                snake_.queueDirection(Direction::Up);
            else if (key == sf::Keyboard::Key::Down || key == sf::Keyboard::Key::S)
                snake_.queueDirection(Direction::Down);
            else if (key == sf::Keyboard::Key::Left || key == sf::Keyboard::Key::A)
                snake_.queueDirection(Direction::Left);
            else if (key == sf::Keyboard::Key::Right || key == sf::Keyboard::Key::D)
                snake_.queueDirection(Direction::Right);
            else if (key == sf::Keyboard::Key::Space || key == sf::Keyboard::Key::P)
                pauseGame();
            break;
        }

        case State::Paused:
        {
            if (key == sf::Keyboard::Key::Space || key == sf::Keyboard::Key::Enter)
                resumeGame();
            else if (key == sf::Keyboard::Key::R)
                restartGame();
            break;
        }

        case State::GameOver:
        {
            if (key == sf::Keyboard::Key::Enter || key == sf::Keyboard::Key::Space ||
                key == sf::Keyboard::Key::R)
                restartGame();
            break;
        }
    }
}

void Game::handleClick(sf::Vector2f position)
{
    if (state_ == State::Menu)
    {
        const sf::FloatRect startRect{{400.f, 368.f}, {380.f, 66.f}};
        const sf::FloatRect modeRect{{400.f, 456.f}, {380.f, 46.f}};
        const sf::FloatRect speedRect{{400.f, 514.f}, {380.f, 46.f}};

        if (startRect.contains(position))
        {
            startGame();
        }
        else if (modeRect.contains(position))
        {
            menuSelection_ = 1;
            mode_ = (mode_ == Mode::Walls) ? Mode::Wrap : Mode::Walls;
            sound_.playClick();
        }
        else if (speedRect.contains(position))
        {
            menuSelection_ = 2;
            difficulty_ = static_cast<Difficulty>((static_cast<int>(difficulty_) + 1) % 3);
            sound_.playClick();
        }
        return;
    }

    if (state_ == State::Paused)
    {
        const sf::FloatRect resumeRect{{405.f, 350.f}, {370.f, 52.f}};
        const sf::FloatRect restartRect{{405.f, 414.f}, {370.f, 46.f}};
        const sf::FloatRect menuRect{{405.f, 472.f}, {370.f, 46.f}};

        if (resumeRect.contains(position))
            resumeGame();
        else if (restartRect.contains(position))
            restartGame();
        else if (menuRect.contains(position))
            toMenu();
        return;
    }

    if (state_ == State::GameOver)
    {
        const sf::FloatRect againRect{{390.f, 500.f}, {400.f, 54.f}};
        const sf::FloatRect menuRect{{390.f, 562.f}, {400.f, 42.f}};

        if (againRect.contains(position))
            restartGame();
        else if (menuRect.contains(position))
            toMenu();
    }
}

void Game::startGame()
{
    state_ = State::Playing;
    snake_.reset(cfg::kCols, cfg::kRows);
    score_          = 0;
    combo_          = 1;
    maxCombo_       = 1;
    foodsEaten_     = 0;
    comboTimer_     = 0.f;
    stepAccumulator_ = 0.f;
    deathTimer_     = 0.f;
    flash_          = 0.f;
    shake_          = 0.f;
    newRecord_      = false;
    won_            = false;
    deathReason_.clear();
    bonus_.reset();
    particles_.clear();
    floatingTexts_.clear();
    spawnFood();
    sound_.playStart();
}

void Game::restartGame()
{
    startGame();
}

void Game::toMenu()
{
    state_ = State::Menu;
    score_ = 0;
    combo_ = 1;
    maxCombo_ = 1;
    foodsEaten_ = 0;
    comboTimer_ = 0.f;
    stepAccumulator_ = 0.f;
    deathTimer_ = 0.f;
    flash_ = 0.f;
    shake_ = 0.f;
    won_ = false;
    newRecord_ = false;
    bonus_.reset();
    particles_.clear();
    floatingTexts_.clear();
    setupDemoScene();
    sound_.playClick();
}

void Game::pauseGame()
{
    if (state_ != State::Playing)
        return;
    state_ = State::Paused;
    stepAccumulator_ = 0.f;
    sound_.playPause();
}

void Game::resumeGame()
{
    if (state_ != State::Paused)
        return;
    state_ = State::Playing;
    stepAccumulator_ = 0.f;
    sound_.playClick();
}

void Game::update(float deltaSeconds)
{
    time_ += 0.f; // time_ is advanced by the main loop; kept here for clarity

    for (auto& particle : particles_)
    {
        particle.life -= deltaSeconds;
        particle.velocity.y += particle.gravity * deltaSeconds;
        particle.velocity *= (1.f - std::min(0.92f, 1.7f * deltaSeconds));
        particle.position += particle.velocity * deltaSeconds;
    }
    particles_.erase(std::remove_if(particles_.begin(),
                                    particles_.end(),
                                    [](const Particle& particle) { return particle.life <= 0.f; }),
                     particles_.end());

    for (auto& text : floatingTexts_)
    {
        text.age += deltaSeconds;
        text.position.y -= 38.f * deltaSeconds;
    }
    floatingTexts_.erase(std::remove_if(floatingTexts_.begin(),
                                        floatingTexts_.end(),
                                        [](const FloatingText& text) { return text.age >= text.life; }),
                         floatingTexts_.end());

    flash_ = std::max(0.f, flash_ - deltaSeconds * 2.4f);
    shake_ = std::max(0.f, shake_ - deltaSeconds * 34.f);
    if (shake_ > 0.01f)
    {
        shakeOffset_ = {std::sin(time_ * 71.f) * shake_, std::cos(time_ * 53.f) * shake_};
    }
    else
    {
        shakeOffset_ = {0.f, 0.f};
    }

    if (state_ == State::Playing)
        updatePlaying(deltaSeconds);
    else if (state_ == State::GameOver)
        deathTimer_ += deltaSeconds;
}

void Game::updatePlaying(float deltaSeconds)
{
    if (comboTimer_ > 0.f)
    {
        comboTimer_ -= deltaSeconds;
        if (comboTimer_ <= 0.f)
        {
            combo_ = 1;
            comboTimer_ = 0.f;
        }
    }

    if (bonus_)
    {
        bonus_->timeLeft -= deltaSeconds;
        if (bonus_->timeLeft <= 0.f)
        {
            emitBurst(cellCenter(bonus_->cell), cfg::kGold, 12, 80.f, 2.f, 0.45f);
            bonus_.reset();
        }
    }

    stepAccumulator_ += deltaSeconds;
    int guard = 0;
    while (state_ == State::Playing && stepAccumulator_ >= currentStepInterval() && guard < 3)
    {
        ++guard;
        stepAccumulator_ -= currentStepInterval();
        tick();
    }
}

void Game::tick()
{
    if (state_ != State::Playing)
        return;

    const Direction direction = snake_.consumeDirection();
    Cell            next      = stepCell(snake_.head(), direction);

    if (mode_ == Mode::Walls && !inBounds(next))
    {
        die("YOU HIT THE WALL");
        return;
    }

    if (mode_ == Mode::Wrap)
        next = wrapped(next);

    const bool eatingFood  = (next == food_);
    const bool eatingBonus = bonus_ && (next == bonus_->cell);
    const bool growing     = eatingFood || eatingBonus;

    if (snake_.wouldHit(next, growing))
    {
        die("YOU BIT YOUR OWN TAIL");
        return;
    }

    snake_.advance(next, growing);

    if (eatingFood)
        eatFood();
    else if (eatingBonus)
        eatBonus();

    if (state_ == State::Playing && snake_.size() >= static_cast<std::size_t>(cfg::kCols * cfg::kRows))
        winGame();
}

void Game::die(std::string reason)
{
    if (state_ != State::Playing)
        return;

    state_          = State::GameOver;
    deathTimer_     = 0.f;
    won_            = false;
    deathReason_    = std::move(reason);
    newRecord_      = score_ > highScore_;
    if (newRecord_)
    {
        highScore_ = score_;
        saveHighScore();
    }

    flash_ = 0.66f;
    addShake(22.f);
    emitBurst(cellCenter(snake_.head()), cfg::kRed, 44, 430.f, 4.5f, 1.1f);
    emitBurst(cellCenter(snake_.head()), cfg::kWhite, 18, 280.f, 3.f, 0.8f);
    sound_.playDeath();
}

void Game::winGame()
{
    if (state_ != State::Playing)
        return;

    state_       = State::GameOver;
    won_         = true;
    deathTimer_  = 0.f;
    deathReason_ = "PERFECT RUN - THE GRID IS YOURS";
    newRecord_   = score_ > highScore_;
    if (newRecord_)
    {
        highScore_ = score_;
        saveHighScore();
    }

    flash_ = 0.5f;
    addShake(12.f);
    emitBurst(cellCenter(snake_.head()), cfg::kGold, 55, 360.f, 4.f, 1.2f);
    emitBurst(cellCenter(snake_.head()), cfg::kCyan, 30, 250.f, 3.f, 1.f);
    sound_.playGolden();
}

void Game::eatFood()
{
    ++foodsEaten_;

    if (comboTimer_ > 0.f)
        combo_ = std::min(combo_ + 1, 9);
    else
        combo_ = 1;
    maxCombo_ = std::max(maxCombo_, combo_);
    comboTimer_ = 3.8f;

    const int points = static_cast<int>(std::lround(10.f * static_cast<float>(combo_) * difficultyMultiplier()));
    score_ += points;

    const sf::Vector2f position = cellCenter(food_);
    addFloatingText("+" + std::to_string(points), position + sf::Vector2f(0.f, -10.f), cfg::kCyan, 24);
    emitBurst(position, cfg::kPink, 18, 210.f, 3.4f, 0.75f);
    emitBurst(position, cfg::kWhite, 8, 150.f, 2.f, 0.5f);
    addShake(2.8f);
    flash_ = std::max(flash_, 0.09f);
    sound_.playEat(combo_);

    spawnFood();
    if (foodsEaten_ % 5 == 0)
        spawnBonus();
}

void Game::eatBonus()
{
    if (!bonus_)
        return;

    combo_ = std::min(combo_ + 1, 9);
    maxCombo_ = std::max(maxCombo_, combo_);
    comboTimer_ = 4.5f;

    const int points = static_cast<int>(std::lround(50.f * static_cast<float>(combo_) * difficultyMultiplier()));
    score_ += points;
    snake_.grow(1); // advance() already grew one cell for the eaten bonus.

    const sf::Vector2f position = cellCenter(bonus_->cell);
    addFloatingText("+" + std::to_string(points) + "  GOLDEN!", position + sf::Vector2f(0.f, -12.f), cfg::kGold, 26);
    emitBurst(position, cfg::kGold, 30, 290.f, 4.f, 0.95f);
    emitBurst(position, cfg::kWhite, 14, 190.f, 2.5f, 0.65f);
    addShake(5.5f);
    flash_ = std::max(flash_, 0.16f);
    sound_.playGolden();
    bonus_.reset();
}

void Game::spawnFood()
{
    const Cell cell = randomFreeCell();
    if (cell.x < 0)
    {
        winGame();
        return;
    }
    food_ = cell;
}

void Game::spawnBonus()
{
    if (bonus_)
        return;

    for (int attempt = 0; attempt < 24; ++attempt)
    {
        const Cell cell = randomFreeCell();
        if (cell.x < 0)
            return;
        if (cell == food_)
            continue;

        bonus_ = BonusFood{cell, 9.f, 9.f};
        emitBurst(cellCenter(cell), cfg::kGold, 14, 100.f, 2.5f, 0.6f);
        return;
    }
}

Cell Game::randomFreeCell()
{
    std::vector<Cell> freeCells;
    freeCells.reserve(static_cast<std::size_t>(cfg::kCols * cfg::kRows));

    for (int y = 0; y < cfg::kRows; ++y)
    {
        for (int x = 0; x < cfg::kCols; ++x)
        {
            const Cell cell{x, y};
            if (!isFree(cell))
                continue;
            if (bonus_ && cell == bonus_->cell)
                continue;
            freeCells.push_back(cell);
        }
    }

    if (freeCells.empty())
        return {-1, -1};

    std::uniform_int_distribution<std::size_t> distribution(0, freeCells.size() - 1);
    return freeCells[distribution(rng_)];
}

bool Game::isFree(Cell cell) const
{
    for (const Cell& segment : snake_.body())
    {
        if (segment == cell)
            return false;
    }
    return true;
}

bool Game::inBounds(Cell cell) const
{
    return cell.x >= 0 && cell.x < cfg::kCols && cell.y >= 0 && cell.y < cfg::kRows;
}

Cell Game::wrapped(Cell cell) const
{
    cell.x = (cell.x % cfg::kCols + cfg::kCols) % cfg::kCols;
    cell.y = (cell.y % cfg::kRows + cfg::kRows) % cfg::kRows;
    return cell;
}

float Game::currentStepInterval() const
{
    float base = 0.125f;
    float floor = 0.072f;
    switch (difficulty_)
    {
        case Difficulty::Chill:
            base  = 0.165f;
            floor = 0.100f;
            break;
        case Difficulty::Classic:
            base  = 0.125f;
            floor = 0.072f;
            break;
        case Difficulty::Insane:
            base  = 0.092f;
            floor = 0.052f;
            break;
    }

    const float ramp = std::min(1.f, static_cast<float>(foodsEaten_) / 46.f);
    return base + (floor - base) * ramp;
}

float Game::currentSpeedMultiplier() const
{
    float base = 0.125f;
    switch (difficulty_)
    {
        case Difficulty::Chill: base = 0.165f; break;
        case Difficulty::Classic: base = 0.125f; break;
        case Difficulty::Insane: base = 0.092f; break;
    }
    return base / currentStepInterval();
}

int Game::pointsForFish() const
{
    return static_cast<int>(std::lround(10.f * static_cast<float>(combo_) * difficultyMultiplier()));
}

const char* Game::modeLabel() const
{
    return mode_ == Mode::Walls ? "WALLS" : "WRAP";
}

const char* Game::difficultyLabel() const
{
    switch (difficulty_)
    {
        case Difficulty::Chill: return "CHILL";
        case Difficulty::Classic: return "CLASSIC";
        case Difficulty::Insane: return "INSANE";
    }
    return "CLASSIC";
}

float Game::difficultyMultiplier() const
{
    switch (difficulty_)
    {
        case Difficulty::Chill: return 1.f;
        case Difficulty::Classic: return 1.25f;
        case Difficulty::Insane: return 1.6f;
    }
    return 1.f;
}

void Game::loadHighScore()
{
    std::ifstream input(executableDirectory_ / "neon_snake_highscore.txt");
    if (!input)
        input.open("neon_snake_highscore.txt");

    int value = 0;
    if (input >> value && value >= 0)
        highScore_ = value;
}

void Game::saveHighScore() const
{
    std::ofstream output(executableDirectory_ / "neon_snake_highscore.txt", std::ios::trunc);
    if (!output)
        output.open("neon_snake_highscore.txt", std::ios::trunc);
    if (output)
        output << highScore_ << '\n';
}

std::filesystem::path Game::findAsset(std::string_view relativePath) const
{
    const std::filesystem::path relative(relativePath);
    if (relative.is_absolute())
        return relative;

    std::error_code error;
    const std::filesystem::path current = std::filesystem::current_path(error);

    const std::array<std::filesystem::path, 4> roots{
        executableDirectory_,
        executableDirectory_ / "..",
        current,
        current / "..",
    };

    for (const auto& root : roots)
    {
        const std::filesystem::path candidate = root / relative;
        if (std::filesystem::exists(candidate))
            return std::filesystem::absolute(candidate, error);
    }

    return executableDirectory_ / relative;
}

void Game::loadFonts()
{
    auto tryLoad = [this](sf::Font& font, std::initializer_list<std::string_view> candidates) -> bool {
        for (const std::string_view candidate : candidates)
        {
            const std::filesystem::path path = findAsset(candidate);
            if (std::filesystem::exists(path) && font.openFromFile(path))
                return true;
        }
        return false;
    };

    if (!tryLoad(uiFont_, {"assets/fonts/Rajdhani-Medium.ttf",
                           "C:/Windows/Fonts/segoeui.ttf",
                           "C:/Windows/Fonts/arial.ttf"}))
    {
        throw std::runtime_error("Could not load a UI font. Keep the assets/fonts directory next to the game.");
    }

    if (!tryLoad(uiBoldFont_, {"assets/fonts/Rajdhani-Bold.ttf",
                               "assets/fonts/Rajdhani-SemiBold.ttf",
                               "C:/Windows/Fonts/arialbd.ttf"}))
    {
        uiBoldFont_ = uiFont_;
    }

    if (!tryLoad(displayFont_, {"assets/fonts/Audiowide-Regular.ttf",
                                "C:/Windows/Fonts/bahnschrift.ttf",
                                "C:/Windows/Fonts/arialbd.ttf"}))
    {
        displayFont_ = uiFont_;
    }

    if (!tryLoad(cjkFont_, {"assets/fonts/ZCOOLQingKeHuangYou-Regular.ttf",
                            "C:/Windows/Fonts/NotoSansSC-VF.ttf",
                            "C:/Windows/Fonts/msyh.ttc",
                            "C:/Windows/Fonts/simhei.ttf"}))
    {
        cjkFont_ = uiFont_;
    }
}

void Game::buildStars()
{
    std::uniform_real_distribution<float> xDistribution(0.f, static_cast<float>(cfg::kWindowWidth));
    std::uniform_real_distribution<float> yDistribution(0.f, static_cast<float>(cfg::kWindowHeight));
    std::uniform_real_distribution<float> radiusDistribution(0.5f, 1.9f);
    std::uniform_real_distribution<float> phaseDistribution(0.f, 2.f * kPi);
    std::uniform_real_distribution<float> speedDistribution(0.25f, 1.4f);

    stars_.clear();
    stars_.reserve(120);
    for (int i = 0; i < 120; ++i)
    {
        stars_.push_back(Star{{xDistribution(rng_), yDistribution(rng_)},
                              radiusDistribution(rng_),
                              phaseDistribution(rng_),
                              speedDistribution(rng_)});
    }
}

void Game::addShake(float amount)
{
    shake_ = std::min(28.f, shake_ + amount);
}

void Game::emitBurst(sf::Vector2f position, sf::Color color, int count, float speed, float size, float life)
{
    std::uniform_real_distribution<float> angleDistribution(0.f, 2.f * kPi);
    std::uniform_real_distribution<float> speedDistribution(0.35f, 1.f);
    std::uniform_real_distribution<float> lifeDistribution(0.45f, 1.f);
    std::uniform_real_distribution<float> sizeDistribution(0.65f, 1.25f);

    for (int i = 0; i < count; ++i)
    {
        const float angle = angleDistribution(rng_);
        const float force = speed * speedDistribution(rng_);
        const float particleLife = life * lifeDistribution(rng_);

        const bool white = (i % 4 == 0);
        Particle particle;
        particle.position = position;
        particle.velocity = {std::cos(angle) * force, std::sin(angle) * force - 34.f};
        particle.life      = particleLife;
        particle.maxLife   = particleLife;
        particle.radius    = size * sizeDistribution(rng_);
        particle.gravity   = 260.f;
        particle.color     = white ? cfg::kWhite : color;
        particles_.push_back(particle);
    }
}

void Game::addFloatingText(std::string text, sf::Vector2f position, sf::Color color, unsigned int size)
{
    floatingTexts_.push_back(FloatingText{std::move(text), position, color, 0.f, 0.92f, size});
}

sf::Vector2f Game::cellCenter(Cell cell) const
{
    return {cfg::kBoardX + (static_cast<float>(cell.x) + 0.5f) * cfg::kCell + shakeOffset_.x,
            cfg::kBoardY + (static_cast<float>(cell.y) + 0.5f) * cfg::kCell + shakeOffset_.y};
}

std::string Game::paddedScore(int score) const
{
    std::ostringstream stream;
    stream << std::setw(5) << std::setfill('0') << std::max(0, score);
    return stream.str();
}

std::string Game::formatFloat(float value, int decimals) const
{
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(decimals) << value << 'x';
    return stream.str();
}

// ---------------------------------------------------------------------------
// Rendering helpers
// ---------------------------------------------------------------------------
namespace
{
[[nodiscard]] float pulseWave(float time, float speed)
{
    return 0.5f + 0.5f * std::sin(time * speed);
}

[[nodiscard]] sf::Vector2f vecLerp(sf::Vector2f a, sf::Vector2f b, float t)
{
    return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t};
}

void drawDisc(sf::RenderTarget& target, sf::Vector2f center, float radius, sf::Color color, std::size_t points = 28)
{
    if (radius <= 0.01f || color.a == 0)
        return;

    sf::CircleShape disc(radius, points);
    disc.setOrigin({radius, radius});
    disc.setPosition(center);
    disc.setFillColor(color);
    target.draw(disc);
}

void drawSoftGlow(sf::RenderTarget& target, sf::Vector2f center, float radius, sf::Color color)
{
    for (int layer = 3; layer >= 1; --layer)
    {
        const float alpha = 10.f;
        drawDisc(target, center, radius * static_cast<float>(layer) / 3.f,
                 cfg::withAlpha(color, static_cast<std::uint8_t>(alpha)));
    }
}

[[nodiscard]] bool contains(const sf::FloatRect& rect, sf::Vector2f point)
{
    return rect.contains(point);
}

[[nodiscard]] std::string secondsLabel(float value)
{
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(1) << value << 's';
    return stream.str();
}
} // namespace

sf::ConvexShape Game::roundedRect(const sf::FloatRect& rect, float radius)
{
    constexpr int segments = 6;
    const float x = rect.position.x;
    const float y = rect.position.y;
    const float w = rect.size.x;
    const float h = rect.size.y;
    const float r = std::min(radius, std::min(w, h) * 0.5f);

    sf::ConvexShape shape;
    shape.setPointCount(static_cast<std::size_t>(segments * 4));

    const std::array<sf::Vector2f, 4> centers{{
        {x + r, y + r},
        {x + w - r, y + r},
        {x + w - r, y + h - r},
        {x + r, y + h - r},
    }};

    std::size_t index = 0;
    for (int corner = 0; corner < 4; ++corner)
    {
        const float start = 180.f + static_cast<float>(corner) * 90.f;
        for (int step = 0; step < segments; ++step)
        {
            const float angle = (start + 90.f * static_cast<float>(step) / static_cast<float>(segments)) * kPi / 180.f;
            shape.setPoint(index++, {centers[static_cast<std::size_t>(corner)].x + r * std::cos(angle),
                                     centers[static_cast<std::size_t>(corner)].y + r * std::sin(angle)});
        }
    }

    return shape;
}

void Game::drawText(sf::RenderTarget&        target,
                    const sf::Font&          font,
                    std::string_view         text,
                    unsigned int             size,
                    sf::Vector2f             position,
                    sf::Color                color,
                    Align                    align,
                    float                    letterSpacing,
                    std::uint32_t            style,
                    float                    outlineThickness) const
{
    sf::Text object(font, std::string(text), size);
    object.setLetterSpacing(letterSpacing);
    object.setStyle(style);
    object.setFillColor(color);

    if (outlineThickness > 0.f)
    {
        object.setOutlineThickness(outlineThickness);
        object.setOutlineColor(cfg::withAlpha(cfg::kBgDeep, 190));
    }

    const sf::FloatRect bounds = object.getLocalBounds();
    float x = position.x;
    if (align == Align::Center)
        x -= bounds.position.x + bounds.size.x * 0.5f;
    else if (align == Align::Right)
        x -= bounds.position.x + bounds.size.x;
    else
        x -= bounds.position.x;

    object.setPosition({x, position.y - bounds.position.y});
    target.draw(object);
}

void Game::drawGlowText(sf::RenderTarget& target,
                        const sf::Font&   font,
                        std::string_view  text,
                        unsigned int      size,
                        sf::Vector2f      position,
                        sf::Color         color,
                        Align             align,
                        float             letterSpacing) const
{
    const std::array<sf::Vector2f, 8> offsets{{
        {-2.f, 0.f}, {2.f, 0.f}, {0.f, -2.f}, {0.f, 2.f},
        {-2.f, -2.f}, {2.f, -2.f}, {-2.f, 2.f}, {2.f, 2.f},
    }};

    for (const sf::Vector2f& offset : offsets)
    {
        drawText(target, font, text, size, {position.x + offset.x, position.y + offset.y},
                 cfg::fade(color, 0.16f), align, letterSpacing, sf::Text::Bold);
    }

    drawText(target, font, text, size, position, color, align, letterSpacing, sf::Text::Bold);
}

void Game::drawPanel(sf::RenderTarget&   target,
                     const sf::FloatRect& rect,
                     float                radius,
                     sf::Color            fill,
                     sf::Color            outline,
                     float                outlineThickness,
                     sf::Color            glow) const
{
    sf::ConvexShape shadow = roundedRect({rect.position + sf::Vector2f(5.f, 7.f), rect.size}, radius);
    shadow.setFillColor(cfg::withAlpha(sf::Color::Black, 120));
    target.draw(shadow);

    if (glow.a > 0)
    {
        sf::ConvexShape halo = roundedRect(cfg::expand(rect, 3.f), radius + 2.f);
        halo.setFillColor(sf::Color::Transparent);
        halo.setOutlineColor(cfg::fade(glow, 0.45f));
        halo.setOutlineThickness(5.f);
        target.draw(halo);
    }

    sf::ConvexShape body = roundedRect(rect, radius);
    body.setFillColor(fill);
    body.setOutlineColor(outline);
    body.setOutlineThickness(outlineThickness);
    target.draw(body);
}

void Game::drawKeyCap(sf::RenderTarget& target, sf::Vector2f position, float width, std::string_view label) const
{
    const float height = 24.f;
    drawPanel(target, {position, {width, height}}, 6.f, cfg::kPanelAlt, cfg::kBorder, 1.f);
    drawText(target, uiFont_, label, 13, {position.x + width * 0.5f, position.y + 5.f},
             cfg::kText, Align::Center, 1.f);
}

void Game::drawChevron(sf::RenderTarget& target,
                       sf::Vector2f      center,
                       float             size,
                       bool              pointsRight,
                       sf::Color         color) const
{
    const float direction = pointsRight ? 1.f : -1.f;
    sf::ConvexShape chevron(3);
    chevron.setPoint(0, {center.x - size * 0.55f * direction, center.y - size});
    chevron.setPoint(1, {center.x + size * 0.55f * direction, center.y});
    chevron.setPoint(2, {center.x - size * 0.55f * direction, center.y + size});
    chevron.setFillColor(color);
    target.draw(chevron);
}

void Game::drawFishIcon(sf::RenderTarget& target,
                        sf::Vector2f      center,
                        float             scale,
                        sf::Color         color,
                        float             phase,
                        bool              golden) const
{
    if (scale <= 0.1f)
        return;

    if (golden)
        drawSoftGlow(target, center, scale * 2.6f, cfg::kGold);

    const float wiggle = std::sin(phase) * scale * 0.22f;

    sf::ConvexShape tail(3);
    tail.setPoint(0, {center.x - scale * 2.05f, center.y + wiggle});
    tail.setPoint(1, {center.x - scale * 1.05f, center.y - scale * 0.62f});
    tail.setPoint(2, {center.x - scale * 1.05f, center.y + scale * 0.62f});
    tail.setFillColor(color);
    target.draw(tail);

    sf::CircleShape body(scale, 26);
    body.setOrigin({scale, scale});
    body.setPosition(center);
    body.setScale({1.35f, 0.85f});
    body.setFillColor(color);
    target.draw(body);

    drawDisc(target, {center.x + scale * 0.62f, center.y - scale * 0.18f},
             std::max(1.4f, scale * 0.16f), cfg::kBgDeep, 14);
    drawDisc(target, {center.x + scale * 0.68f, center.y - scale * 0.24f},
             std::max(0.7f, scale * 0.07f), cfg::kWhite, 10);

    if (golden)
    {
        const std::array<sf::Vector2f, 4> sparks{{
            {center.x - scale * 1.2f, center.y - scale * 1.2f},
            {center.x + scale * 1.2f, center.y - scale * 0.9f},
            {center.x - scale * 0.9f, center.y + scale * 1.1f},
            {center.x + scale * 0.9f, center.y + scale * 1.2f},
        }};
        for (std::size_t i = 0; i < sparks.size(); ++i)
        {
            const float twinkle = pulseWave(phase * 1.7f + static_cast<float>(i), 2.f);
            const float arm = 1.2f + twinkle * 2.4f;
            drawThickLine(target, {sparks[i].x - arm, sparks[i].y - arm},
                          {sparks[i].x + arm, sparks[i].y + arm}, 1.2f,
                          cfg::withAlpha(cfg::kWhite, static_cast<std::uint8_t>(140 * twinkle)));
        }
    }
}

void Game::drawSoundIcon(sf::RenderTarget& target, sf::Vector2f center, bool muted, sf::Color color) const
{
    const sf::Color tint = muted ? cfg::kRed : color;

    sf::ConvexShape speaker(6);
    speaker.setPoint(0, {center.x - 13.f, center.y - 4.f});
    speaker.setPoint(1, {center.x - 7.f, center.y - 4.f});
    speaker.setPoint(2, {center.x + 1.f, center.y - 10.f});
    speaker.setPoint(3, {center.x + 1.f, center.y + 10.f});
    speaker.setPoint(4, {center.x - 7.f, center.y + 4.f});
    speaker.setPoint(5, {center.x - 13.f, center.y + 4.f});
    speaker.setFillColor(tint);
    target.draw(speaker);

    if (muted)
    {
        drawThickLine(target, {center.x + 6.f, center.y - 5.f}, {center.x + 13.f, center.y + 5.f}, 2.f, tint);
        drawThickLine(target, {center.x + 13.f, center.y - 5.f}, {center.x + 6.f, center.y + 5.f}, 2.f, tint);
        return;
    }

    drawChevron(target, {center.x + 7.f, center.y}, 4.f, true, tint);
    drawChevron(target, {center.x + 12.f, center.y}, 6.f, true, tint);
}

void Game::drawBackground(sf::RenderTarget& target)
{
    const sf::Vector2u size = target.getSize();
    const float width = static_cast<float>(size.x);
    const float height = static_cast<float>(size.y);

    sf::RectangleShape band;
    const int bandCount = 12;
    for (int i = 0; i < bandCount; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(bandCount - 1);
        band.setSize({width, height / static_cast<float>(bandCount) + 1.f});
        band.setPosition({0.f, height * static_cast<float>(i) / static_cast<float>(bandCount)});
        band.setFillColor(cfg::lerp(cfg::kBgDeep, cfg::kBg, t));
        target.draw(band);
    }

    drawSoftGlow(target, {width * 0.16f, height * 0.10f}, 310.f, cfg::kCyan);
    drawSoftGlow(target, {width * 0.86f, height * 0.92f}, 350.f, cfg::kBlue);

    for (const Star& star : stars_)
    {
        const float twinkle = 0.25f + 0.75f * pulseWave(time_ * star.speed * 1.6f + star.phase, 1.f);
        const sf::Color color = (star.radius > 1.4f) ? cfg::kCyan : sf::Color(180, 200, 235);
        drawDisc(target, star.position, star.radius,
                 cfg::withAlpha(color, static_cast<std::uint8_t>(16.f + 118.f * twinkle)));
    }
}

void Game::drawHeader(sf::RenderTarget& target)
{
    drawGlowText(target, displayFont_, "NEON SNAKE", 34, {cfg::kBoardX, 24.f}, cfg::kText, Align::Left, 2.f);
    drawText(target, uiFont_, "ARCADE GRID // SFML 3.1", 12, {cfg::kBoardX, 70.f}, cfg::kMuted, Align::Left, 3.f);

    drawText(target, uiFont_, "HIGH SCORE", 11, {cfg::kSideX + cfg::kSideW, 28.f}, cfg::kMuted, Align::Right, 2.f);
    drawText(target, displayFont_, paddedScore(highScore_), 24, {cfg::kSideX + cfg::kSideW, 44.f}, cfg::kGold, Align::Right, 1.f);

    drawSoundIcon(target, {cfg::kBoardX + cfg::kBoardW - 18.f, 44.f}, sound_.muted(), cfg::kCyan);
}

void Game::drawBoard(sf::RenderTarget& target)
{
    const sf::FloatRect board{{cfg::kBoardX, cfg::kBoardY}, {cfg::kBoardW, cfg::kBoardH}};
    drawPanel(target, board, 12.f, cfg::withAlpha(cfg::kBgDeep, 205), cfg::kBorder, 1.f,
              cfg::withAlpha(cfg::kCyan, 40));

    sf::VertexArray grid(sf::PrimitiveType::Lines);
    for (int column = 0; column <= cfg::kCols; ++column)
    {
        const float x = cfg::kBoardX + static_cast<float>(column) * cfg::kCell;
        grid.append(sf::Vertex{{x, cfg::kBoardY}, cfg::kGrid});
        grid.append(sf::Vertex{{x, cfg::kBoardY + cfg::kBoardH}, cfg::kGrid});
    }
    for (int row = 0; row <= cfg::kRows; ++row)
    {
        const float y = cfg::kBoardY + static_cast<float>(row) * cfg::kCell;
        grid.append(sf::Vertex{{cfg::kBoardX, y}, cfg::kGrid});
        grid.append(sf::Vertex{{cfg::kBoardX + cfg::kBoardW, y}, cfg::kGrid});
    }
    target.draw(grid);

    const float length = 34.f;
    const float inset = 10.f;
    const sf::Color bracket = cfg::withAlpha(cfg::kCyan, 130);
    const float left = cfg::kBoardX + inset;
    const float right = cfg::kBoardX + cfg::kBoardW - inset;
    const float top = cfg::kBoardY + inset;
    const float bottom = cfg::kBoardY + cfg::kBoardH - inset;

    drawThickLine(target, {left, top}, {left + length, top}, 2.f, bracket);
    drawThickLine(target, {left, top}, {left, top + length}, 2.f, bracket);
    drawThickLine(target, {right - length, top}, {right, top}, 2.f, bracket);
    drawThickLine(target, {right, top}, {right, top + length}, 2.f, bracket);
    drawThickLine(target, {left, bottom}, {left + length, bottom}, 2.f, bracket);
    drawThickLine(target, {left, bottom - length}, {left, bottom}, 2.f, bracket);
    drawThickLine(target, {right - length, bottom}, {right, bottom}, 2.f, bracket);
    drawThickLine(target, {right, bottom - length}, {right, bottom}, 2.f, bracket);
}

void Game::drawFood(sf::RenderTarget& target)
{
    const float pulse = pulseWave(time_, 4.2f);
    const sf::Vector2f foodCenter = cellCenter(food_);
    drawSoftGlow(target, foodCenter, cfg::kCell * 1.1f, cfg::kPink);
    drawFishIcon(target, foodCenter, cfg::kCell * 0.30f + pulse * 2.2f, cfg::kPink, time_ * 2.2f, false);

    if (!bonus_)
        return;

    const sf::Vector2f bonusCenter = cellCenter(bonus_->cell);
    const float urgency = bonus_->timeLeft < 3.f ? pulseWave(time_, 12.f) : 0.35f;
    drawSoftGlow(target, bonusCenter, cfg::kCell * 1.2f, cfg::kGold);
    drawFishIcon(target, bonusCenter, cfg::kCell * 0.28f + urgency * 2.4f, cfg::kGold, time_ * 3.4f, true);

    sf::CircleShape ring(cfg::kCell * 0.46f, 32);
    ring.setOrigin({ring.getRadius(), ring.getRadius()});
    ring.setPosition(bonusCenter);
    ring.setFillColor(sf::Color::Transparent);
    ring.setOutlineThickness(1.5f);
    ring.setOutlineColor(cfg::withAlpha(cfg::kGold, 90));
    target.draw(ring);
}

void Game::drawSnake(sf::RenderTarget& target)
{
    const auto& body = snake_.body();
    if (body.empty())
        return;

    const float interval = std::max(0.001f, currentStepInterval());
    const float progress = (state_ == State::Playing) ? std::min(1.f, stepAccumulator_ / interval) : 1.f;

    std::vector<sf::Vector2f> positions;
    positions.reserve(body.size());
    for (std::size_t i = 0; i < body.size(); ++i)
    {
        sf::Vector2f current = cellCenter(body[i]);
        if (i < snake_.previousBody().size())
        {
            const sf::Vector2f previous = cellCenter(snake_.previousBody()[i]);
            if (length(current - previous) < cfg::kCell * 1.9f)
                current = vecLerp(previous, current, progress);
        }
        positions.push_back(current);
    }

    const bool dying = state_ == State::GameOver;

    for (std::size_t i = 1; i < positions.size(); ++i)
    {
        if (length(positions[i] - positions[i - 1]) > cfg::kCell * 1.85f)
            continue;

        const float t = static_cast<float>(i) / static_cast<float>(positions.size());
        sf::Color color = cfg::lerp(cfg::kCyan, cfg::kCyanDark, std::min(1.f, t * 1.4f));
        if (dying)
            color = cfg::fade(color, 0.5f);
        drawThickLine(target, positions[i - 1], positions[i], cfg::kCell * 0.72f, color);
    }

    for (std::size_t i = positions.size(); i > 0; --i)
    {
        const std::size_t index = i - 1;
        const float t = positions.size() > 1
                            ? static_cast<float>(index) / static_cast<float>(positions.size() - 1)
                            : 0.f;
        const float radius = cfg::kCell * 0.44f - t * 0.06f;
        sf::Color color = cfg::lerp(cfg::kCyan, cfg::kCyanDark, std::min(1.f, t * 1.4f));

        if (index == 0)
        {
            drawSoftGlow(target, positions.front(), cfg::kCell * 1.05f, cfg::kCyan);

            Direction direction = snake_.direction();
            sf::Vector2f forward{1.f, 0.f};
            switch (direction)
            {
                case Direction::Up: forward = {0.f, -1.f}; break;
                case Direction::Down: forward = {0.f, 1.f}; break;
                case Direction::Left: forward = {-1.f, 0.f}; break;
                case Direction::Right: forward = {1.f, 0.f}; break;
            }
            const sf::Vector2f side{-forward.y, forward.x};

            drawDisc(target, positions.front(), radius + 1.f, cfg::lerp(color, cfg::kWhite, 0.25f));
            for (int sign : {-1, 1})
            {
                const sf::Vector2f eye = positions.front() + forward * (cfg::kCell * 0.16f) +
                                         side * (cfg::kCell * 0.19f * static_cast<float>(sign));
                drawDisc(target, eye, 3.6f, cfg::kWhite, 16);
                drawDisc(target, eye + forward * 1.5f, 2.f, cfg::kBgDeep, 12);
            }
        }
        else
        {
            if (dying)
                color = cfg::fade(color, 0.6f);
            drawDisc(target, positions[index], radius, color);
        }
    }
}

void Game::drawParticles(sf::RenderTarget& target)
{
    for (const Particle& particle : particles_)
    {
        const float life = clamp01(particle.life / std::max(0.001f, particle.maxLife));
        sf::Color color = particle.color;
        color.a = static_cast<std::uint8_t>(255.f * life);
        drawDisc(target, particle.position, particle.radius * (0.4f + 0.6f * life), color, 14);
    }
}

void Game::drawFloatingTexts(sf::RenderTarget& target)
{
    for (const FloatingText& text : floatingTexts_)
    {
        const float life = clamp01(1.f - text.age / std::max(0.001f, text.life));
        drawText(target, uiBoldFont_, text.text, text.size, text.position, cfg::fade(text.color, life),
                 Align::Center, 1.5f, sf::Text::Bold);
    }
}

void Game::drawHud(sf::RenderTarget& target)
{
    const sf::FloatRect panel{{cfg::kSideX, cfg::kBoardY}, {cfg::kSideW, cfg::kBoardH}};
    drawPanel(target, panel, 14.f, cfg::withAlpha(cfg::kPanel, 232), cfg::kBorder, 1.f,
              cfg::withAlpha(cfg::kBlue, 26));

    const float left = cfg::kSideX + 22.f;
    const float right = cfg::kSideX + cfg::kSideW - 22.f;
    const float top = cfg::kBoardY;

    drawText(target, uiFont_, "SCORE", 11, {left, top + 20.f}, cfg::kMuted, Align::Left, 2.f);
    drawGlowText(target, displayFont_, paddedScore(score_), 38, {left - 2.f, top + 36.f}, cfg::kCyan, Align::Left, 1.f);

    sf::RectangleShape divider({cfg::kSideW - 44.f, 1.f});
    divider.setFillColor(cfg::kBorder);

    divider.setPosition({left, top + 104.f});
    target.draw(divider);

    drawText(target, uiFont_, "HIGH", 10, {left, top + 120.f}, cfg::kMuted, Align::Left, 2.f);
    drawText(target, displayFont_, paddedScore(highScore_), 18, {left, top + 134.f}, cfg::kText, Align::Left, 1.f);
    drawText(target, uiFont_, "COMBO", 10, {cfg::kSideX + 152.f, top + 120.f}, cfg::kMuted, Align::Left, 2.f);
    drawText(target, displayFont_, "x" + std::to_string(combo_), 18, {cfg::kSideX + 152.f, top + 134.f},
             cfg::kGold, Align::Left, 1.f);

    divider.setPosition({left, top + 182.f});
    target.draw(divider);

    const auto statRow = [&](const char* label, const std::string& value, float y) {
        drawText(target, uiFont_, label, 11, {left, y}, cfg::kMuted, Align::Left, 2.f);
        drawText(target, displayFont_, value, 16, {right, y - 2.f}, cfg::kText, Align::Right, 1.f);
    };

    statRow("MODE", modeLabel(), top + 200.f);
    statRow("SPEED", formatFloat(currentSpeedMultiplier(), 2), top + 234.f);
    statRow("LENGTH", std::to_string(snake_.size()) + " CELLS", top + 268.f);

    const sf::FloatRect bonusRect{{left, top + 306.f}, {cfg::kSideW - 44.f, 72.f}};
    const bool bonusActive = bonus_.has_value();
    drawPanel(target, bonusRect, 10.f, cfg::withAlpha(cfg::kPanelAlt, 240),
              cfg::withAlpha(bonusActive ? cfg::kGold : cfg::kBorder, 90), 1.f);

    drawFishIcon(target, {bonusRect.position.x + 24.f, bonusRect.position.y + 32.f}, 8.f,
                 bonusActive ? cfg::kGold : cfg::kFaint, time_ * 2.f, bonusActive);

    drawText(target, uiFont_, "GOLDEN FISH", 10, {bonusRect.position.x + 44.f, bonusRect.position.y + 12.f},
             bonusActive ? cfg::kGold : cfg::kFaint, Align::Left, 2.f);

    const float barWidth = bonusRect.size.x - 62.f;
    if (bonusActive)
    {
        drawText(target, displayFont_, secondsLabel(bonus_->timeLeft), 14,
                 {bonusRect.position.x + bonusRect.size.x - 10.f, bonusRect.position.y + 12.f},
                 cfg::kGold, Align::Right, 1.f);

        sf::RectangleShape barBackground({barWidth, 6.f});
        barBackground.setPosition({bonusRect.position.x + 44.f, bonusRect.position.y + 48.f});
        barBackground.setFillColor(cfg::withAlpha(cfg::kBorder, 160));
        target.draw(barBackground);

        sf::RectangleShape barFill = barBackground;
        barFill.setSize({barWidth * clamp01(bonus_->timeLeft / std::max(0.001f, bonus_->lifetime)), 6.f});
        barFill.setFillColor(cfg::kGold);
        target.draw(barFill);
    }
    else
    {
        drawText(target, uiFont_, "EAT 5 FISH TO SPAWN", 10,
                 {bonusRect.position.x + 44.f, bonusRect.position.y + 34.f}, cfg::kMuted, Align::Left, 1.5f);
    }

    drawText(target, uiFont_, "CONTROLS", 10, {left, top + 400.f}, cfg::kMuted, Align::Left, 2.f);

    drawKeyCap(target, {left, top + 418.f}, 28.f, "W");
    drawKeyCap(target, {left + 32.f, top + 418.f}, 28.f, "A");
    drawKeyCap(target, {left + 64.f, top + 418.f}, 28.f, "S");
    drawKeyCap(target, {left + 96.f, top + 418.f}, 28.f, "D");
    drawText(target, uiFont_, "MOVE", 11, {left + 134.f, top + 424.f}, cfg::kMuted, Align::Left, 1.5f);

    drawKeyCap(target, {left, top + 450.f}, 62.f, "SPACE");
    drawText(target, uiFont_, "PAUSE", 11, {left + 72.f, top + 456.f}, cfg::kMuted, Align::Left, 1.5f);

    drawKeyCap(target, {left, top + 482.f}, 28.f, "M");
    drawText(target, uiFont_, "MUTE", 11, {left + 38.f, top + 488.f}, cfg::kMuted, Align::Left, 1.5f);

    drawKeyCap(target, {left, top + 514.f}, 38.f, "F11");
    drawText(target, uiFont_, "FULLSCREEN", 11, {left + 48.f, top + 520.f}, cfg::kMuted, Align::Left, 1.5f);

    drawKeyCap(target, {left, top + 546.f}, 38.f, "ESC");
    drawText(target, uiFont_, "MENU", 11, {left + 48.f, top + 552.f}, cfg::kMuted, Align::Left, 1.5f);
}

void Game::drawMenu(sf::RenderTarget& target)
{
    const sf::Vector2u size = target.getSize();
    sf::RectangleShape overlay({static_cast<float>(size.x), static_cast<float>(size.y)});
    overlay.setFillColor(cfg::withAlpha(cfg::kBgDeep, 168));
    target.draw(overlay);

    const float centerX = 590.f;
    drawGlowText(target, displayFont_, "NEON SNAKE", 54, {centerX, 188.f}, cfg::kText, Align::Center, 3.f);
    drawText(target, uiFont_, "SLITHER THROUGH THE GRID AND CHASE THE GOLDEN FISH", 12,
             {centerX, 262.f}, cfg::kMuted, Align::Center, 3.f);

    const sf::FloatRect startRect{{400.f, 368.f}, {380.f, 66.f}};
    const bool startHover = contains(startRect, mousePosition_);
    const bool startSelected = menuSelection_ == 0;
    const float glowPulse = startSelected ? pulseWave(time_, 3.f) : 0.35f;
    drawPanel(target, startRect, 10.f,
              cfg::withAlpha(cfg::kCyanDark, static_cast<std::uint8_t>(startHover ? 235 : 190)),
              cfg::withAlpha(cfg::kCyan, static_cast<std::uint8_t>(150.f + 80.f * glowPulse)), 2.f,
              cfg::withAlpha(cfg::kCyan, static_cast<std::uint8_t>(50.f * glowPulse)));

    drawText(target, uiBoldFont_, "START RUN", 24, {startRect.position.x + startRect.size.x * 0.5f, 382.f},
             cfg::kWhite, Align::Center, 3.f, sf::Text::Bold);
    drawText(target, uiFont_, "PRESS ENTER", 10, {startRect.position.x + startRect.size.x * 0.5f, 410.f},
             cfg::withAlpha(cfg::kWhite, 150), Align::Center, 2.f);

    const auto drawOption = [&](const sf::FloatRect& rect, const char* label, const std::string& value,
                                bool selected, int selectionIndex) {
        const bool hovered = contains(rect, mousePosition_) && menuSelection_ == selectionIndex;
        const sf::Color outline = selected ? cfg::kCyan : (hovered ? cfg::withAlpha(cfg::kCyan, 110) : cfg::kBorder);
        drawPanel(target, rect, 9.f, cfg::withAlpha(cfg::kPanelAlt, hovered ? 248 : 218), outline,
                  selected ? 2.f : 1.f);

        drawText(target, uiFont_, label, 11, {rect.position.x + 18.f, rect.position.y + 15.f},
                 cfg::kMuted, Align::Left, 2.f);
        drawText(target, uiBoldFont_, value, 17, {rect.position.x + rect.size.x - 18.f, rect.position.y + 12.f},
                 cfg::kText, Align::Right, 1.5f, sf::Text::Bold);

        if (selected)
        {
            const float pulse = pulseWave(time_, 5.f);
            drawChevron(target, {rect.position.x - 22.f, rect.position.y + rect.size.y * 0.5f}, 7.f, false,
                        cfg::withAlpha(cfg::kCyan, static_cast<std::uint8_t>(150.f + 90.f * pulse)));
            drawChevron(target, {rect.position.x + rect.size.x + 22.f, rect.position.y + rect.size.y * 0.5f}, 7.f,
                        true, cfg::withAlpha(cfg::kCyan, static_cast<std::uint8_t>(150.f + 90.f * pulse)));
        }
    };

    drawOption({{400.f, 456.f}, {380.f, 46.f}}, "MODE", modeLabel(), menuSelection_ == 1, 1);
    drawOption({{400.f, 514.f}, {380.f, 46.f}}, "DIFFICULTY", difficultyLabel(), menuSelection_ == 2, 2);

    drawText(target, uiFont_, "ARROWS CHANGE OPTION   -   ENTER START", 11, {centerX, 588.f},
             cfg::kFaint, Align::Center, 2.f);
    drawText(target, uiFont_, "HIGH SCORE " + paddedScore(highScore_), 12, {centerX, 616.f},
             cfg::kGold, Align::Center, 2.f);
}

void Game::drawPause(sf::RenderTarget& target)
{
    const sf::Vector2u size = target.getSize();
    sf::RectangleShape overlay({static_cast<float>(size.x), static_cast<float>(size.y)});
    overlay.setFillColor(cfg::withAlpha(cfg::kBgDeep, 178));
    target.draw(overlay);

    const sf::FloatRect panelRect{{390.f, 288.f}, {400.f, 250.f}};
    drawPanel(target, panelRect, 14.f, cfg::withAlpha(cfg::kPanel, 242), cfg::kBorder, 1.f,
              cfg::withAlpha(cfg::kBlue, 34));

    drawGlowText(target, displayFont_, "PAUSED", 34, {590.f, 300.f}, cfg::kCyan, Align::Center, 3.f);
    drawText(target, uiFont_, "THE GRID WAITS FOR YOU", 11, {590.f, 342.f}, cfg::kMuted, Align::Center, 2.f);

    const auto drawButton = [&](const sf::FloatRect& rect, const char* label, unsigned int size, bool primary) {
        const bool hovered = contains(rect, mousePosition_);
        drawPanel(target, rect, 8.f,
                  cfg::withAlpha(primary ? cfg::kCyanDark : cfg::kPanelAlt, static_cast<std::uint8_t>(hovered ? 250 : 210)),
                  primary ? cfg::kCyan : cfg::kBorder, primary ? 2.f : 1.f);
        drawText(target, uiBoldFont_, label, size,
                 {rect.position.x + rect.size.x * 0.5f, rect.position.y + rect.size.y * 0.5f - static_cast<float>(size) * 0.6f},
                 primary ? cfg::kWhite : cfg::kText, Align::Center, 2.f, sf::Text::Bold);
    };

    drawButton({{405.f, 350.f}, {370.f, 52.f}}, "RESUME", 20, true);
    drawButton({{405.f, 414.f}, {370.f, 46.f}}, "RESTART", 16, false);
    drawButton({{405.f, 472.f}, {370.f, 46.f}}, "BACK TO MENU", 16, false);
}

void Game::drawGameOver(sf::RenderTarget& target)
{
    const sf::Vector2u size = target.getSize();
    sf::RectangleShape overlay({static_cast<float>(size.x), static_cast<float>(size.y)});
    overlay.setFillColor(cfg::withAlpha(cfg::kBgDeep, 188));
    target.draw(overlay);

    const sf::FloatRect panelRect{{360.f, 200.f}, {460.f, 424.f}};
    drawPanel(target, panelRect, 16.f, cfg::withAlpha(cfg::kPanel, 245), cfg::kBorder, 1.f,
              cfg::withAlpha(won_ ? cfg::kGold : cfg::kRed, 40));

    const sf::Color accent = won_ ? cfg::kGold : cfg::kRed;
    drawGlowText(target, displayFont_, won_ ? "PERFECT RUN" : "GAME OVER", 40, {590.f, 224.f},
                 accent, Align::Center, 3.f);

    drawText(target, uiFont_, deathReason_, 12, {590.f, 286.f}, cfg::kMuted, Align::Center, 2.f);

    drawText(target, uiFont_, "SCORE", 10, {590.f, 320.f}, cfg::kMuted, Align::Center, 3.f);
    drawGlowText(target, displayFont_, paddedScore(score_), 36, {590.f, 334.f}, cfg::kCyan, Align::Center, 2.f);

    const std::string stats = "MAX COMBO x" + std::to_string(maxCombo_) + "   -   " +
                              secondsLabel(time_) + "   -   " + std::to_string(snake_.size()) + " CELLS";
    drawText(target, uiFont_, stats, 11, {590.f, 394.f}, cfg::kMuted, Align::Center, 2.f);

    if (newRecord_)
    {
        const float pulse = pulseWave(time_, 4.f);
        drawText(target, uiBoldFont_, "NEW HIGH SCORE", 16, {590.f, 424.f},
                 cfg::withAlpha(cfg::kGold, static_cast<std::uint8_t>(170.f + 85.f * pulse)),
                 Align::Center, 3.f, sf::Text::Bold);
    }

    const auto drawButton = [&](const sf::FloatRect& rect, const char* label, unsigned int size, bool primary) {
        const bool hovered = contains(rect, mousePosition_);
        drawPanel(target, rect, 8.f,
                  cfg::withAlpha(primary ? cfg::kCyanDark : cfg::kPanelAlt, static_cast<std::uint8_t>(hovered ? 250 : 210)),
                  primary ? cfg::kCyan : cfg::kBorder, primary ? 2.f : 1.f);
        drawText(target, uiBoldFont_, label, size,
                 {rect.position.x + rect.size.x * 0.5f, rect.position.y + rect.size.y * 0.5f - static_cast<float>(size) * 0.6f},
                 primary ? cfg::kWhite : cfg::kText, Align::Center, 2.f, sf::Text::Bold);
    };

    drawButton({{390.f, 500.f}, {400.f, 54.f}}, "RUN AGAIN", 20, true);
    drawButton({{390.f, 562.f}, {400.f, 42.f}}, "BACK TO MENU", 14, false);
}

void Game::drawFooter(sf::RenderTarget& target)
{
    const std::string hints =
        "ARROWS / WASD  MOVE      SPACE  PAUSE      R  RESTART      M  MUTE      F11  FULLSCREEN      ESC  MENU";
    drawText(target, uiFont_, hints, 10, {590.f, 744.f}, cfg::kFaint, Align::Center, 2.f);
    drawText(target, uiFont_, "SFML 3.1.0", 10, {cfg::kSideX + cfg::kSideW, 744.f}, cfg::kFaint, Align::Right, 1.f);
}

void Game::drawScanlines(sf::RenderTarget& target)
{
    const sf::Vector2u size = target.getSize();
    const float width = static_cast<float>(size.x);
    const float height = static_cast<float>(size.y);
    const sf::Color lineColor = cfg::withAlpha(sf::Color::Black, 14);

    sf::VertexArray lines(sf::PrimitiveType::Lines);
    for (float y = 0.f; y < height; y += 3.f)
    {
        lines.append(sf::Vertex{{0.f, y}, lineColor});
        lines.append(sf::Vertex{{width, y}, lineColor});
    }
    target.draw(lines);
}

sf::Vector2f Game::boardPosition(float x, float y) const
{
    return {cfg::kBoardX + x, cfg::kBoardY + y};
}

void Game::setupDemoScene()
{
    snake_.setDemoBody({{5, 13}, {6, 13}, {7, 13}, {8, 13}, {8, 12}, {8, 11}, {9, 11}, {10, 11},
                        {11, 11}, {11, 12}, {11, 13}, {12, 13}, {13, 13}, {14, 13}, {15, 13},
                        {16, 13}, {16, 12}, {16, 11}, {17, 11}});
    food_ = {19, 5};
    bonus_.reset();
}

void Game::render(sf::RenderTarget& target)
{
    drawBackground(target);
    drawBoard(target);
    drawFood(target);
    drawSnake(target);
    drawParticles(target);
    drawFloatingTexts(target);

    drawHeader(target);
    drawHud(target);
    drawFooter(target);

    if (state_ == State::Menu)
        drawMenu(target);
    else if (state_ == State::Paused)
        drawPause(target);
    else if (state_ == State::GameOver)
        drawGameOver(target);

    drawScanlines(target);
}

bool Game::renderScreenshot(const std::filesystem::path& output, bool gameplayScene)
{
    sf::RenderTexture target;
    if (!target.resize({cfg::kWindowWidth, cfg::kWindowHeight}))
        return false;

    const State      savedState        = state_;
    const Mode       savedMode         = mode_;
    const Difficulty savedDifficulty   = difficulty_;
    const int        savedScore        = score_;
    const int        savedCombo        = combo_;
    const int        savedFoods        = foodsEaten_;
    const float      savedTime         = time_;
    const float      savedAccumulator  = stepAccumulator_;
    const Cell       savedFood         = food_;
    const auto       savedBonus        = bonus_;
    const auto       savedBody         = snake_.body();

    if (gameplayScene)
    {
        state_            = State::Playing;
        mode_             = Mode::Walls;
        difficulty_       = Difficulty::Classic;
        score_            = 1240;
        combo_            = 3;
        foodsEaten_       = 12;
        time_             = 3.2f;
        stepAccumulator_  = 0.f;
        snake_.setDemoBody({{14, 9}, {13, 9}, {12, 9}, {11, 9}, {11, 10}, {11, 11}, {12, 11},
                            {13, 11}, {14, 11}, {15, 11}});
        food_  = {18, 6};
        bonus_ = BonusFood{{7, 14}, 6.2f, 9.f};
    }
    else
    {
        state_ = State::Menu;
        setupDemoScene();
    }

    target.clear(cfg::kBg);
    render(target);
    target.display();

    const bool saved = target.getTexture().copyToImage().saveToFile(output);

    state_           = savedState;
    mode_            = savedMode;
    difficulty_      = savedDifficulty;
    score_           = savedScore;
    combo_           = savedCombo;
    foodsEaten_      = savedFoods;
    time_            = savedTime;
    stepAccumulator_ = savedAccumulator;
    food_            = savedFood;
    bonus_           = savedBonus;
    snake_.setDemoBody(savedBody);

    return saved;
}
