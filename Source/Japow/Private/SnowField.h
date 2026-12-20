#pragma once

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
    bool HasPillows() const { return pillowLine; }

    bool OnCrown(int index, float x, float y) const;

    // Rebuild fresh cover. Scaling moves the bed, keeping the same surface.
    void Reset(bool wet, float depthScale = 1.f);

    // Downhill x in [0,400] m, rightward y in [-15,15] m. Clamp to the edge.
    SnowSample Sample(float x, float y) const;

    // Same cover and coordinates as Sample, ignoring all persistent edits.
    SnowSample Undisturbed(float x, float y) const;

    // One 4 cm advance of a single ski. Heading in radians towards +y,
    // penetration in metres below the current surface.
    void Stamp(float x, float y, float heading, float penetration);

    // One pole plant, with penetration measured below the current surface (m).
    void Puncture(float x, float y, float penetration);

private:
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
    Column Fresh(float gx, float gy) const;
    Column Read(int ix, int iy) const;
    Column& Edit(int ix, int iy);

    bool wetLayer = false;
    bool pillowLine = false;
    std::vector<Column> terrain;
    std::vector<std::vector<Column>> tiles;
};
}
