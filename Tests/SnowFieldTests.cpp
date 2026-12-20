// g++ -std=c++20 Tests/SnowFieldTests.cpp Source/Japow/Private/SnowField.cpp -o SnowFieldTests
#include "../Source/Japow/Private/SnowField.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <numbers>

namespace
{
using JapowSim::SnowField;
using JapowSim::SnowSample;

void Require(bool condition, const char* message)
{
    if (!condition)
    {
        std::fprintf(stderr, "SnowField failure: %s\n", message);
        std::exit(EXIT_FAILURE);
    }
}

void CheckTerrain()
{
    SnowField cold;
    SnowField wet;
    wet.Reset(true, 0.5f);
    bool dip = false;
    bool crest = false;
    bool rib = false;
    for (int i = 0; i <= 400; ++i)
    {
        const float x = static_cast<float>(i);
        const auto lane = cold.Sample(x, 1.5f);
        Require(lane.surface == 0.f && lane.depth == 1.2f && lane.water == 0.f, "uniform lane");
        const auto a = cold.Sample(x, -13.5f);
        const auto b = wet.Sample(x, -13.5f);
        Require(a.surface == b.surface && a.depth * 0.5f == b.depth, "depth scaling");
        Require(a.density >= 35.f && a.density <= 45.f && a.water == 0.f, "cold preset");
        Require(b.density >= 180.f && b.density <= 300.f && std::abs(b.water - 0.04f) < 1e-6f,
                "settled wet preset");
        dip |= a.surface < -0.3f;
        crest |= a.surface > 0.3f;
        rib |= a.depth < 0.12f;
    }
    Require(dip && crest && rib, "terrain relief and shallow cover");
}

// Integrate the 5 cm grid including half cells on the physical boundary.
void CheckBudget(const SnowField& before, const SnowField& after, int startX, int startY)
{
    double mass = 0.0;
    double liquid = 0.0;
    double transferred = 0.0;
    for (int ix = startX; ix <= startX + 120; ++ix)
    {
        for (int iy = startY; iy <= startY + 40; ++iy)
        {
            const float x = static_cast<float>(ix) / 20.f;
            const float y = static_cast<float>(iy) / 20.f;
            const auto a = before.Sample(x, y);
            const auto b = after.Sample(x, y);
            Require(std::abs((a.surface - a.depth) - (b.surface - b.depth)) < 2e-5f, "fixed bed");
            Require(b.compaction >= 0.f && b.compaction <= 1.f && b.depth > 0.f, "bounded state");
            const double area = 0.0025 * (ix == 8000 ? 0.5 : 1.0) * (iy == 300 ? 0.5 : 1.0);
            const double dm = area * (b.density * b.depth - a.density * a.depth);
            mass += dm;
            liquid += area * (b.water * b.depth - a.water * a.depth);
            if (dm > 0.0)
            {
                transferred += dm;
            }
        }
    }
    Require(transferred > 0.01 && std::abs(mass) < 1e-4, "bulk mass transfer (kg)");
    Require(std::abs(liquid) < 1e-7, "liquid conservation (m^3)");
}

float CheckTrack(bool wet)
{
    SnowField field;
    field.Reset(wet);
    const SnowField original = field;
    const auto fresh = original.Sample(22.f, 0.f);
    for (int i = 0; i <= 100; ++i)
    {
        field.Stamp(20.f + 0.04f * static_cast<float>(i), 0.f, 0.f, 0.24f);
    }
    const SnowSample rut = field.Sample(22.f, 0.f);
    Require(rut.surface < -0.1f && rut.density > fresh.density && rut.compaction > 0.f, "rut");
    Require(field.Sample(22.f, 0.05f).surface < 0.f && field.Sample(22.f, 0.15f).surface > 0.01f
            && field.Sample(22.f, -0.15f).surface > 0.01f, "ski width and both banks");
    CheckBudget(original, field, 380, -20);

    for (int i = -15; i <= 15; ++i)
    {
        field.Stamp(21.f, static_cast<float>(i) * 0.04f, std::numbers::pi_v<float> / 2.f, 0.25f);
    }
    Require(field.Sample(21.f, 0.5f).surface < 0.f, "rotated crossing");
    for (int i = 0; i < 100; ++i)
    {
        field.Stamp(400.f, 15.f, 0.4f, 10.f);
    }
    Require(field.Sample(22.f, 0.f).surface == rut.surface, "persistent edits");
    CheckBudget(original, field, 380, -20);
    CheckBudget(original, field, 7880, 260);
    field.Reset(wet);
    Require(field.Sample(22.f, 0.f).surface == fresh.surface, "reset clears tracks");
    return rut.surface;
}
}

int main()
{
    CheckTerrain();
    const float cold = CheckTrack(false);
    const float wet = CheckTrack(true);
    Require(cold < wet, "preset response at equal imposed penetration");
    std::printf("SnowField passed. Cold and wet residual surfaces: %.4f m, %.4f m\n", cold, wet);
}
