#pragma once

#include "HokkaidoMountain.h"

#include <array>
#include <optional>
#include <unordered_map>
#include <vector>

namespace JapowSim
{
struct SnowSample
{
    float surface;    // m above the nominal slope, measured along the slope normal
    float depth;      // m down to the bed
    float density;    // total bulk kg/m^3, including any liquid
    float water;      // liquid volume / bulk volume
    float compaction; // 0 fresh, 1 fully packed
};

class SnowField
{
public:
    explicit SnowField(bool pillows = false);
    explicit SnowField(HokkaidoMountain mountain);
    bool HasPillows() const { return pillowLine; }
    const HokkaidoMountain* Mountain() const { return mountain ? &*mountain : nullptr; }
    int Length() const { return endX / PerMetre; }
    int HalfWidth() const { return endY / (2 * PerMetre); }
    std::size_t EditedTileCount() const { return tiles.size(); }

    bool OnCrown(int index, float x, float y) const;

    // Rebuild fresh cover. Scaling moves the bed, keeping the same surface.
    void Reset(bool wet, float depthScale = 1.f);

    // Downhill x in [0,Length] m, rightward y in [-HalfWidth,HalfWidth] m.
    // Reads clamp to the edge. Out-of-bounds stamps and plants are ignored.
    SnowSample Sample(float x, float y) const;

    // Same cover and coordinates as Sample, ignoring all persistent edits.
    SnowSample Undisturbed(float x, float y) const;

    // One 4 cm advance of a single ski. Heading in radians towards +y,
    // penetration in metres below the current surface.
    void Stamp(float x, float y, float heading, float penetration);

    // One pole plant, with penetration measured below the current surface (m).
    void Puncture(float x, float y, float penetration);

private:
    static constexpr int PerMetre = 20;
    static constexpr int CoarseStep = 10; // Half-metre terrain vertices.
    static constexpr int TileSize = 16;

    struct Column
    {
        float surface;
        float depth;
        float mass;   // kg/m^2 of slope
        float liquid; // m^3/m^2 of slope
        float compaction;
    };

    static Column Interpolate(const Column* corner, int stride, float tx, float ty);
    SnowSample SampleAt(float x, float y, bool includeEdits) const;
    void Deform(float x, float y, float heading, float penetration, bool pole);
    Column Cover(float surface, float depth, float exposure) const;
    Column Fresh(float gx, float gy) const;
    Column Read(int ix, int iy) const;
    Column& Edit(int ix, int iy);
    std::size_t TileIndex(int ix, int iy) const;
    static std::size_t LocalIndex(int ix, int iy);

    // Inclusive grid indices. Y starts at the left edge of the field.
    int endX = 400 * PerMetre;
    int endY = 30 * PerMetre;
    bool wetLayer = false;
    bool pillowLine = false;
    float coverScale = 1.f;
    std::optional<HokkaidoMountain> mountain;
    std::vector<Column> terrain;
    static constexpr int CacheSide = 512;
    struct CachedVertex
    {
        int row = -1;
        int column = -1;
        Column cover{};
    };
    mutable std::vector<CachedVertex> terrainCache;
    std::unordered_map<std::size_t, std::array<Column, TileSize * TileSize>> tiles;
};
}
