#pragma once

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>

#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

// 统一管理贴图、音效与字体，并做音频声部复用
class AssetManager
{
public:
    explicit AssetManager(std::filesystem::path root);

    const std::filesystem::path& root() const { return m_root; }

    const sf::Texture& texture(const std::string& name) const;
    const sf::SoundBuffer& sound(const std::string& name) const;
    const sf::Font& uiFont() const { return m_uiFont; }
    const sf::Font& titleFont() const { return m_titleFont; }

    void play(const std::string& name, float volume = 80.f, float pitch = 1.f);
    void setMuted(bool muted) { m_muted = muted; }
    bool isMuted() const { return m_muted; }

private:
    void loadFonts();

    std::filesystem::path m_root;
    mutable std::unordered_map<std::string, sf::Texture> m_textures;
    mutable std::unordered_map<std::string, sf::SoundBuffer> m_soundBuffers;

    sf::Font m_uiFont;
    sf::Font m_titleFont;

    mutable std::vector<std::unique_ptr<sf::Sound>> m_voices;
    bool m_muted = false;
};
