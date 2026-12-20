#include "PowderAudioSynth.h"
#include "SkiMotion.h"
#include "SnowField.h"

#include <algorithm>
#include <cmath>

namespace JapowSim
{
namespace
{
float AudioLevel(float value)
{
    return std::isfinite(value) ? std::clamp(value, 0.f, 1.f) : 0.f;
}
}

void PowderAudioSynth::Advance(const SkiMotion& motion, const SnowField& snow, float stepSeconds)
{
    const float speed = AudioLevel(motion.speed / 20.f);
    windTarget = 0.32f * speed;

    // snowLoss is cumulative work in joules. Only new work feeds the grain.
    const bool hasPrevious = previousLoss >= 0.f;
    const float power = hasPrevious && stepSeconds > 0.f
        ? AudioLevel((motion.snowLoss - previousLoss) / (3200.f * stepSeconds)) : 0.f;
    const bool plant = hasPrevious && motion.pole.planted && !planted;
    previousLoss = motion.snowLoss;
    planted = motion.pole.planted;

    for (int side = 0; side < Channels; ++side)
    {
        auto& voice = voices[side];
        const auto& ski = motion.skis[side];
        const float contact = std::sqrt(speed * AudioLevel(ski.load / 650.f));
        const float sink = AudioLevel(ski.sink / 0.45f);
        const float edge = AudioLevel(std::abs(ski.edge) / 0.8f);
        // Estimate shear power per ski. A pivot with little resistance
        // should stay quiet even when the other ski is scrubbing hard.
        const float slipSpeed = motion.speed * std::sin(ski.slip);
        const float shear = std::sqrt(AudioLevel(ski.lateral * slipSpeed / 1600.f));
        const auto surface = snow.Sample(motion.x + ski.offsetX, motion.y + ski.offsetY);
        // Denser snow adds weight to the wash. Free water damps the
        // bright edge noise independently of packing or ski load.
        const float dense = AudioLevel((surface.density - 40.f) / 200.f);
        const float wet = AudioLevel(surface.water / 0.04f);
        voice.washTarget = contact * (1.f + 0.35f * dense) * (0.12f + 0.16f * sink + 0.19f * power);
        voice.hissTarget = contact * (1.f - 0.65f * wet) * (1.f - 0.85f * sink)
                         * (0.03f + 0.10f * edge + 0.35f * shear);

        // Retain short contacts even when several physics steps precede a refill.
        const float closing = side == 0 ? motion.leftSinkRate : motion.rightSinkRate;
        const float hit = contact * AudioLevel((closing - 0.5f) / 3.f);
        voice.impact = (std::max)(voice.impact, hit);
        if (plant && motion.pole.side == side)
        {
            voice.tap = 0.36f;
        }
    }
}

void PowderAudioSynth::Render(Block& stereo)
{
    for (int frame = 0; frame < BlockFrames; ++frame)
    {
        wind += 0.0005f * (windTarget - wind);
        float snow[Channels];
        for (int side = 0; side < Channels; ++side)
        {
            auto& voice = voices[side];
            noise ^= noise << 13;
            noise ^= noise >> 17;
            noise ^= noise << 5;
            const float white = static_cast<float>(noise >> 8) / 8388608.f - 1.f;
            // Split the same noise into air, displaced powder and a brighter edge.
            voice.low += 0.018f * (white - voice.low);
            voice.mid += 0.11f * (white - voice.mid);
            voice.high += 0.55f * (white - voice.high);
            voice.wash += 0.002f * (voice.washTarget - voice.wash);
            voice.hiss += 0.002f * (voice.hissTarget - voice.hiss);
            snow[side] = wind * voice.low
                       + (voice.wash + voice.impact) * (voice.mid - voice.low)
                       + (voice.hiss + voice.tap) * (voice.high - voice.mid);
            voice.impact = voice.impact > 0.00001f ? voice.impact * 0.99965f : 0.f;
            voice.tap = voice.tap > 0.00001f ? voice.tap * 0.998f : 0.f;
        }
        // Bleed some of each ski to the opposite ear.
        for (int side = 0; side < Channels; ++side)
        {
            const float mix = 0.72f * snow[side] + 0.28f * snow[1 - side];
            stereo[frame * Channels + side] = static_cast<std::int16_t>(32767.f * std::clamp(mix, -1.f, 1.f));
        }
    }
}
}
