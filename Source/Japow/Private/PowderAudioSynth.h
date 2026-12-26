#pragma once

#include <cstdint>

namespace JapowSim
{
struct SkiMotion;
class SnowField;

// Single producer. Collect contacts at physics rate and render on the same thread.
class PowderAudioSynth
{
public:
    static constexpr int SampleRate = 48000;
    static constexpr int Channels = 2;
    static constexpr int BlockFrames = SampleRate / 100;
    using Block = std::int16_t[BlockFrames * Channels];

    void Advance(const SkiMotion& motion, const SnowField& snow, float stepSeconds);
    void Render(Block& stereo);

private:
    struct Voice
    {
        float washTarget = 0.f, hissTarget = 0.f;
        float wash = 0.f, hiss = 0.f;
        float impact = 0.f, tap = 0.f;
        float low = 0.f, mid = 0.f, high = 0.f;
    };
    Voice voices[Channels];
    std::uint32_t noise = 0x4c1d2e37u;
    float windTarget = 0.f, wind = 0.f;
    float previousLoss = -1.f;
    bool planted = false;
};
}
