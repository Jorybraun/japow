#pragma once

#include "EastPillows.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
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
    static constexpr int BlenderSpacing = 4;
    static constexpr int BlenderSide = Length / BlenderSpacing + 1;

    // Signed little-endian centimetres along the 24 degree plane normal.
    bool LoadBlenderGrid(std::span<const std::uint8_t> bytes)
    {
        if (bytes.size() != 2 * BlenderSide * BlenderSide)
        {
            return false;
        }
        std::vector<float> heights;
        heights.reserve(BlenderSide * BlenderSide);
        for (std::size_t i = 0; i < bytes.size(); i += 2)
        {
            const auto cm = static_cast<std::int16_t>(bytes[i] | (bytes[i + 1] << 8));
            heights.push_back(cm * 0.01f);
        }
        if (!SetHeightmap(BlenderSpacing, std::move(heights)))
        {
            return false;
        }
        eastPillows = true;
        return true;
    }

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
        eastPillows = false;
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
    bool HasHeightmap() const { return !surface.empty(); }
    bool HasEastPillows() const { return eastPillows; }

    float AuthoredHeight(float x, float y) const
    {
        return BakedHeight(x, y) + (eastPillows ? EastPillowRelief(x, y) : 0.f);
    }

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
            : AuthoredHeight(x, y);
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

    // Sample the actual two Blender triangles, split across the same
    // diagonal as DrawGrid. Outside the domain extend the nearest edge.
    float BakedHeight(float x, float y) const
    {
        if (!HasHeightmap() || !std::isfinite(x) || !std::isfinite(y))
        {
            return 0.f;
        }
        x = std::clamp(x, 0.f, float(Length));
        y = std::clamp(y, float(-HalfWidth), float(HalfWidth));
        const int stride = 2 * HalfWidth / spacing + 1;
        const float row = x / spacing;
        const double col = (double(y) + HalfWidth) / spacing;
        const int i = (std::min)(int(row), Length / spacing - 1);
        const int j = (std::min)(int(col), stride - 2);
        const float* p = surface.data() + i * stride + j;
        const float u = row - i;
        const float v = float(col - j);
        if (u == 1.f)
        {
            return std::lerp(p[stride], p[stride + 1], v);
        }
        if (v == 1.f)
        {
            return std::lerp(p[1], p[stride + 1], u);
        }
        if (u + v <= 1.f)
        {
            return p[0] + u * (p[stride] - p[0]) + v * (p[1] - p[0]);
        }
        const float h = p[stride + 1];
        return h + (1.f - u) * (p[1] - h) + (1.f - v) * (p[stride] - h);
    }

private:
    bool eastPillows = false;
    int spacing = 0;
    std::vector<float> surface;
    std::vector<MountainLandmark> landmarks{
        {"SummitFumarole", 220.f, -110.f, 0.f},
        {"BirchRidgeHut", 1830.f, 425.f, 0.4f},
        {"OnsenRyokan", 3650.f, 100.f, -1.57f}
    };
};
}
