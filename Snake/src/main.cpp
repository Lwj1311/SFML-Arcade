#include "Game.hpp"

#include <filesystem>
#include <iostream>
#include <string_view>
#include <system_error>

int main(int argc, char** argv)
{
    std::filesystem::path executableDirectory;
    if (argc > 0 && argv[0] != nullptr && *argv[0] != '\0')
    {
        std::error_code error;
        executableDirectory = std::filesystem::absolute(argv[0], error).parent_path();
        if (error)
            executableDirectory = std::filesystem::current_path(error);
    }
    else
    {
        executableDirectory = std::filesystem::current_path();
    }

    bool headless = false;
    std::filesystem::path screenshotPath;
    for (int i = 1; i < argc; ++i)
    {
        const std::string_view argument = argv[i];
        if (argument == "--headless")
            headless = true;
        else if (argument == "--screenshot" && i + 1 < argc)
        {
            screenshotPath = argv[++i];
            headless = true;
        }
    }

    try
    {
        Game game(executableDirectory, headless);
        if (!screenshotPath.empty())
            return game.renderScreenshot(screenshotPath, true) ? 0 : 1;
        if (!headless)
            game.run();
    }
    catch (const std::exception& exception)
    {
        std::cerr << "Fatal error: " << exception.what() << '\n';
        return 1;
    }

    return 0;
}
