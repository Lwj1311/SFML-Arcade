#include "AssetManager.hpp"

#include <array>
#include <fstream>

namespace
{
bool loadFont(sf::Font& font, const std::filesystem::path& path)
{
    std::error_code ec;
    if (!std::filesystem::exists(path, ec))
        return false;
    return font.openFromFile(path);
}

void writeLog(const std::string& message)
{
    std::ofstream log("error_log.txt", std::ios::app);
    log << message << '\n';
}
} // namespace

AssetManager::AssetManager(std::filesystem::path root) : m_root(std::move(root))
{
    loadFonts();
}

void AssetManager::loadFonts()
{
    // 中文 UI 字体：优先资源目录，其次系统字体
    const std::array<std::filesystem::path, 7> uiCandidates = {
        m_root / "fonts" / "msyh.ttc",
        "C:/Windows/Fonts/msyh.ttc",
        "C:/Windows/Fonts/msyh.ttf",
        "C:/Windows/Fonts/simhei.ttf",
        "C:/Windows/Fonts/Deng.ttf",
        "C:/Windows/Fonts/simsun.ttc",
        m_root / "fonts" / "zombiecontrol.ttf",
    };

    for (const auto& path : uiCandidates)
    {
        if (loadFont(m_uiFont, path))
            break;
    }

    // 标题/数字使用像素字体
    if (!loadFont(m_titleFont, m_root / "fonts" / "zombiecontrol.ttf"))
    {
        writeLog("[AssetManager] 未找到 zombiecontrol.ttf，标题将使用系统字体");
        m_titleFont = m_uiFont;
    }
}

const sf::Texture& AssetManager::texture(const std::string& name) const
{
    if (const auto it = m_textures.find(name); it != m_textures.end())
        return it->second;

    sf::Texture texture;
    const std::filesystem::path path = m_root / "graphics" / (name + ".png");
    if (!texture.loadFromFile(path))
    {
        writeLog("[AssetManager] 贴图加载失败: " + path.string());
        sf::Image fallback(sf::Vector2u{32, 32}, sf::Color(255, 0, 255));
        for (unsigned x = 0; x < 16; ++x)
            for (unsigned y = 0; y < 16; ++y)
                fallback.setPixel({x, y}, sf::Color(30, 30, 30));
        (void)texture.loadFromImage(fallback);
    }
    texture.setSmooth(false);

    return m_textures.emplace(name, std::move(texture)).first->second;
}

const sf::SoundBuffer& AssetManager::sound(const std::string& name) const
{
    if (const auto it = m_soundBuffers.find(name); it != m_soundBuffers.end())
        return it->second;

    sf::SoundBuffer buffer;
    const std::filesystem::path path = m_root / "sound" / (name + ".wav");
    if (!buffer.loadFromFile(path))
        writeLog("[AssetManager] 音效加载失败: " + path.string());

    return m_soundBuffers.emplace(name, std::move(buffer)).first->second;
}

void AssetManager::play(const std::string& name, float volume, float pitch)
{
    if (m_muted)
        return;

    const sf::SoundBuffer& buffer = sound(name);
    if (buffer.getSampleCount() == 0)
        return;

    sf::Sound* voice = nullptr;
    for (const auto& candidate : m_voices)
    {
        if (candidate->getStatus() == sf::SoundSource::Status::Stopped)
        {
            voice = candidate.get();
            break;
        }
    }

    if (!voice)
    {
        if (m_voices.size() >= 24)
            return;
        m_voices.push_back(std::make_unique<sf::Sound>(buffer));
        voice = m_voices.back().get();
    }

    voice->setBuffer(buffer);
    voice->setVolume(volume);
    voice->setPitch(pitch);
    voice->play();
}
