#include "Core/GameState.hpp"
#include "Core/SaveGame.hpp"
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
    bool                                 headless = false;
    std::optional<std::filesystem::path> screenshot;
    std::string                          walk;    // e.g. "RRDDLL", applied before the first frame
    int                                  frames = 0;  // >0: quit after N rendered frames
    bool                                 dump = false;  // print the floor grid, then exit
    bool                                 fresh = false;  // ignore an existing save on startup
    bool                                 resume = false;  // load the save even in headless/dump runs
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
        else if (argument == "--fresh")
            options.fresh = true;
        else if (argument == "--resume")
            options.resume = true;
        else
            std::cout << "Ignoring unknown argument: " << argument << '\n';
    }
    return options;
}

// Assets live next to the executable (copied by POST_BUILD); the fallback
// keeps a raw build-tree run working when the copy has not happened yet.
std::filesystem::path resolveAssetsDirectory(const std::filesystem::path& exeDir)
{
    const std::filesystem::path candidates[] = {
        exeDir / "assets",
        exeDir / ".." / ".." / ".." / "assets",
    };
    for (const auto& candidate : candidates)
    {
        std::error_code error;
        if (std::filesystem::exists(candidate / "data", error))
            return candidate;
    }
    return exeDir / "assets";
}

// One keypress == one turn. Every rule lives in Core; this only translates keys.
void applyWalk(mt::GameState& state, std::string_view walk)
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
        state.move(delta);
    }
}

void printBoard(const mt::GameState& state)
{
    const mt::Level& level = state.level();
    const mt::Player& hero = state.player();
    std::cout << "floor " << state.floor() << "  hp " << hero.hp << "  atk " << hero.atk
              << "  def " << hero.def << "  gold " << hero.gold << '\n';

    for (int y = 0; y < mt::kGridHeight; ++y)
    {
        std::string row;
        for (int x = 0; x < mt::kGridWidth; ++x)
        {
            const mt::Tile& tile = level.tileAt({x, y});
            char            glyph = '.';
            switch (tile.terrain)
            {
                case mt::Terrain::Wall:
                    glyph = '#';
                    break;
                case mt::Terrain::StairsUp:
                    glyph = 'S';
                    break;
                case mt::Terrain::StairsDown:
                    glyph = 'D';
                    break;
                case mt::Terrain::DoorYellow:
                    glyph = 'Y';
                    break;
                case mt::Terrain::DoorBlue:
                    glyph = 'B';
                    break;
                case mt::Terrain::DoorRed:
                    glyph = 'R';
                    break;
                default:
                    glyph = '.';
                    break;
            }

            if (const mt::Entity* entity = level.entity(tile.entity))
            {
                switch (entity->kind)
                {
                    case mt::EntityKind::Monster:
                        glyph = 'M';
                        break;
                    case mt::EntityKind::Item:
                        glyph = 'i';
                        break;
                    case mt::EntityKind::Npc:
                        glyph = 'N';
                        break;
                }
            }

            if (hero.position == mt::Vec2i{x, y})
                glyph = '@';
            row += glyph;
        }
        std::cout << row << '\n';
    }
}

void render(sf::RenderTarget&       target,
            const mt::GameState&    state,
            const mt::TileRenderer& tiles,
            const mt::HudRenderer&  hud)
{
    target.clear(mt::layout::palette::kBackground);
    tiles.draw(target, state.level(), state.player());
    hud.draw(target, state.player(), state.floor(), state.message());
}

