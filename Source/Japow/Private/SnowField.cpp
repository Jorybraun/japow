#include "SnowField.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace JapowSim
{
namespace SnowGrid
{
float Ramp(float t)
{
    t = std::clamp(t, 0.f, 1.f);
    return t * t * (3.f - 2.f * t);
}

// A diagonal roller with zero height, slope and curvature at both joins.
// For height 2.25 m, peak |gradient| < 0.173 and |curvature| <=
// 6 * 2.25 * (1 + 0.5^2) / 25^2 = 0.027/m in any travel direction.
float TurnProfile(float x, float y)
{
    const float t = (x + 0.5f * y - 42.5f) / 25.f;
    const float envelope = (std::max)(0.f, 1.f - t * t);
    return envelope * envelope * envelope;
}

struct Crown
{
    float x, y, length, width, rise;

    float Height(float px, float py) const
    {
        const float u = (px - x) / length;
        const float v = (py - y) / width;
        const float shape = (std::max)(0.f, 1.f - u * u - v * v);
        return rise * shape * shape;
    }
};

constexpr Crown Crowns[] = {
    {31.f, 0.f, 4.5f, 3.4f, 0.91f},
    {36.f, 0.25f, 3.1f, 2.6f, 1.f},
    {41.5f, -0.35f, 4.f, 3.2f, 0.60f}
};

float PillowLine(float x, float y)
{
    // Roll off a shelf onto the first shoulder. The slope vanishes at
    // each rim, so both skis can leave and regain support continuously.
    float height = 1.2f * Ramp((24.5f - x) / 1.8f);
    for (const Crown& crown : Crowns)
    {
        height += crown.Height(x, y);
    }
    return height;
}
}

bool SnowField::OnCrown(int index, float x, float y) const
{
    return pillowLine && index >= 0 && index < 3 && SnowGrid::Crowns[index].Height(x, y) > 0.05f;
}

SnowField::SnowField(bool pillows) : pillowLine(pillows)
{
    Reset(false);
}

SnowField::SnowField(HokkaidoMountain world)
    : endX(HokkaidoMountain::Length * PerMetre),
      endY(2 * HokkaidoMountain::HalfWidth * PerMetre),
      mountain(std::move(world))
{
    terrainCache.resize(CacheSide * CacheSide);
}

std::size_t SnowField::TileIndex(int ix, int iy) const
{
    const int stride = endY / TileSize + 1;
    return static_cast<std::size_t>(ix / TileSize) * stride + iy / TileSize;
}

std::size_t SnowField::LocalIndex(int ix, int iy)
{
    return static_cast<std::size_t>((ix % TileSize) * TileSize + iy % TileSize);
}

void SnowField::Reset(bool wet, float depthScale)
{
    using namespace SnowGrid;
    wetLayer = wet;
    coverScale = std::isfinite(depthScale) ? std::clamp(depthScale, 0.f, 10.f) : 1.f;
    tiles.clear();
    terrainCache.clear();
    if (mountain)
    {
        terrainCache.resize(CacheSide * CacheSide);
        return; // Generate fresh mountain cover on demand, even after a preset change.
    }
    terrain.clear();
    terrain.reserve((endX / CoarseStep + 1) * (endY / CoarseStep + 1));

    for (int ix = 0; ix <= endX; ix += CoarseStep)
    {
        const float x = static_cast<float>(ix) / PerMetre;
        const float backSlope = Ramp((x - 80.f) / 10.f);
        for (int iy = 0; iy <= endY; iy += CoarseStep)
        {
            const float y = static_cast<float>(iy - endY / 2) / PerMetre;
            const float offLane = backSlope * Ramp((std::abs(y) - 1.5f) / 5.f);
            const float roller = std::sin(0.21f * x + 0.13f * y);
            const float bump = std::sin(0.82f * x - 0.48f * y) * std::cos(0.64f * y);
            const float drift = std::sin(0.31f * x + 0.54f * y);
            const float rib = backSlope * Ramp((std::abs(y) - 10.f) / 3.f)
                            * Ramp((std::cos(0.34f * x - 0.22f * y) - 0.5f) * 2.f);
            float surface = offLane * (0.47f * roller + 0.12f * bump) + 0.16f * rib;
            if (pillowLine)
            {
                // Wind-loaded shoulders pinch in toward the drop and open
                // into a wider bowl for the first linked turns. Bake once
                // into the shared half-metre grid for sampling and shading.
                const float throat = Ramp((x - 44.f) / 11.f);
                const float edge = 3.1f + 6.f * throat + 0.65f * roller;
                const float bank = Ramp((std::abs(y) - edge) / 5.4f);
                const float lip = Ramp(0.47f + 0.46f * drift + 0.23f * bump);
                surface += bank * (1.3f + 1.5f * lip + 1.15f * roller + 0.28f * bump);
                // A skier stopped at the lateral limit must have a downhill
                // exit. Blend the last shoulder into a continuous raised bank.
                const float verge = Ramp((std::abs(y) - 10.f) / 3.f);
                surface = std::lerp(surface, 2.6f + 0.16f * (std::abs(y) - 13.f), verge);
                // Fade the banks and cross-slope rollers into a common runout.
                // Leave room to land and extend before the finish freezes the pose.
                surface *= 1.f - Ramp((x - 104.f) / 22.f);
            }
            const float pocket = TurnProfile(x, y) * std::sin(0.20f * (x - 42.5f) + 0.6f * y);
            const float cover = 1.2f + offLane * 0.28f * drift + 0.27f * pocket;
            const float exposure = offLane * (0.6f * roller - 0.4f * drift);
            terrain.push_back(Cover(surface, std::lerp(cover, 0.08f, rib), exposure));
        }
    }
}

SnowField::Column SnowField::Cover(float surface, float depth, float exposure) const
{
    // Wet snow starts as a settled layer with 4% liquid by volume,
    // independent of the fresh-snow density fit.
    depth *= coverScale;
    const float density = wetLayer ? 240.f + 40.f * exposure : 40.f + 4.f * exposure;
    return {surface, depth, density * depth, wetLayer ? 0.04f * depth : 0.f, 0.f};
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
    const float cx = gx / CoarseStep;
    const float cy = gy / CoarseStep;
    const int ix = (std::min)(static_cast<int>(cx), endX / CoarseStep - 1);
    const int iy = (std::min)(static_cast<int>(cy), endY / CoarseStep - 1);
    if (mountain)
    {
        // Use the same four global half-metre vertices for every query,
        // including materialization of the 5 cm deformation tiles.
        const auto vertex = [&](int i, int j)
        {
            // The moving mesh and both skis repeatedly sample the same
            // four vertices. Keep only one window of immutable fresh cover.
            auto& entry = terrainCache[(i % CacheSide) * CacheSide + j % CacheSide];
            if (entry.row == i && entry.column == j)
            {
                return entry.cover;
            }
            const float x = float(i * CoarseStep) / PerMetre;
            const float y = float(j * CoarseStep - endY / 2) / PerMetre;
            const auto site = mountain->At(x, y);
            // For a Blender mesh, store only the deformation in the tiles.
            // Interpolating the rock here would round off triangle edges.
            const float surface = mountain->HasHeightmap() ? 0.f : site.relief;
            // One metre of fresh powder above the ledges. Keep the bed
            // continuous where the cliff joins the surrounding drifts.
            float depth = 1.2f - 0.48f * site.exposure;
            if (mountain->HasEastPillows())
            {
                const float along = SnowGrid::Ramp((x - 340.f) / 5.f) * SnowGrid::Ramp((430.f - x) / 5.f);
                const float across = SnowGrid::Ramp((24.f - std::abs(y - 360.f)) / 5.f);
                depth = std::lerp(depth, 1.f, along * across);
            }
            entry = {i, j, Cover(surface, depth, site.exposure)};
            return entry.cover;
        };
        const Column corners[] = {vertex(ix, iy), vertex(ix, iy + 1),
                                  vertex(ix + 1, iy), vertex(ix + 1, iy + 1)};
        return Interpolate(corners, 2, cx - float(ix), cy - float(iy));
    }
    const int stride = endY / CoarseStep + 1;
    return Interpolate(terrain.data() + ix * stride + iy, stride,
                       cx - static_cast<float>(ix), cy - static_cast<float>(iy));
}

SnowField::Column SnowField::Read(int ix, int iy) const
{
    const auto tile = tiles.find(TileIndex(ix, iy));
    return tile == tiles.end() ? Fresh(static_cast<float>(ix), static_cast<float>(iy))
                               : tile->second[LocalIndex(ix, iy)];
}

SnowField::Column& SnowField::Edit(int ix, int iy)
{
    auto [entry, inserted] = tiles.try_emplace(TileIndex(ix, iy));
    auto& tile = entry->second;
    if (inserted)
    {
        // Materialize only touched 80 cm squares, retaining them until Reset.
        const int startX = ix - ix % TileSize;
        const int startY = iy - iy % TileSize;
        for (int dx = 0; dx < TileSize; ++dx)
        {
            for (int dy = 0; dy < TileSize; ++dy)
            {
                tile[dx * TileSize + dy] = Fresh(static_cast<float>((std::min)(startX + dx, endX)),
                                                 static_cast<float>((std::min)(startY + dy, endY)));
            }
        }
    }
    return tile[LocalIndex(ix, iy)];
}

SnowSample SnowField::Sample(float x, float y) const
{
    return SampleAt(x, y, true);
}

SnowSample SnowField::Undisturbed(float x, float y) const
{
    return SampleAt(x, y, false);
}

SnowSample SnowField::SampleAt(float x, float y, bool includeEdits) const
{
    using namespace SnowGrid;
    if (!std::isfinite(x) || !std::isfinite(y))
    {
        return {};
    }
    x = std::clamp(x, 0.f, float(Length()));
    y = std::clamp(y, float(-HalfWidth()), float(HalfWidth()));
    const float gx = x * PerMetre;
    const float gy = y * PerMetre + endY / 2;
    const int ix = (std::min)(static_cast<int>(gx), endX - 1);
    const int iy = (std::min)(static_cast<int>(gy), endY - 1);
    const float tx = gx - static_cast<float>(ix);
    const float ty = gy - static_cast<float>(iy);
    Column column;
    if (!includeEdits)
    {
        column = Fresh(gx, gy);
    }
    else if (TileIndex(ix, iy) == TileIndex(ix + 1, iy + 1))
    {
        const auto tile = tiles.find(TileIndex(ix, iy));
        column = tile == tiles.end() ? Fresh(gx, gy)
            : Interpolate(tile->second.data() + LocalIndex(ix, iy), TileSize, tx, ty);
    }
    else
    {
        const Column corners[] = {Read(ix, iy), Read(ix, iy + 1),
                                  Read(ix + 1, iy), Read(ix + 1, iy + 1)};
        column = Interpolate(corners, 2, tx, ty);
    }
    // Keep the roller analytic so coarse grid boundaries and newly allocated
    // tiles cannot introduce steps in slope or spikes in normal acceleration.
    if (!mountain)
    {
        column.surface += pillowLine ? PillowLine(x, y) : 2.25f * TurnProfile(x, y);
    }
    else if (mountain->HasHeightmap())
    {
        column.surface += mountain->AuthoredHeight(x, y);
    }
    // Interpolate conserved quantities before recovering the intensive ones.
    const float invDepth = column.depth > 0.f ? 1.f / column.depth : 0.f;
    return {column.surface, column.depth, column.mass * invDepth,
            column.liquid * invDepth, column.compaction};
}

void SnowField::Stamp(float x, float y, float heading, float penetration)
{
    Deform(x, y, heading, penetration, false);
}

void SnowField::Puncture(float x, float y, float penetration)
{
    Deform(x, y, 0.f, penetration, true);
}

void SnowField::Deform(float x, float y, float heading, float penetration, bool pole)
{
    if (!(x >= 0.f && x <= Length() && std::abs(y) <= HalfWidth() && penetration > 0.f)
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
    const float gy = y * PerMetre + endY / 2;
    const float forwardX = std::cos(heading);
    const float forwardY = std::sin(heading);
    const float bankWidth = pole ? 0.06f : (wetLayer ? 0.10f : 0.14f);
    const int centerX = static_cast<int>(gx + 0.5f);
    const int centerY = static_cast<int>(gy + 0.5f);
    for (int ix = centerX - Radius; ix <= centerX + Radius; ++ix)
    {
        for (int iy = centerY - Radius; iy <= centerY + Radius; ++iy)
        {
            const float dx = (static_cast<float>(ix) - gx) / PerMetre;
            const float dy = (static_cast<float>(iy) - gy) / PerMetre;
            // For the basket use the same 8 cm shoulder radially, with
            // a 6 cm rim. The nearest mesh vertex is at most 3.54 cm away.
            const float along = pole ? 0.f : std::abs(dx * forwardX + dy * forwardY);
            const float across = pole ? std::sqrt(dx * dx + dy * dy)
                                      : std::abs(dy * forwardX - dx * forwardY);
            if (along >= 2.f * Step || across >= Shoulder + bankWidth)
            {
                continue;
            }
            const float lengthWeight = 1.f - along / (2.f * Step);
            const float cut = lengthWeight * std::clamp((Shoulder - across) * PerMetre, 0.f, 1.f);
            footprint += cut; // Keep the off-slope portion out of the cut.
            if (ix < 0 || ix > endX || iy < 0 || iy > endY)
            {
                continue;
            }
            const float area = (ix == 0 || ix == endX ? 0.5f : 1.f)
                             * (iy == 0 || iy == endY ? 0.5f : 1.f);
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
    // A pole is a single contact. Only the swept ski needs overlap correction.
    const float coverage = pole ? 1.f : (2.f * HalfWidth * Step * PerMetre * PerMetre) / footprint;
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
