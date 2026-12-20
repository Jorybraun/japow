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
    {349.1f, 360.2f, 3.7f, 1.03f},
    {355.8f, 359.1f, 4.1f, 1.15f},
    {362.2f, 361.5f, 3.9f, 1.12f},
    {369.5f, 358.4f, 4.6f, 1.38f},
    {375.7f, 360.7f, 3.8f, 1.01f},
    {381.8f, 361.7f, 4.0f, 1.08f},
    {389.3f, 358.5f, 4.7f, 1.43f},
    {396.1f, 360.8f, 4.1f, 1.15f},
    {402.0f, 358.9f, 3.6f, 0.95f},
    {409.5f, 358.2f, 4.5f, 1.37f},
    {416.3f, 361.4f, 4.3f, 1.26f},
}};

// Paired inner and outer shelves. Stagger the breaks between the neighbouring
// stacks so a traverse from the fall line always encounters another crown.
inline constexpr std::array<EastPillow, 44> EastPillowFlanks{{
    {349.3f, 353.8f, 4.5f, 1.56f}, {350.5f, 366.6f, 4.5f, 1.65f},
    {351.2f, 348.5f, 4.9f, 1.95f}, {347.7f, 372.1f, 5.1f, 1.99f},
    {354.8f, 353.9f, 4.5f, 1.59f}, {357.4f, 365.8f, 4.4f, 1.46f},
    {358.4f, 347.5f, 5.1f, 1.91f}, {354.0f, 371.9f, 4.9f, 1.82f},
    {361.7f, 353.7f, 4.4f, 1.50f}, {362.9f, 366.5f, 4.6f, 1.67f},
    {363.4f, 348.5f, 4.9f, 1.92f}, {359.7f, 372.2f, 5.1f, 2.05f},
    {368.3f, 354.0f, 4.6f, 1.66f}, {370.9f, 365.9f, 4.4f, 1.44f},
    {372.1f, 347.5f, 5.1f, 1.94f}, {367.9f, 371.7f, 4.8f, 1.76f},
    {375.4f, 353.5f, 4.4f, 1.44f}, {376.6f, 366.4f, 4.6f, 1.69f},
    {376.9f, 348.5f, 4.8f, 1.89f}, {373.0f, 372.3f, 5.2f, 2.10f},
    {380.4f, 354.1f, 4.6f, 1.71f}, {383.0f, 366.0f, 4.3f, 1.42f},
    {384.4f, 347.5f, 5.2f, 1.97f}, {380.3f, 371.6f, 4.8f, 1.72f},
    {389.1f, 353.4f, 4.3f, 1.39f}, {390.4f, 366.3f, 4.7f, 1.70f},
    {390.6f, 348.5f, 4.8f, 1.86f}, {386.5f, 372.4f, 5.2f, 2.13f},
    {394.6f, 354.2f, 4.7f, 1.75f}, {397.1f, 366.2f, 4.3f, 1.42f},
    {398.6f, 347.6f, 5.2f, 2.00f}, {394.7f, 371.5f, 4.8f, 1.70f},
    {401.9f, 353.3f, 4.3f, 1.35f}, {403.3f, 366.1f, 4.7f, 1.69f},
    {403.4f, 348.4f, 4.8f, 1.83f}, {399.2f, 372.5f, 5.2f, 2.15f},
    {408.0f, 354.3f, 4.7f, 1.78f}, {410.3f, 366.3f, 4.3f, 1.43f},
    {411.8f, 347.6f, 5.2f, 2.02f}, {408.1f, 371.5f, 4.8f, 1.69f},
    {416.2f, 353.3f, 4.3f, 1.33f}, {417.8f, 366.0f, 4.7f, 1.68f},
    {417.9f, 348.3f, 4.8f, 1.81f}, {413.5f, 372.5f, 5.2f, 2.15f},
}};

inline bool OverlapsEastPillows(float x, float y, float size = 0.f)
{
    return x + size >= 340.f && x <= 436.f && y + size >= 341.f && y <= 379.f;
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
    return Smooth(std::abs(y - cap.y) / cap.radius);
}

inline float Apron(const EastPillow& cap, float y)
{
    return Smooth((cap.radius + 2.3f - std::abs(y - cap.y)) / 4.f);
}

inline constexpr float LipRise = .63f;
inline constexpr float Landing = -1.30f;
}

inline float EastPillowRim(const EastPillow& cap, float y)
{
    return cap.x + 1.3f - .95f * EastStairs::Shoulder(cap, y);
}

inline float EastPillowFoot(const EastPillow& cap, float y)
{
    // The underlying 53 degree wall already descends .555 m per local
    // metre. Vary the extra grade while keeping the rotated face upright.
    const float grade = 1.46f - .20f * (cap.radius - 3.6f);
    return EastPillowRim(cap, y) + (cap.height + EastStairs::LipRise - EastStairs::Landing) / grade;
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
    constexpr float entrance = 344.f;
    if (x < entrance)
    {
        return {Landing * Apron(EastPillows.front(), y) * Smooth((x - 340.f) / (entrance - 340.f)), 0.f};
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
        const float crest = cap.height - .72f * shoulder;
        const float lip = LipRise * (rim - cap.x) / 1.3f;
        float relief;
        float snow;
        if (x <= cap.x)
        {
            const float start = previous ? EastPillowFoot(*previous, y) : entrance;
            const float low = Landing * (previous ? Apron(*previous, y) : width);
            const float length = cap.x - start;
            const float u = (x - start) / length;
            const float scoop = 4.f * u * (1.f - u);
            // One metre of rise per metre cancels the baked wall in world
            // space. Limit the scoop by the spare grade (peak derivative 3.08).
            const float rise = width * crest - low;
            const float depth = std::clamp((.97f * length - rise) / 3.08f, 0.f, .13f);
            relief = std::lerp(low, width * crest, u) - width * depth * scoop * scoop;
            snow = Smooth(u);
        }
        else if (x < rim)
        {
            const float u = (x - cap.x) / (rim - cap.x);
            relief = width * (crest + lip * u * (1.f + .95f * (1.f - u)));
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
    const float exit = Smooth((436.f - x) / (436.f - EastPillowFoot(last, y)));
    return {Landing * Apron(last, y) * exit, 0.f};
}

inline Sample At(float x, float y)
{
    if (!OverlapsEastPillows(x, y))
    {
        return {};
    }
    auto sample = Staircase(x, y);
    for (const auto& cap : EastPillowFlanks)
    {
        const float dx = x - cap.x;
        if (std::abs(dx) >= cap.radius)
        {
            continue;
        }
        const float dy = y - cap.y;
        const float r2 = (dx * dx + dy * dy) / (cap.radius * cap.radius);
        if (r2 >= 1.f)
        {
            continue;
        }
        // A rounded maximum keeps the combined grade between the two
        // incoming grades, even where a flank intersects a vertical face.
        constexpr float blend = .12f;
        // Continue the parabola along its tangent at half radius so the
        // uphill shoulder never rises faster than the headwall descends.
        const float profile = (r2 < .25f ? r2 : std::sqrt(r2) - .25f) / .75f;
        const float dome = cap.height - (cap.height - Landing + blend) * profile;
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
