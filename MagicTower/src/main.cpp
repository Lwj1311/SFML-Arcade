#include "Core/Level.hpp"
#include "Core/Player.hpp"
#include "View/HudRenderer.hpp"
#include "View/Layout.hpp"
#include "View/TileRenderer.hpp"

#include <SFML/Graphics.hpp>

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>

namespace {

struct Options
{
    bool                  headless = false;
    std::optional<std::filesystem::path> screenshot;
    std::string           walk;      // e.g. "RRDDLL" -- applied before the first frame
    int                   frames = 0;  // >0: quit after N rendered frames
    bool                  dump = false;  // print the terrain grid, then exit
};

std::filesystem::path executableDirectory(int argc, char** argv)
{
    if (argc > 0 && argv[0] != nullptr && *argv[0] != '\0')
    {
        std::error_code       error;
        std::filesystem::path directory = std::filesystem::absolute(argv[0], error).parent_path();
        if (!error)
            return directory;
    }
    std::error_code error;
    return std::filesystem::current_path(error);
}

Options parseOptions(int argc, char** argv)
{
    Options options;
    for (int i = 1; i < argc; ++i)
    {
        const std::string_view argument = argv[i];
        if (argument == "--headless")
            options.headless = true;
        else if (argument == "--screenshot" && i + 1 < argc)
        {
            options.screenshot = argv[++i];
            options.headless   = true;
        }
        else if (argument == "--walk" && i + 1 < argc)
            options.walk = argv[++i];
        else if (argument == "--frames" && i + 1 < argc)
            options.frames = std::atoi(argv[++i]);
        else if (argument == "--dump")
            options.dump = true;
        else
            std::cout << "Ignoring unknown argument: " << argument << '\n';
    }
    return options;
}

// One keypress == one turn. Interaction dispatch (doors, items, battles)
// replaces the body of Player::tryMove in M1; the call site stays identical.
void applyWalkTimeline(mt::Player& player, const mt::Level& level, std::string_view walk)
{
    for (const char step : walk)
    {
        mt::Vec2i delta{};
        switch (step)
        {
            case 'L':
            case 'l':
                delta = {-1, 0};
                break;
            case 'R':
            case 'r':
                delta = {1, 0};
                break;
            case 'U':
            case 'u':
                delta = {0, -1};
                break;
            case 'D':
            case 'd':
                delta = {0, 1};
                break;
            default:
                continue;
        }
        player.tryMove(level, delta);
    }
}

std::filesystem::path findFont(const std::filesystem::path& exeDir)
{
    const std::filesystem::path candidates[] = {
        exeDir / "assets" / "fonts" / "ZCOOLQingKeHuangYou-Regular.ttf",
        exeDir / ".." / ".." / ".." / "assets" / "fonts" / "ZCOOLQingKeHuangYou-Regular.ttf",
    };
    for (const auto& candidate : candidates)
    {
        std::error_code error;
        if (std::filesystem::exists(candidate, error))
            return candidate;
    }
    return {};
}

void render(sf::RenderTarget&     target,
            const mt::Level&      level,
            const mt::Player&     player,
            const mt::TileRenderer& tiles,
            const mt::HudRenderer&  hud,
            int                   floor)
{
    target.clear(mt::layout::palette::kBackground);
    tiles.draw(target, level, player);
    hud.draw(target, player, floor);
}

// Aspect-fit the fixed logical resolution into whatever the window became.
sf::View letterboxView(sf::Vector2u windowSize)
{
    sf::View view(sf::FloatRect({0.f, 0.f},
                                {static_cast<float>(mt::layout::kWindowWidth),
                                 static_cast<float>(mt::layout::kWindowHeight)}));

    if (windowSize.x == 0 || windowSize.y == 0)
        return view;

    const float windowAspect  = static_cast<float>(windowSize.x) / static_cast<float>(windowSize.y);
    const float logicalAspect = static_cast<float>(mt::layout::kWindowWidth) /
                                static_cast<float>(mt::layout::kWindowHeight);

    if (windowAspect > logicalAspect)
    {
        const float width = logicalAspect / windowAspect;
        view.setViewport(sf::FloatRect({(1.f - width) / 2.f, 0.f}, {width, 1.f}));
    }
    else
    {
        const float height = windowAspect / logicalAspect;
        view.setViewport(sf::FloatRect({0.f, (1.f - height) / 2.f}, {1.f, height}));
    }
    return view;
}

bool saveScreenshot(const std::filesystem::path& path,
                    const mt::Level&             level,
                    const mt::Player&            player,
                    const mt::TileRenderer&      tiles,
                    const mt::HudRenderer&       hud,
                    int                          floor)
{
    sf::RenderTexture offscreen;
    if (!offscreen.resize({mt::layout::kWindowWidth, mt::layout::kWindowHeight}))
    {
        std::cerr << "Failed to create the offscreen render target\n";
        return false;
    }

    render(offscreen, level, player, tiles, hud, floor);
    offscreen.display();

    const sf::Image image = offscreen.getTexture().copyToImage();
    if (!image.saveToFile(path))
    {
        std::cerr << "Failed to save screenshot to " << path.string() << '\n';
        return false;
    }
    std::cout << "Screenshot written to " << path.string() << '\n';
    return true;
}

}  // namespace

