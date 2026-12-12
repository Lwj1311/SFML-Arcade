#include "SoundBank.hpp"

#include <SFML/Audio/SoundChannel.hpp>

#include <algorithm>
#include <cmath>
#include <exception>
#include <numbers>
#include <vector>

namespace
{
constexpr unsigned int kSampleRate = 44100;
constexpr float        kPi         = std::numbers::pi_v<float>;

float note(float t, float start, float duration, float frequency, float amplitude)
{
    const float local = t - start;
    if (local < 0.f || local > duration)
        return 0.f;

    const float attack  = 1.f - std::exp(-local * 120.f);
    const float release = std::exp(-local * (4.5f / duration));
    const float wave    = std::sin(2.f * kPi * frequency * local) +
                       0.28f * std::sin(2.f * kPi * frequency * 2.f * local) +
                       0.10f * std::sin(2.f * kPi * frequency * 3.f * local);
    return wave * attack * release * amplitude;
}

float softNoise(float t)
{
    const float a = std::sin(t * 12731.7f) * 43758.5453f;
    const float b = std::sin(t * 39119.1f) * 11943.217f;
    return ((a - std::floor(a)) + (b - std::floor(b))) - 1.f;
}
} // namespace

SoundBank::SoundBank(bool enabled)
{
    if (!enabled)
        return;

    try
    {
        eat_ = makeBuffer(0.16f, [](float t) {
            return note(t, 0.00f, 0.09f, 880.f, 0.38f) +
                   note(t, 0.055f, 0.10f, 1320.f, 0.28f);
        });

        golden_ = makeBuffer(0.47f, [](float t) {
            return note(t, 0.00f, 0.11f, 660.f, 0.25f) +
                   note(t, 0.075f, 0.11f, 880.f, 0.25f) +
                   note(t, 0.150f, 0.12f, 1108.f, 0.25f) +
                   note(t, 0.225f, 0.22f, 1479.f, 0.28f);
        });

        death_ = makeBuffer(0.62f, [](float t) {
            const float frequency = 55.f + 360.f * std::exp(-2.6f * t);
            const float body      = std::sin(2.f * kPi * frequency * t);
            const float edge      = std::sin(2.f * kPi * frequency * 1.5f * t) * 0.25f;
            const float noise     = softNoise(t) * 0.10f;
            const float envelope  = std::exp(-2.1f * t) * (1.f - std::exp(-t * 90.f));
            return (body + edge + noise) * envelope * 0.45f;
        });

        click_ = makeBuffer(0.055f, [](float t) {
            return note(t, 0.f, 0.05f, 620.f, 0.22f);
        });

        pause_ = makeBuffer(0.18f, [](float t) {
            return note(t, 0.f, 0.08f, 440.f, 0.25f) +
                   note(t, 0.07f, 0.09f, 300.f, 0.22f);
        });

        start_ = makeBuffer(0.42f, [](float t) {
            return note(t, 0.00f, 0.10f, 392.f, 0.24f) +
                   note(t, 0.07f, 0.10f, 523.f, 0.24f) +
                   note(t, 0.14f, 0.10f, 659.f, 0.24f) +
                   note(t, 0.21f, 0.18f, 784.f, 0.26f);
        });

        const sf::SoundBuffer* seed = nullptr;
        for (const Buffer* candidate : {&eat_, &golden_, &death_, &click_, &pause_, &start_})
        {
            if (*candidate)
            {
                seed = &**candidate;
                break;
            }
        }

        if (!seed)
            return;

        for (int i = 0; i < 12; ++i)
        {
            auto voice = std::make_unique<sf::Sound>(*seed);
            voice->setVolume(55.f);
            voices_.push_back(std::move(voice));
        }
        ready_ = true;
    }
    catch (const std::exception&)
    {
        voices_.clear();
        ready_ = false;
    }
}

SoundBank::~SoundBank() = default;

SoundBank::Buffer SoundBank::makeBuffer(float seconds, const std::function<float(float)>& sampleFunction)
{
    try
    {
        const auto sampleCount = static_cast<std::size_t>(seconds * static_cast<float>(kSampleRate));
        std::vector<std::int16_t> samples(sampleCount);

        for (std::size_t i = 0; i < sampleCount; ++i)
        {
            const float t = static_cast<float>(i) / static_cast<float>(kSampleRate);
            float       value = sampleFunction(t);
            value = std::clamp(value, -1.f, 1.f);
            samples[i] = static_cast<std::int16_t>(value * 32767.f);
        }

        const std::vector<sf::SoundChannel> channelMap{sf::SoundChannel::Mono};
        return sf::SoundBuffer(samples.data(),
                               static_cast<std::uint64_t>(samples.size()),
                               1,
                               kSampleRate,
                               channelMap);
    }
    catch (const std::exception&)
    {
        return std::nullopt;
    }
}

void SoundBank::toggleMute()
{
    setMuted(!muted_);
}

void SoundBank::setMuted(bool muted)
{
    muted_ = muted;
    if (muted_)
    {
        for (auto& voice : voices_)
            voice->stop();
    }
}

void SoundBank::play(sf::SoundBuffer& buffer, float pitch, float volume)
{
    if (!ready_ || muted_)
        return;

    for (auto& voice : voices_)
    {
        if (voice->getStatus() == sf::SoundSource::Status::Stopped)
        {
            voice->setBuffer(buffer);
            voice->setPitch(pitch);
            voice->setVolume(volume);
            voice->play();
            return;
        }
    }

    if (!voices_.empty())
    {
        voices_.front()->stop();
        voices_.front()->setBuffer(buffer);
        voices_.front()->setPitch(pitch);
        voices_.front()->setVolume(volume);
        voices_.front()->play();
    }
}

void SoundBank::playEat(int combo)
{
    if (eat_)
        play(*eat_, 1.f + std::min(combo, 8) * 0.045f);
}

void SoundBank::playGolden()
{
    if (golden_)
        play(*golden_, 1.f, 70.f);
}

void SoundBank::playDeath()
{
    if (death_)
        play(*death_, 0.92f, 75.f);
}

void SoundBank::playClick()
{
    if (click_)
        play(*click_, 1.f, 40.f);
}

void SoundBank::playPause()
{
    if (pause_)
        play(*pause_, 1.f, 45.f);
}

void SoundBank::playStart()
{
    if (start_)
        play(*start_, 1.f, 50.f);
}
