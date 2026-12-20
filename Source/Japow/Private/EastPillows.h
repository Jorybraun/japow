#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace JapowSim
{
// Slope-local metres. The rock pass uses the same circular footprints and
// reads the settled crown from SnowField::Undisturbed at (x, y).
struct EastPillow
{
    float x, y, radius, height;
};

inline constexpr std::array<EastPillow, 10> EastPillows{{
    {360.f, 361.2f, 5.3f, 1.35f},
    {376.f, 358.1f, 5.9f, 1.65f},
    {393.f, 362.5f, 6.4f, 1.85f},
    {408.f, 357.5f, 5.6f, 1.45f},
    {431.f, 361.7f, 6.3f, 1.8f},
    {451.f, 357.2f, 6.1f, 1.6f},
    {473.f, 361.5f, 6.0f, 1.65f},
    {491.f, 358.3f, 6.2f, 1.7f},
    {511.f, 362.1f, 6.8f, 1.85f},
    {531.f, 357.4f, 6.2f, 1.55f},
}};

// Include the windward drift, scooped lee and flanking gullies. The same
// bounds gate both point queries and tile refinement, even at the seams.
inline bool OverlapsEastPillows(float x, float y, float size = 0.f)
{
    return x + size >= 348.f && x <= 546.f && y + size >= 348.f && y <= 372.f;
}

inline float EastPillowRelief(float x, float y)
{
    if (!OverlapsEastPillows(x, y))
    {
        return 0.f;
    }
    float relief = 0.f;
    for (const auto& cap : EastPillows)
    {
        const float dx = (x - cap.x) / cap.radius;
        if (dx < -1.8f || dx > 2.04f)
        {
            continue;
        }
        const float dy = (y - cap.y) / cap.radius;
        const float along = (std::max)(dx, 0.f);
        const float r2 = along * along + dy * dy;
        const auto smooth = [](float t)
        {
            t = std::clamp(t, 0.f, 1.f);
            return t * t * (3.f - 2.f * t);
        };
        // Round shoulder and a tighter lee rim. A wind-loaded tongue feeds
        // the dome, with a scooped shadow pocket behind the rock.
        const float wind = smooth(1.f + dx / 1.8f);
        // Wind packs a broad inside shoulder. The exposed outside rolls
        // away from the apex into a crescent of scoured rock.
        const float outside = cap.y > 360.f ? dy : -dy;
        const float flank = smooth(outside) + smooth((-outside - .62f) / .36f);
        const float shoulder = r2 + (.32f + .26f * flank) * smooth(-dx);
        const float crown = wind * (1.f - .04f * along * along - .46f * flank) *
                            smooth((1.f - shoulder) / .4f);
        const float hollow = smooth((1.f - dy * dy) / .4f) * smooth(1.f - std::abs(dx - 1.04f));
        const float rim = dx * dx + dy * dy;
        const float gully = flank * smooth(1.f - std::abs(rim - 1.05f) / .74f);
        relief += cap.height * (crown - .2f * hollow - .38f * gully);
    }
    return relief;
}
}