// Aspect-fit the fixed logical resolution into whatever the window became.
sf::View letterboxView(sf::Vector2u windowSize)
{
    sf::View view(sf::FloatRect({0.f, 0.f},
                                {static_cast<float>(mt::layout::kWindowWidth),
                                 static_cast<float>(mt::layout::kWindowHeight)}));

    if (windowSize.x == 0 || windowSize.y == 0)
        return view;

    const float windowAspect =
        static_cast<float>(windowSize.x) / static_cast<float>(windowSize.y);
    const float logicalAspect =
        static_cast<float>(mt::layout::kWindowWidth) / static_cast<float>(mt::layout::kWindowHeight);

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
                    const mt::GameState&         state,
                    const mt::TileRenderer&      tiles,
                    const mt::HudRenderer&       hud)
{
    sf::RenderTexture offscreen;
    if (!offscreen.resize({mt::layout::kWindowWidth, mt::layout::kWindowHeight}))
    {
        std::cerr << "Failed to create the offscreen render target\n";
        return false;
    }

    render(offscreen, state, tiles, hud);
    offscreen.display();

    const sf::Image image = offscreen.getTexture().copyToImage();
    if (!image.saveToFile(path))
    {
        std::cerr << "Failed to save screenshot to " << path.string() << '\n';
        return false;
    }
    return true;
}

}  // namespace

int main(int argc, char** argv)
{
    const Options options = parseOptions(argc, argv);
    const auto    exeDir  = executableDirectory(argc, argv);
    const auto    assets  = resolveAssetsDirectory(exeDir);

    mt::GameState state;
    std::string   error;
    if (!state.init(assets, error))
    {
        std::cerr << "初始化失败: " << error << '\n';
        return 1;
    }

    // 存档放在可执行文件旁边的 saves/（build 目录本身被 gitignore 忽略）；
    // 仓库里的 assets 只放只读内容，不写运行时文件。
    const auto savePath = exeDir / "saves" / "magictower-save.json";

    if (!options.fresh && (options.resume || (!options.headless && !options.dump)) &&
        mt::saveFileExists(savePath))
    {
        std::string saveError;
        if (mt::loadGame(state, savePath, saveError))
            std::cout << "继续存档: 第 " << state.floor() << " 层\n";
        else
            std::cerr << "读档失败: " << saveError << '\n';
    }

    const auto autosave = [&]() {
        std::string saveError;
        if (!mt::saveGame(state, savePath, saveError))
            std::cerr << "存档失败: " << saveError << '\n';
    };

    mt::TileRenderer tiles;
    mt::HudRenderer  hud;
    const auto       fontPath = assets / "fonts" / "ZCOOLQingKeHuangYou-Regular.ttf";
    if (!hud.loadFont(fontPath))
        std::cerr << "Font failed to load: " << fontPath.string() << '\n';

    if (!options.walk.empty())
        applyWalk(state, options.walk);

    if (options.dump)
    {
        printBoard(state);
        return 0;
    }

    if (options.headless)
    {
        // Rendering through a context detaches stdio on Windows, so report
        // before drawing (see magictower-architecture).
        std::cout << "Headless run: floor " << state.floor() << ", hero at ("
                  << state.player().position.x << ", " << state.player().position.y
                  << "), hp " << state.player().hp << ", msg: " << state.message() << '\n';
        if (!options.screenshot)
            return 0;
        return saveScreenshot(*options.screenshot, state, tiles, hud) ? 0 : 1;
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
                autosave();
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
                bool      handled = true;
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
                        state.resetToSpawn();
                        break;
                    case Key::F5:
                        autosave();
                        break;
                    case Key::F9:
                    {
                        std::string saveError;
                        if (!mt::loadGame(state, savePath, saveError))
                            std::cerr << "读档失败: " << saveError << '\n';
                        break;
                    }
                    case Key::Escape:
                        autosave();
                        window.close();
                        break;
                    default:
                        handled = false;
                        break;
                }
                if (handled && delta != mt::Vec2i{})
                {
                    const mt::MoveReport report = state.move(delta);
                    if (report.floorChanged)
                        autosave();
                }
            }
        }

        render(window, state, tiles, hud);
        window.display();

        ++renderedFrames;
        if (options.frames > 0 && renderedFrames >= options.frames)
            window.close();
    }

    return 0;
}