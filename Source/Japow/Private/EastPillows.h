#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace JapowSim
{
// In slope-local metres. Height is the snow rise above the bake at (x,y).
// Sample Undisturbed at the rim and foot to anchor rock to the same surface.
struct EastPillow
{
    float x, y, radius, height;
};

inline constexpr std::array<EastPillow, 11> EastPillows{{
    {357.f, 361.2f, 6.1f, 1.24f},
    {373.f, 358.1f, 6.6f, 1.32f},
    {390.f, 362.5f, 7.2f, 1.46f},
    {406.f, 357.5f, 6.4f, 1.23f},
    {424.f, 361.7f, 6.7f, 1.59f},
    {441.f, 357.2f, 7.1f, 1.39f},
    {458.f, 361.5f, 6.2f, 1.48f},
    {474.f, 358.3f, 6.6f, 1.29f},
    {492.f, 362.1f, 7.3f, 1.58f},
    {509.f, 357.4f, 6.8f, 1.36f},
    {526.f, 361.9f, 6.5f, 1.44f},
}};

// Secondary caps sit in broken tiers on both sides of the stairway. The
// far-right edge leaves a passage behind the stacks near y=376.
inline constexpr std::array<EastPillow, 44> EastPillowFlanks{{
    {351.f, 350.3f, 5.8f, 2.1f}, {359.f, 352.4f, 4.9f, 2.8f},
    {352.f, 368.5f, 5.0f, 2.3f}, {360.f, 369.5f, 4.3f, 1.7f},
    {366.f, 350.5f, 5.5f, 1.9f}, {375.f, 351.1f, 5.2f, 2.4f},
    {368.f, 367.9f, 4.8f, 2.6f}, {377.f, 368.6f, 5.4f, 2.1f},
    {383.f, 351.9f, 5.3f, 2.8f}, {391.f, 349.5f, 5.9f, 2.2f},
    {385.f, 369.3f, 4.7f, 1.9f}, {393.f, 368.1f, 5.2f, 2.6f},
    {400.f, 350.1f, 5.6f, 2.5f}, {408.f, 351.6f, 5.5f, 2.1f},
    {401.f, 367.7f, 4.9f, 2.2f}, {409.f, 369.1f, 4.6f, 1.8f},
    {416.f, 352.1f, 4.7f, 1.7f}, {426.f, 350.5f, 6.2f, 2.8f},
    {417.f, 368.5f, 5.4f, 2.6f}, {426.f, 367.8f, 5.1f, 2.2f},
    {435.f, 350.6f, 5.7f, 2.5f}, {443.f, 352.2f, 4.9f, 1.9f},
    {434.f, 368.4f, 5.2f, 2.5f}, {442.f, 369.3f, 4.6f, 1.6f},
    {452.f, 351.2f, 5.3f, 2.2f}, {460.f, 349.8f, 6.1f, 2.9f},
    {451.f, 368.5f, 5.1f, 2.0f}, {459.f, 368.0f, 5.2f, 2.5f},
    {468.f, 350.4f, 5.1f, 1.9f}, {477.f, 351.9f, 5.2f, 2.6f},
    {467.f, 369.1f, 4.8f, 1.8f}, {476.f, 368.3f, 5.4f, 2.4f},
    {486.f, 350.8f, 5.7f, 2.8f}, {494.f, 351.5f, 5.0f, 2.0f},
    {485.f, 368.2f, 5.2f, 2.6f}, {494.f, 368.9f, 5.0f, 2.3f},
    {502.f, 349.9f, 6.1f, 2.5f}, {511.f, 351.2f, 5.7f, 2.8f},
    {502.f, 369.2f, 4.7f, 1.7f}, {510.f, 368.2f, 5.2f, 2.4f},
    {520.f, 352.2f, 4.9f, 1.9f}, {529.f, 350.2f, 5.9f, 2.5f},
    {519.f, 368.1f, 5.1f, 2.3f}, {528.f, 369.1f, 4.8f, 1.9f},
}};

inline bool OverlapsEastPillows(float x, float y, float size = 0.f)
{
    return x + size >= 336.f && x <= 548.f && y + size >= 342.f && y <= 375.f;
}

namespace EastStairs
{
inline float Smooth(float t)
{
    t = std::clamp(t, 0.f, 1.f);
    return t * t * (3.f - 2.f * t);
}

// Round over the ends of a constant grade, keeping the face pitch below
// vertical in world space. A cubic smoothstep alone would fold it backwards.
inline float Ramp(float t)
{
    constexpr float ease = .08f;
    if (t < ease)
    {
        return t * t / (2.f * ease * (1.f - ease));
    }
    if (t > 1.f - ease)
    {
        const float end = 1.f - t;
        return 1.f - end * end / (2.f * ease * (1.f - ease));
    }
    return (t - .5f * ease) / (1.f - ease);
}

inline float Shoulder(const EastPillow& cap, float y)
{
    // Wind loads the inside of each bend and peels back the outside rim.
    const float outside = cap.y > 360.f ? y - cap.y : cap.y - y;
    return Smooth(outside / cap.radius) + Smooth((-outside - 3.7f) / (cap.radius - 3.7f));
}

inline float Apron(const EastPillow& cap, float y)
{
    return Smooth((cap.radius + 2.8f - std::abs(y - cap.y)) / 4.f);
}

inline constexpr float LipRise = .82f;
inline constexpr float Landing = -2.1f;
}

inline float EastPillowRim(const EastPillow& cap, float y)
{
    return cap.x + 3.4f - 2.7f * EastStairs::Shoulder(cap, y);
}

inline float EastPillowFoot(const EastPillow& cap, float y)
{
    // After the 24 degree rotation, dx_world = dx*cos(24) + dz*sin(24).
    // A two-to-one descent gives a near-vertical front without an overfold.
    return EastPillowRim(cap, y) + .5f * (cap.height + EastStairs::LipRise - EastStairs::Landing);
}

namespace EastStairs
{
struct Sample
{
    float relief;
    float snow;
};

inline Sample Staircase(float x, float y)
{
    // Each front cuts to the next landing. Blend out across the whole stack
    // so adjacent offset treads share an identical join at every y.
    constexpr float entrance = 346.f;
    if (x < entrance)
    {
        return {Landing * Apron(EastPillows.front(), y) * Smooth((x - 336.f) / 10.f), 0.f};
    }
    const EastPillow* previous = nullptr;
    for (const auto& cap : EastPillows)
    {
        if (x > EastPillowFoot(cap, y))
        {
            previous = &cap;
            continue;
        }
        const float width = Apron(cap, y);
        const float rim = EastPillowRim(cap, y);
        const float shoulder = Shoulder(cap, y);
        const float crest = cap.height - .85f * shoulder;
        const float lip = LipRise * (rim - cap.x) / 3.4f;
        float relief;
        float snow;
        if (x <= cap.x)
        {
            const float start = previous ? EastPillowFoot(*previous, y) : entrance;
            const float low = Landing * (previous ? Apron(*previous, y) : width);
            const float u = (x - start) / (cap.x - start);
            const float scoop = 4.f * u * (1.f - u);
            relief = std::lerp(low, width * crest, u) - width * .18f * scoop * scoop;
            snow = Smooth(u);
        }
        else if (x < rim)
        {
            const float u = (x - cap.x) / (rim - cap.x);
            relief = width * (crest + lip * u * (1.f + .55f * (1.f - u)));
            snow = 1.f - .15f * Smooth(u);
        }
        else
        {
            const float u = (x - rim) / (EastPillowFoot(cap, y) - rim);
            relief = width * std::lerp(crest + lip, Landing, Ramp(u));
            snow = .85f * Smooth(1.f - 4.f * u);
        }
        return {relief, width * snow * (1.f - shoulder)};
    }
    const auto& last = EastPillows.back();
    const float exit = Smooth((548.f - x) / (548.f - EastPillowFoot(last, y)));
    return {Landing * Apron(last, y) * exit, 0.f};
}

inline Sample At(float x, float y)
{
    if (!OverlapsEastPillows(x, y))
    {
        return {};
    }
    auto sample = Staircase(x, y);
    if (std::abs(y - 360.f) < 2.5f)
    {
        return sample;
    }
    for (const auto& cap : EastPillowFlanks)
    {
        const float dx = x - cap.x;
        if (std::abs(dx) >= cap.radius)
        {
            continue;
        }
        const float dy = y - cap.y;
        const float r2 = (dx * dx + dy * dy) / (cap.radius * cap.radius);
        // A rounded maximum keeps the combined grade between the two
        // incoming grades, even where a flank intersects a vertical face.
        constexpr float blend = .12f;
        const float dome = cap.height - (cap.height - Landing + blend) * r2;
        const float join = (std::max)(0.f, blend - std::abs(sample.relief - dome));
        sample.relief = (std::max)(sample.relief, dome) + join * join / (4.f * blend);
        sample.snow = (std::max)(sample.snow, Smooth(1.f - r2));
    }
    return sample;
}
}

inline float EastPillowRelief(float x, float y)
{
    return EastStairs::At(x, y).relief;
}

inline float EastPillowSnow(float x, float y)
{
    return EastStairs::At(x, y).snow;
}
}
