// Compile as C++20 with SkiMotion.cpp, SnowField.cpp and SnowRun.cpp.
#include "../Source/Japow/Private/SnowRun.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace
{
using namespace JapowSim;
constexpr float Tick = 1.f / 120.f;

void Require(bool condition, const char* message)
{
    if (!condition)
    {
        std::fprintf(stderr, "Hokkaido failure: %s\n", message);
        std::exit(EXIT_FAILURE);
    }
}

bool Same(SnowSample a, SnowSample b)
{
    return a.surface == b.surface && a.depth == b.depth && a.density == b.density &&
           a.water == b.water && a.compaction == b.compaction;
}

void CheckWorld()
{
    SnowField field{HokkaidoMountain{}};
    const auto& world = *field.Mountain();
    Require(field.Length() == 4096 && field.HalfWidth() == 2048 && !field.HasPillows(), "extent");
    Require(world.At(100.f, 0.f).biome == HokkaidoBiome::VolcanicRidge &&
            world.At(850.f, 350.f).biome == HokkaidoBiome::PowderBowl &&
            world.At(1830.f, 425.f).biome == HokkaidoBiome::ErmanBirch &&
            world.At(3000.f, 900.f).biome == HokkaidoBiome::EzoSpruce &&
            world.At(3000.f, -220.f).biome == HokkaidoBiome::StreamGully &&
            world.At(3650.f, 100.f).biome == HokkaidoBiome::OnsenValley, "ridge to valley regions");

    const auto first = field.Sample(401.25f, -1900.5f);
    for (int x = 0; x <= field.Length(); x += 16)
    {
        for (int y = -field.HalfWidth(); y <= field.HalfWidth(); y += 16)
        {
            const auto snow = field.Sample(float(x), float(y));
            Require(snow.surface == world.At(float(x), float(y)).relief && snow.depth > 0.f &&
                    snow.density >= 35.f && snow.density <= 45.f && snow.water == 0.f, "fresh cover");
        }
    }
    Require(field.EditedTileCount() == 0 && Same(first, field.Sample(401.25f, -1900.5f)),
            "read-only exploration allocated tiles or changed terrain");
    Require(!Same(first, field.Sample(400.f, -15.f)), "clamped to old course");
}

void CheckAuthoring()
{
    HokkaidoMountain world;
    Require(world.SetHeightmap(2048, {0, 2, 4, 6, 8, 10, 12, 14, 16}) &&
            world.SetLandmarks({{"KotanBridge", 1024.f, -1024.f, 0.7f}}), "authored inputs");
    const float nan = std::numeric_limits<float>::quiet_NaN();
    Require(!world.SetHeightmap(0, {}) && !world.SetHeightmap(3, {}) &&
            !world.SetHeightmap(2048, {1}) && !world.SetHeightmap(4096, {0, 0, nan, 0}) &&
            !world.SetLandmarks({{"Bad", 12.f, 2049.f, 0.f}}), "invalid import accepted");

    SnowField field{world};
    const auto& anchor = field.Mountain()->Landmarks().at(0);
    Require(anchor.asset == "KotanBridge" && anchor.yaw == 0.7f &&
            field.Sample(anchor.x, anchor.y).surface == 4.f &&
            field.Sample(4096.f, 2048.f).surface == 16.f &&
            field.Sample(2048.f, -2048.f).surface == 6.f, "heightmap axes and placement");
    const auto powder = field.Sample(anchor.x, anchor.y);
    field.Reset(true, 0.5f);
    field.Stamp(anchor.x, anchor.y, 0.f, 0.3f);
    const auto fresh = field.Undisturbed(anchor.x, anchor.y);
    Require(fresh.surface == 4.f && fresh.depth == 0.5f * powder.depth &&
            std::abs(fresh.water - 0.04f) < 1e-6f && fresh.density > 180.f &&
            field.Sample(anchor.x, anchor.y).surface < fresh.surface, "authored snow response");
}

void CheckSeamAndEdges(bool wet)
{
    SnowField field{HokkaidoMountain{}};
    field.Reset(wet);
    field.Puncture(-0.01f, 0.f, 0.2f);
    field.Stamp(4096.1f, 0.f, 0.f, 0.2f);
    field.Stamp(3000.f, -2048.1f, 0.f, 0.2f);
    Require(field.EditedTileCount() == 0, "outside stamp");
    // At x=3072 and y=-1024 the footprint crosses four 80 cm tiles.
    // Integrate the same stencil at all four physical corners with half cells.
    const auto checkBudget = [&](int x, int y)
    {
        field.Stamp(float(x), float(y), 0.45f, 0.25f);
        field.Puncture(float(x), float(y), 0.18f);
        double mass = 0.0;
        double liquid = 0.0;
        double bank = 0.0;
        for (int i = x * 20 - 6; i <= x * 20 + 6; ++i)
        {
            for (int j = y * 20 - 6; j <= y * 20 + 6; ++j)
            {
                if (i < 0 || i > 81920 || std::abs(j) > 40960)
                {
                    continue;
                }
                const double area = 0.0025 * (i == 0 || i == 81920 ? 0.5 : 1.0)
                                          * (std::abs(j) == 40960 ? 0.5 : 1.0);
                const auto a = field.Undisturbed(i / 20.f, j / 20.f);
                const auto b = field.Sample(i / 20.f, j / 20.f);
                const double dm = area * (b.density * b.depth - a.density * a.depth);
                mass += dm;
                liquid += area * (b.water * b.depth - a.water * a.depth);
                bank += (std::max)(0.0, dm);
                Require(std::abs((a.surface - a.depth) - (b.surface - b.depth)) < 2e-5f, "bed shifted");
            }
        }
        Require(bank > 0.001 && std::abs(mass) < 1e-4 && std::abs(liquid) < 1e-7, "seam mass or water");
    };
    checkBudget(3072, -1024);
    Require(field.EditedTileCount() == 4, "seam tile count");
    const auto rut = field.Sample(3072.f, -1024.f);
    Require(rut.compaction > 0.f && field.Sample(3071.975f, -1024.025f).compaction > 0.f,
            "discontinuous seam");
    Require(field.Sample(3072.f, -1023.6f).compaction == 0.f, "opposite ski packed");
    for (int x : {0, 4096})
    {
        for (int y : {-2048, 2048})
        {
            checkBudget(x, y);
            Require(Same(field.Sample(float(x), float(y)), field.Sample(x ? 5000.f : -1.f, y * 2.f)),
                    "edge clamp");
        }
    }
    Require(Same(rut, field.Sample(3072.f, -1024.f)), "remote edits lost track");
    field.Reset(wet);
    Require(field.EditedTileCount() == 0 && field.Sample(3072.f, -1024.f).compaction == 0.f, "reset");
}

void CheckRemoteContacts()
{
    HokkaidoMountain world;
    Require(world.SetHeightmap(4096, {0, 0, 0, 0}), "flat reference slope");
    SnowField field{world};
    SnowRun run;
    run.Begin(field);
    auto& m = run.motion;
    m.x = 3072.f;
    m.y = -1024.f;
    m.speed = 6.f;
    // Leave a hole at all three left contact strips. The right boot
    // should still pick up load and carve its own line on the first tick.
    for (float offset : {-ContactArm, 0.f, ContactArm})
    {
        field.Puncture(m.x + offset, m.y - 0.2f, 0.25f);
    }
    run.Advance(Tick, {}, field);
    Require(run.enteredTrack && !m.hitBoundary && m.x > 3072.f, "remote track crossing");
    Require(m.skis[0].load == 0.f && m.skis[1].load > 0.f &&
            !run.stampedThisStep[0] && run.stampedThisStep[1], "independent ski contacts");

    for (float sign : {-1.f, 1.f})
    {
        run.Begin(field);
        m.y = sign * 2046.999f;
        m.speed = 6.f;
        m.heading = sign * 1.2f;
        run.Advance(Tick, {}, field);
        Require(m.hitBoundary && m.y == sign * 2047.f, "mountain side boundary");
    }
}

void CheckLinkedCarves(bool wet, float sign)
{
    SnowField field{HokkaidoMountain{}};
    field.Reset(wet);
    SnowRun run;
    run.Begin(field);
    auto& m = run.motion;
    m.speed = 11.f;
    const auto steer = [&](float direction, int ticks)
    {
        for (int i = 0; i < ticks; ++i)
        {
            run.Advance(Tick, {.steer = direction}, field);
        }
    };
    steer(0.f, 60);
    const float entrySpeed = m.speed;
    steer(sign, 24);
    Require(m.legLean * sign > 0.5f && m.carve == 0.f, "short swing committed to a carve");
    steer(sign, 276);
    Require(m.carve > 0.8f && m.heading * sign > 1.f && m.y * sign > 15.f
            && m.speed > entrySpeed * 0.75f, "stick-only carve lost travel or speed");

    // The feet switch sides before the hips. Keep the same new input
    // through the fall line and measure the return traverse on the snow.
    steer(-sign, 12);
    Require(m.legLean * sign < 0.f && m.lean * sign > 0.f && m.carve == 0.f,
            "reversal preloaded the next turn");
    const float y = m.y;
    steer(-sign, 348);
    Require(m.heading * sign < -1.f && (y - m.y) * sign > 5.f && std::abs(m.slip) < 0.1f
            && m.speed > entrySpeed * (wet ? 0.65f : 0.85f), "held reversal failed to carve back across the hill");
}

void CheckStoppingDistance(bool wet)
{
    SnowField field{HokkaidoMountain{}};
    field.Reset(wet);
    SnowRun run;
    run.Begin(field);
    auto& m = run.motion;
    m.speed = 11.f;
    for (int i = 0; i < 60; ++i)
    {
        run.Advance(Tick, {}, field);
    }
    Require(m.speed > 11.f && m.speed < 13.f, "unexpected brake entry speed");
    const float start = m.x;
    for (int i = 0; i < 480; ++i)
    {
        run.Advance(Tick, {.brake = 1.f}, field);
    }
    Require(m.speed == 0.f && m.x - start > 14.f && m.x - start < 22.f,
            "full brake stopped abruptly or failed to stop within the runout");
}

void CheckHandLedTurns(bool wet, float sign)
{
    // Condensed from 30.806–41.901 s of the two-stick capture. Hold each
    // representative post-deadzone input until the indicated 120 Hz tick.
    // No brake, edge trigger or tuck was present during this sequence.
    struct Phase
    {
        int endTick;
        SkiInput input;
    };
    constexpr Phase phases[] = {
        {42,   {.steer = -0.8f}},
        {77,   {.steer = 0.6f, .aft = -0.3f, .sweep = 0.5f}},
        {115,  {.steer = 0.3f, .aft = -0.45f, .sweep = 1.f}},
        {176,  {.aft = -0.95f, .sweep = 1.f}},
        {218,  {}},
        {247,  {.steer = -1.f, .sweep = -0.5f}},
        {301,  {}},
        {318,  {.sweep = -0.9f}},
        {429,  {.steer = -1.f, .aft = -0.15f, .sweep = -1.f, .pressure = -0.1f}},
        {454,  {.steer = -0.85f, .aft = -0.5f}},
        {523,  {}},
        {590,  {.steer = 0.7f, .aft = -0.15f, .sweep = 0.85f}},
        {665,  {.steer = 0.35f, .aft = -0.85f, .sweep = 0.95f, .pressure = 0.1f}},
        {739,  {}},
        {882,  {.steer = -0.95f, .aft = -0.3f, .sweep = -1.f}},
        {972,  {.steer = -0.95f, .aft = -0.3f, .sweep = -0.3f, .pressure = 0.9f}},
        {987,  {.sweep = 0.45f, .pressure = 0.75f}},
        {1278, {.steer = 0.97f, .aft = -0.1f, .sweep = 0.82f, .pressure = 0.38f}},
        {1331, {.steer = -0.7f, .aft = -0.6f, .sweep = -1.f, .pressure = -0.1f}},
    };
    SnowField field{HokkaidoMountain{}};
    field.Reset(wet);
    SnowRun run;
    run.Begin(field, 2693.f, -231.f);
    auto& m = run.motion;
    m.speed = 10.31f;
    m.heading = -0.645f * sign;
    for (auto& ski : m.skis)
    {
        ski.yaw = m.heading;
    }
    int tick = 0;
    for (auto phase : phases)
    {
        phase.input.steer *= sign;
        phase.input.sweep *= sign;
        for (; tick < phase.endTick; ++tick)
        {
            run.Advance(Tick, phase.input, field);
            Require(m.speed > (wet ? 4.f : 6.f), "hand-led turn braked to a crawl");
        }
        if (tick == 972 || tick == 1278)
        {
            Require(m.heading * phase.input.steer > 0.7f, "sweep failed to carry travel across the fall line");
        }
    }
}

void CheckDescent()
{
    SnowField field{HokkaidoMountain{}};
    SnowRun run;
    run.Begin(field);
    run.ToggleMovement(field);
    int ticks = 0;
    while (run.moving && ticks < 120 * 600)
    {
        run.Advance(Tick, {}, field);
        ++ticks;
    }
    Require(run.AtEnd() && run.motion.x == 4094.f && run.motion.speed == 0.f, "mountain finish");
    Require(field.EditedTileCount() > 5000 && field.EditedTileCount() < 20000, "sparse descent");
    std::printf("Hokkaido descent %d ticks, %zu edited tiles\n", ticks, field.EditedTileCount());
    run.ToggleMovement(field);
    for (int i = 0; i < 240; ++i)
    {
        run.Advance(Tick, {}, field);
    }
    Require(run.crossings > 0, "lost approach tracks on retry");
}
}

int main()
{
    CheckWorld();
    CheckAuthoring();
    CheckSeamAndEdges(false);
    CheckSeamAndEdges(true);
    CheckRemoteContacts();
    for (bool wet : {false, true})
    {
        CheckStoppingDistance(wet);
        for (float sign : {-1.f, 1.f})
        {
            CheckLinkedCarves(wet, sign);
            CheckHandLedTurns(wet, sign);
        }
    }
    CheckDescent();
}
