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
        if (x >= 80.f)
        {
            const auto lane = cold.Sample(x, 1.5f);
            Require(lane.surface == 0.f && lane.depth == 1.2f && lane.water == 0.f, "uniform lane");
        }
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

void CheckRoller()
{
    SnowField field;
    const auto height = [&](float x, float y) { return field.Undisturbed(x, y).surface; };
    constexpr float h = 0.25f;
    float peakGradient = 0.f;
    float peakAcceleration = 0.f;
    for (float x = h; x < 80.f; x += h)
    {
        for (float y = -14.75f; y < 15.f; y += h)
        {
            const float z = height(x, y);
            const float left = height(x, y - h);
            const float right = height(x, y + h);
            const float ahead = height(x + h, y);
            const float behind = height(x - h, y);
            const float gradient = std::hypot(ahead - behind, right - left) / (2.f * h);
            if (gradient > peakGradient)
            {
                peakGradient = gradient;
            }
            // Largest absolute Hessian eigenvalue bounds curvature in any direction.
            const float xx = (ahead + behind - 2.f * z) / (h * h);
            const float yy = (left + right - 2.f * z) / (h * h);
            const float xy = (height(x + h, y + h) - height(x + h, y - h)
                            - height(x - h, y + h) + height(x - h, y - h)) / (4.f * h * h);
            const float acceleration = 13.f * 13.f * 0.5f
                                     * (std::abs(xx + yy) + std::hypot(xx - yy, 2.f * xy));
            Require(gradient <= 0.20f && acceleration < 5.f, "smooth turn section");
            if (acceleration > peakAcceleration)
            {
                peakAcceleration = acceleration;
            }
        }
    }
    Require(height(42.5f, 0.f) == 2.25f && height(17.5f, 0.f) == 0.f
            && height(67.5f, 0.f) == 0.f, "center roller extent");
    Require(height(31.5f, 0.2f) - height(31.5f, -0.2f) > 0.03f
            && height(53.5f, -0.2f) - height(53.5f, 0.2f) > 0.03f, "reversing crossfall");
    Require(field.Sample(42.5f, 0.2f).depth - field.Sample(42.5f, -0.2f).depth > 0.05f,
            "unequal cover at ski spacing");
    std::printf("Turn section peak gradient %.4f, acceleration bound %.3f m/s^2\n",
                peakGradient, peakAcceleration);
}

// Integrate the 5 cm grid including half cells on the physical boundary.
void CheckBudget(const SnowField& before, const SnowField& after, int startX, int startY,
                 double minimumTransfer = 0.01)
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
    Require(transferred > minimumTransfer && std::abs(mass) < 1e-4, "bulk mass transfer (kg)");
    Require(std::abs(liquid) < 1e-7, "liquid conservation (m^3)");
}

void CheckPuncture(bool wet)
{
    SnowField field;
    field.Reset(wet);
    const SnowField original = field;
    // Halfway between four vertices at a tile boundary.
    constexpr float x = 42.425f;
    constexpr float y = -0.025f;
    const auto fresh = field.Undisturbed(x, y);
    field.Puncture(x, y, 0.18f);
    const auto hole = field.Sample(x, y);
    Require(fresh.surface - hole.surface > 0.09f && hole.compaction > 0.f, "basket hole");
    Require(field.Sample(42.55f, 0.f).surface > field.Undisturbed(42.55f, 0.f).surface
            && field.Sample(42.65f, 0.f).surface == field.Undisturbed(42.65f, 0.f).surface,
            "compact pole rim");
    CheckBudget(original, field, 790, -20);
    field.Stamp(42.5f, 0.f, 0.4f, 0.25f);
    const auto clean = field.Undisturbed(x, y);
    Require(clean.surface == fresh.surface && clean.depth == fresh.depth && clean.water == fresh.water
            && clean.density == fresh.density && clean.compaction == 0.f, "edits isolated from terrain");
    field.Puncture(400.f, 15.f, 0.18f);
    CheckBudget(original, field, 7880, 260, 0.001);
    Require(field.Sample(x, y).surface < fresh.surface, "persistent hole");
    CheckBudget(original, field, 790, -20);
    field.Reset(wet);
    Require(field.Sample(x, y).surface == fresh.surface, "reset clears hole");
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
    Require(rut.surface < fresh.surface - 0.1f && rut.density > fresh.density && rut.compaction > 0.f, "rut");
    const auto edit = [&](float y) { return field.Sample(22.f, y).surface - original.Sample(22.f, y).surface; };
    Require(edit(0.05f) < 0.f && edit(0.15f) > 0.01f && edit(-0.15f) > 0.01f, "ski width and both banks");
    CheckBudget(original, field, 380, -20);

    for (int i = -15; i <= 15; ++i)
    {
        field.Stamp(21.f, static_cast<float>(i) * 0.04f, std::numbers::pi_v<float> / 2.f, 0.25f);
    }
    Require(field.Sample(21.f, 0.5f).surface < original.Sample(21.f, 0.5f).surface, "rotated crossing");
    for (int i = 0; i < 100; ++i)
    {
        field.Stamp(400.f, 15.f, 0.4f, 10.f);
    }
    Require(field.Sample(22.f, 0.f).surface == rut.surface, "persistent edits");
    CheckBudget(original, field, 380, -20);
    CheckBudget(original, field, 7880, 260);
    field.Reset(wet);
    Require(field.Sample(22.f, 0.f).surface == fresh.surface, "reset clears tracks");
    return rut.surface - fresh.surface;
}
}

int main()
{
    CheckTerrain();
    CheckRoller();
    CheckPuncture(false);
    CheckPuncture(true);
    const float cold = CheckTrack(false);
    const float wet = CheckTrack(true);
    Require(cold < wet, "preset response at equal imposed penetration");
    std::printf("SnowField passed. Cold and wet residual surfaces: %.4f m, %.4f m\n", cold, wet);
}
