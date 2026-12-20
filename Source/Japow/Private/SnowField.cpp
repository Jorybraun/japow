#include "SnowField.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace JapowSim
{
namespace SnowGrid
{
constexpr int PerMetre = 20;
constexpr int EndX = 400 * PerMetre;
constexpr int EndY = 30 * PerMetre;
constexpr int CoarseStep = 10; // Every 50 cm, aligned with the deformation grid.
constexpr int TerrainStride = EndY / CoarseStep + 1;
constexpr int TileSize = 16;
constexpr int TileStride = EndY / TileSize + 1;

constexpr std::size_t TileIndex(int ix, int iy)
{
    return static_cast<std::size_t>((ix / TileSize) * TileStride + iy / TileSize);
}

constexpr std::size_t LocalIndex(int ix, int iy)
{
    return static_cast<std::size_t>((ix % TileSize) * TileSize + iy % TileSize);
}

float Ramp(float t)
{
    t = std::clamp(t, 0.f, 1.f);
    return t * t * (3.f - 2.f * t);
}
}

SnowField::SnowField()
{
    Reset(false);
}

void SnowField::Reset(bool wet, float depthScale)
{
    using namespace SnowGrid;
    wetLayer = wet;
    depthScale = std::isfinite(depthScale) ? std::clamp(depthScale, 0.f, 10.f) : 1.f;
    tiles.clear();
    tiles.resize(TileIndex(EndX, EndY) + 1);
    terrain.clear();
    terrain.reserve((EndX / CoarseStep + 1) * TerrainStride);

    for (int ix = 0; ix <= EndX; ix += CoarseStep)
    {
        const float x = static_cast<float>(ix) / PerMetre;
        for (int iy = 0; iy <= EndY; iy += CoarseStep)
        {
            const float y = static_cast<float>(iy - EndY / 2) / PerMetre;
            const float offLane = Ramp((std::abs(y) - 1.5f) / 5.f);
            const float roller = std::sin(0.21f * x + 0.13f * y);
            const float bump = std::sin(0.82f * x - 0.48f * y) * std::cos(0.64f * y);
            const float drift = std::sin(0.31f * x + 0.54f * y);
            const float rib = Ramp((std::abs(y) - 10.f) / 3.f)
                            * Ramp((std::cos(0.34f * x - 0.22f * y) - 0.5f) * 2.f);
            const float surface = offLane * (0.47f * roller + 0.12f * bump) + 0.16f * rib;
            const float cover = 1.2f + offLane * 0.28f * drift;
            const float depth = depthScale * std::lerp(cover, 0.08f, rib);

            // Snow Gate tuning. Wet snow starts as a settled layer with 4%
            // liquid by volume, independent of the fresh-snow density fit.
            const float exposure = offLane * (0.6f * roller - 0.4f * drift);
            const float density = wet ? 240.f + 40.f * exposure : 40.f + 4.f * exposure;
            terrain.push_back({surface, depth, density * depth, wet ? 0.04f * depth : 0.f, 0.f});
        }
    }
}

SnowField::Column SnowField::Interpolate(const Column* corner, int stride, float tx, float ty)
{
    const auto blend = [=](float Column::*value)
    {
        const float left = std::lerp(corner[0].*value, corner[stride].*value, tx);
        const float right = std::lerp(corner[1].*value, corner[stride + 1].*value, tx);
        return std::lerp(left, right, ty);
    };
    return {blend(&Column::surface), blend(&Column::depth), blend(&Column::mass),
            blend(&Column::liquid), blend(&Column::compaction)};
}

SnowField::Column SnowField::Fresh(float gx, float gy) const
{
    using namespace SnowGrid;
    const float cx = gx / CoarseStep;
    const float cy = gy / CoarseStep;
    const int ix = (std::min)(static_cast<int>(cx), EndX / CoarseStep - 1);
    const int iy = (std::min)(static_cast<int>(cy), EndY / CoarseStep - 1);
    return Interpolate(terrain.data() + ix * TerrainStride + iy, TerrainStride,
                       cx - static_cast<float>(ix), cy - static_cast<float>(iy));
}

SnowField::Column SnowField::Read(int ix, int iy) const
{
    using namespace SnowGrid;
    const auto& tile = tiles[TileIndex(ix, iy)];
    return tile.empty() ? Fresh(static_cast<float>(ix), static_cast<float>(iy))
                        : tile[LocalIndex(ix, iy)];
}

SnowField::Column& SnowField::Edit(int ix, int iy)
{
    using namespace SnowGrid;
    auto& tile = tiles[TileIndex(ix, iy)];
    if (tile.empty())
    {
        // Materialize only touched 80 cm squares, retaining them until Reset.
        tile.reserve(TileSize * TileSize);
        const int startX = ix - ix % TileSize;
        const int startY = iy - iy % TileSize;
        for (int dx = 0; dx < TileSize; ++dx)
        {
            for (int dy = 0; dy < TileSize; ++dy)
            {
                tile.push_back(Fresh(static_cast<float>((std::min)(startX + dx, EndX)),
                                     static_cast<float>((std::min)(startY + dy, EndY))));
            }
        }
    }
    return tile[LocalIndex(ix, iy)];
}

SnowSample SnowField::Sample(float x, float y) const
{
    using namespace SnowGrid;
    if (!std::isfinite(x) || !std::isfinite(y))
    {
        return {};
    }
    const float gx = std::clamp(x, 0.f, 400.f) * PerMetre;
    const float gy = std::clamp(y, -15.f, 15.f) * PerMetre + EndY / 2;
    const int ix = (std::min)(static_cast<int>(gx), EndX - 1);
    const int iy = (std::min)(static_cast<int>(gy), EndY - 1);
    const float tx = gx - static_cast<float>(ix);
    const float ty = gy - static_cast<float>(iy);
    const auto& tile = tiles[TileIndex(ix, iy)];
    Column column;
    if (TileIndex(ix, iy) == TileIndex(ix + 1, iy + 1))
    {
        column = tile.empty() ? Fresh(gx, gy)
                              : Interpolate(tile.data() + LocalIndex(ix, iy), TileSize, tx, ty);
    }
    else
    {
        const Column corners[] = {Read(ix, iy), Read(ix, iy + 1),
                                  Read(ix + 1, iy), Read(ix + 1, iy + 1)};
        column = Interpolate(corners, 2, tx, ty);
    }
    // Interpolate conserved quantities before recovering the intensive ones.
    const float invDepth = column.depth > 0.f ? 1.f / column.depth : 0.f;
    return {column.surface, column.depth, column.mass * invDepth,
            column.liquid * invDepth, column.compaction};
}

void SnowField::Stamp(float x, float y, float heading, float penetration)
{
    using namespace SnowGrid;
    if (!(x >= 0.f && x <= 400.f && y >= -15.f && y <= 15.f && penetration > 0.f)
        || !std::isfinite(heading) || !std::isfinite(penetration))
    {
        return;
    }

    // Project the 11 x 4 cm swept footprint onto the grid. A tent along
    // travel overlaps adjacent stamps. Across the ski, include partial cells.
    constexpr float HalfWidth = 0.055f;
    constexpr float HalfCell = 0.5f / PerMetre;
    constexpr float Step = 0.04f;
    constexpr float Shoulder = HalfWidth + HalfCell;
    constexpr int Radius = 5; // Includes the outer bank at 22 cm.
    struct Tap
    {
        int ix;
        int iy;
        float weight;
        float area; // In units of one grid square, halved at each domain edge.
    };
    constexpr int Capacity = (2 * Radius + 1) * (2 * Radius + 1);
    Tap track[Capacity];
    Tap berm[Capacity];
    int cuts = 0;
    int banks = 0;
    float footprint = 0.f;
    float bankArea = 0.f;
    const float gx = x * PerMetre;
    const float gy = y * PerMetre + EndY / 2;
    const float forwardX = std::cos(heading);
    const float forwardY = std::sin(heading);
    const float bankWidth = wetLayer ? 0.10f : 0.14f;
    const int centerX = static_cast<int>(gx + 0.5f);
    const int centerY = static_cast<int>(gy + 0.5f);
    for (int ix = centerX - Radius; ix <= centerX + Radius; ++ix)
    {
        for (int iy = centerY - Radius; iy <= centerY + Radius; ++iy)
        {
            const float dx = (static_cast<float>(ix) - gx) / PerMetre;
            const float dy = (static_cast<float>(iy) - gy) / PerMetre;
            const float along = std::abs(dx * forwardX + dy * forwardY);
            const float across = std::abs(dy * forwardX - dx * forwardY);
            if (along >= 2.f * Step || across >= Shoulder + bankWidth)
            {
                continue;
            }
            const float lengthWeight = 1.f - along / (2.f * Step);
            const float cut = lengthWeight * std::clamp((Shoulder - across) * PerMetre, 0.f, 1.f);
            footprint += cut; // Keep the off-slope portion out of the cut.
            if (ix < 0 || ix > EndX || iy < 0 || iy > EndY)
            {
                continue;
            }
            const float area = (ix == 0 || ix == EndX ? 0.5f : 1.f)
                             * (iy == 0 || iy == EndY ? 0.5f : 1.f);
            if (cut > 0.f)
            {
                track[cuts++] = {ix, iy, cut, area};
            }
            else
            {
                const float t = (across - Shoulder) / bankWidth;
                const float weight = lengthWeight * 4.f * t * (1.f - t);
                if (weight <= 0.f)
                {
                    continue;
                }
                berm[banks++] = {ix, iy, weight, area};
                bankArea += weight * area;
            }
        }
    }
    if (cuts == 0)
    {
        return;
    }

    // Tuning assumptions for this one-layer model. The residual cut splits
    // into expelled air (no mass loss) and snow moved sideways at bulk density.
    // At a closed corner without bank recipients, only compress in place.
    const float coverage = (2.f * HalfWidth * Step * PerMetre * PerMetre) / footprint;
    const float residual = wetLayer ? 0.60f : 0.85f;
    const float strainLimit = wetLayer ? 0.45f : 0.80f;
    const float displaced = bankArea > 0.f ? (wetLayer ? 0.50f : 0.28f) : 0.f;
    float volume = 0.f;
    float mass = 0.f;
    float liquid = 0.f;
    for (int i = 0; i < cuts; ++i)
    {
        const Tap& tap = track[i];
        Column& snow = Edit(tap.ix, tap.iy);
        if (snow.depth <= 0.f)
        {
            continue;
        }
        const float capacity = strainLimit * snow.depth;
        const float load = (std::min)(penetration, snow.depth) * residual * coverage * tap.weight;
        const float cut = (1.f - snow.compaction) * (std::min)(load, capacity);
        const float movedDepth = cut * displaced;
        const float fraction = movedDepth / snow.depth;
        const float movedMass = fraction * snow.mass;
        const float movedLiquid = fraction * snow.liquid;
        volume += tap.area * movedDepth;
        mass += tap.area * movedMass;
        liquid += tap.area * movedLiquid;
        snow.surface -= cut;
        snow.depth -= cut;
        snow.mass -= movedMass;
        snow.liquid -= movedLiquid;
        snow.compaction = (std::min)(1.f, snow.compaction + cut / capacity);
    }
    if (volume <= 0.f)
    {
        return;
    }
    for (int i = 0; i < banks; ++i)
    {
        const Tap& tap = berm[i];
        Column& snow = Edit(tap.ix, tap.iy);
        const float share = tap.weight / bankArea;
        const float gain = volume * share;
        snow.compaction *= snow.depth / (snow.depth + gain);
        snow.surface += gain;
        snow.depth += gain;
        snow.mass += mass * share;
        snow.liquid += liquid * share;
    }
}
}