int main(int argc, char** argv)
{
    const Options options   = parseOptions(argc, argv);
    const auto    exeDir    = executableDirectory(argc, argv);

    mt::Level  level  = mt::Level::demo();
    mt::Player player;
    player.placeAt(level.spawn());

    mt::TileRenderer tiles;
    mt::HudRenderer  hud;
    const auto fontPath = findFont(exeDir);
    if (!fontPath.empty())
    {
        if (!hud.loadFont(fontPath))
            std::cerr << "Font present but failed to load: " << fontPath.string() << '\n';
    }
    else
    {
        std::cerr << "Font not found next to the executable; text will be skipped\n";
    }

    constexpr int kFloor = 1;

    if (!options.walk.empty())
        applyWalkTimeline(player, level, options.walk);

    if (options.dump)
    {
        for (int y = 0; y < mt::kGridHeight; ++y)
        {
            std::string row;
            for (int x = 0; x < mt::kGridWidth; ++x)
            {
                if (player.position == mt::Vec2i{x, y})
                    row += '@';
                else
                    row += level.tileAt({x, y}).terrain == mt::Terrain::Wall ? '#' : '.';
            }
            std::cout << row << '\n';
        }
        std::cout << "hero (" << player.position.x << ", " << player.position.y << ")\n";
        return 0;
    }

    if (options.headless)
    {
        // Note: rendering through a RenderTexture makes the process lose its
        // stdio handles on Windows, so save first and report afterwards.
        const bool saved = !options.screenshot ||
                           saveScreenshot(*options.screenshot, level, player, tiles, hud, kFloor);
        std::cout << "Headless run: hero at (" << player.position.x << ", " << player.position.y
                  << ")\n";
        return saved ? 0 : 1;
    }

    constexpr std::string_view kTitle = "魔塔 50 层";
    sf::RenderWindow window(sf::VideoMode({mt::layout::kWindowWidth, mt::layout::kWindowHeight}),
                            sf::String::fromUtf8(kTitle.begin(), kTitle.end()),
                            sf::Style::Default);
    window.setFramerateLimit(60);
    window.setView(letterboxView(window.getSize()));

    int renderedFrames = 0;

    while (window.isOpen())
    {
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                window.close();
            }
            else if (const auto* resized = event->getIf<sf::Event::Resized>())
            {
                window.setView(letterboxView(resized->size));
            }
            else if (const auto* key = event->getIf<sf::Event::KeyPressed>())
            {
                using Key = sf::Keyboard::Key;
                mt::Vec2i delta{};
                switch (key->code)
                {
                    case Key::Left:
                    case Key::A:
                        delta = {-1, 0};
                        break;
                    case Key::Right:
                    case Key::D:
                        delta = {1, 0};
                        break;
                    case Key::Up:
                    case Key::W:
                        delta = {0, -1};
                        break;
                    case Key::Down:
                    case Key::S:
                        delta = {0, 1};
                        break;
                    case Key::R:
                        player.placeAt(level.spawn());
                        break;
                    case Key::Escape:
                        window.close();
                        break;
                    default:
                        break;
                }
                if (delta != mt::Vec2i{})
                    player.tryMove(level, delta);
            }
        }

        render(window, level, player, tiles, hud, kFloor);
        window.display();

        ++renderedFrames;
        if (options.frames > 0 && renderedFrames >= options.frames)
        {
            std::cout << "Rendered " << renderedFrames << " frame(s), hero at ("
                      << player.position.x << ", " << player.position.y << ")\n";
            window.close();
        }
    }

    return 0;
}