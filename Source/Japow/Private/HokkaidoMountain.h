#pragma once

#include "MountainRelief.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace JapowSim
{
enum class HokkaidoBiome
{
    VolcanicRidge,
    PowderBowl,
    ErmanBirch,
    EzoSpruce,
    StreamGully,
    OnsenValley
};

struct MountainSite
{
    HokkaidoBiome biome;
    float relief;   // Fresh surface above the nominal 24 degree plane, metres.
    float exposure; // -1 sheltered to +1 wind-scoured.
};

struct MountainLandmark
{
    std::string asset; // Blender object or collection name.
    float x, y;        // Anchor to SnowField::Undisturbed(x,y).surface.
    float yaw;         // Radians from downhill towards skier's right.
};

// Course-local metres. A field owns a snapshot so authored terrain cannot
// change beneath existing tracks. Region and relief queries use world coordinates
// independent of any renderer tile or load order.
class HokkaidoMountain
{
public:
    static constexpr int Length = 4096;
    static constexpr int HalfWidth = 2048;

    // Optional baked fresh surface replacing procedural relief. Rows run
    // downhill, samples within each row run from -HalfWidth to +HalfWidth.
    // Include both edges. Use whole-metre spacing dividing 4096 and signed
    // heights within 512 m of the plane to retain sub-mm float precision.
    bool SetHeightmap(int spacingMetres, std::vector<float> heights)
    {
        if (spacingMetres <= 0 || Length % spacingMetres || (2 * HalfWidth) % spacingMetres)
        {
            return false;
        }
        const int stride = 2 * HalfWidth / spacingMetres + 1;
        const auto rows = static_cast<std::size_t>(Length / spacingMetres + 1);
        if (heights.size() != rows * stride || !std::all_of(heights.begin(), heights.end(),
            [](float h) { return std::isfinite(h) && std::abs(h) <= 512.f; }))
        {
            return false;
        }
        spacing = spacingMetres;
        surface = std::move(heights);
        return true;
    }

    bool SetLandmarks(std::vector<MountainLandmark> anchors)
    {
        for (const auto& anchor : anchors)
        {
            if (anchor.asset.empty() || !(anchor.x >= 0.f && anchor.x <= Length &&
                std::abs(anchor.y) <= HalfWidth && std::isfinite(anchor.yaw)))
            {
                return false;
            }
        }
        landmarks = std::move(anchors);
        return true;
    }

    const std::vector<MountainLandmark>& Landmarks() const { return landmarks; }

    MountainSite At(float x, float y) const
    {
        if (!std::isfinite(x) || !std::isfinite(y))
        {
            return {};
        }
        x = std::clamp(x, 0.f, float(Length));
        y = std::clamp(y, float(-HalfWidth), float(HalfWidth));
        // Radial spurs open into wider bowls below the volcanic crest.
        // A meandering drainage cuts across the lower forest to the onsen.
        const float spur = std::cos(y / (110.f + 0.014f * x) + 0.65f * std::sin(x / 310.f));
        const float stream = y - 240.f * std::sin((x - 3650.f) / 580.f);
        const float gully = (std::max)(0.f, 1.f - stream * stream / (80.f * 80.f));
        const float folds = std::sin(0.019f * x + 0.012f * y) * std::cos(0.023f * y);
        const float relief = surface.empty()
            ? (24.f - 0.004f * x) * spur + 2.f * folds - 5.f * gully * gully
            : BakedHeight(x, y) + MountainRelief(x, y);
        const float exposure = 0.55f * spur + 0.25f * folds - 0.2f * gully;
        // Use continuous exposure for cover and wind packing. Vegetation
        // boundaries must never introduce steps in the ski contact surface.
        const float descent = x - 2.25f * relief; // Equivalent distance down the plane (cot 24°).
        HokkaidoBiome biome;
        if (descent < 350.f || (descent < 1150.f && spur > 0.55f))
        {
            biome = HokkaidoBiome::VolcanicRidge;
        }
        else if (descent < 1350.f)
        {
            biome = HokkaidoBiome::PowderBowl;
        }
        else if (descent > 3450.f && std::abs(stream) < 350.f)
        {
            biome = HokkaidoBiome::OnsenValley;
        }
        else if (gully > 0.3f)
        {
            biome = HokkaidoBiome::StreamGully;
        }
        else if (descent < 2550.f + 350.f * folds)
        {
            biome = HokkaidoBiome::ErmanBirch;
        }
        else
        {
            biome = HokkaidoBiome::EzoSpruce;
        }
        return {biome, relief, exposure};
    }

private:
    float BakedHeight(float x, float y) const
    {
        const int stride = 2 * HalfWidth / spacing + 1;
        const float row = x / spacing;
        const float col = (y + HalfWidth) / spacing;
        const int i = (std::min)(int(row), Length / spacing - 1);
        const int j = (std::min)(int(col), stride - 2);
        const float* p = surface.data() + i * stride + j;
        return std::lerp(std::lerp(p[0], p[1], col - j),
                         std::lerp(p[stride], p[stride + 1], col - j), row - i);
    }

    int spacing = 0;
    std::vector<float> surface;
    std::vector<MountainLandmark> landmarks{
        {"SummitFumarole", 220.f, -110.f, 0.f},
        {"BirchRidgeHut", 1830.f, 425.f, 0.4f},
        {"OnsenRyokan", 3650.f, 100.f, -1.57f}
    };
};
}
