#pragma once

#include <SFML/Audio/Sound.hpp>
#include <SFML/Audio/SoundBuffer.hpp>

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

class SoundBank
{
public:
    explicit SoundBank(bool enabled);
    ~SoundBank();

    [[nodiscard]] bool ready() const { return ready_; }
    [[nodiscard]] bool muted() const { return muted_; }

    void toggleMute();
    void setMuted(bool muted);

    void playEat(int combo);
    void playGolden();
    void playDeath();
    void playClick();
    void playPause();
    void playStart();

private:
    using Buffer = std::optional<sf::SoundBuffer>;

    static Buffer makeBuffer(float seconds, const std::function<float(float)>& sampleFunction);

    void play(sf::SoundBuffer& buffer, float pitch = 1.f, float volume = 55.f);

    Buffer eat_;
    Buffer golden_;
    Buffer death_;
    Buffer click_;
    Buffer pause_;
    Buffer start_;

    std::vector<std::unique_ptr<sf::Sound>> voices_;
    bool                                    ready_ = false;
    bool                                    muted_ = false;
};
