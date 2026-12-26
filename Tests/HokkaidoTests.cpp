// Compile as C++20 with SkiMotion.cpp, SnowField.cpp and SnowRun.cpp. Run from the repo root.
#include "../Source/Japow/Private/SnowRun.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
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
    Require(field.Sample(360, 361.2f).surface == 0.f, "pillow on a custom flat reference");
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
    bool feetLed = false;
    for (int i = 0; i < 12; ++i)
    {
        steer(-sign, 1);
        feetLed |= m.legLean * sign < 0.f && m.lean * sign > 0.f;
        Require(m.carve == 0.f, "reversal preloaded the next turn");
    }
    Require(feetLed && m.legLean * sign < 0.f, "feet failed to lead hip crossover within 100 ms");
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

void CheckEastGeometry(const SnowField& field)
{
    const auto& world = *field.Mountain();
    // Walk the near mesh in 10 cm increments. Even a steep wall must
    // advance in world X once the slope frame is rotated 24 degrees.
    constexpr float sin24 = .40673664f;
    constexpr float cos24 = .91354546f;
    for (int j = 3410; j <= 3840; ++j)
    {
        const float y = j / 10.f;
        float previous = world.AuthoredHeight(339.9f, y);
        for (int i = 3400; i <= 5480; ++i)
        {
            const float x = i / 10.f;
            const float z = world.AuthoredHeight(x, y);
            const float snow = EastPillowSnow(x, y);
            Require(snow >= 0.f && snow <= 1.f, "invalid snow weight");
            Require(.1f * cos24 + (z - previous) * sin24 > 0.f, "riser folds backwards");
            if (i > 3400)
            {
                Require(.1f * sin24 - (z - previous) * cos24 > 0.f, "uphill pillow or runout");
            }
            if (i == 3400 || i >= 4360 || j == 3410 || j >= 3790)
            {
                Require(z == world.BakedHeight(x, y) && snow == 0.f, "staircase seam");
            }
            previous = z;
        }
    }
    const auto checkAnchor = [&](const EastPillow& cap)
    {
        const float top = world.BakedHeight(cap.x, cap.y) + cap.height;
        Require(field.Sample(cap.x, cap.y).surface == top && world.At(cap.x, cap.y).relief == top &&
                EastPillowSnow(cap.x, cap.y) == 1.f, "rock and snow crown anchors differ");
    };
    for (const auto& cap : EastPillowFlanks)
    {
        checkAnchor(cap);
        Require(std::abs(field.Sample(cap.x, cap.y).depth - 1.f) < .001f, "flank depth");
    }
    const float fall = world.AuthoredHeight(348, 360) - world.AuthoredHeight(420, 360);
    const float pitch = 24.f + std::atan2(fall, 72.f) * 57.29578f;
    std::printf("East headwall %.2f degrees, %.2f m vertical, %.2f m horizontal\n",
                pitch, 72 * sin24 + fall * cos24, 72 * cos24 - fall * sin24);
    Require(pitch > 68.f && pitch < 72.f, "headwall pitch");
    const EastLedge* previous = nullptr;
    for (const auto& cap : EastPillows)
    {
        Require(std::abs(field.Sample(cap.x, cap.y).depth - 1.f) < .001f, "main cap depth");
        const float rim = EastPillowRim(cap, cap.y);
        const float foot = EastPillowFoot(cap, cap.y);
        const float start = previous ? EastPillowFoot(*previous, cap.y) : 348.f;
        const auto z = [&](float x) { return field.Undisturbed(x, cap.y).surface; };
        const float rise = z(rim) - z(start);
        const float tread = 24.f - std::atan2(rise, rim - start) * 57.29578f;
        const float drop = (foot - rim) * sin24 + (z(rim) - z(foot)) * cos24;
        const float face = 24.f + std::atan2(z(rim) - z(foot), foot - rim) * 57.29578f;
        std::printf("Rim %.1f: %.2f m tread %.1f deg, face %.1f deg, drop %.2f m\n",
                    rim, rim - start, tread, face, drop);
        Require(tread >= 0.f && tread < 32.f && rim - start < 7.f, "steep or long tread");
        Require(drop >= 6.8f && drop <= 9.2f && face > 82.f && face < 90.f, "shallow riser");
        Require(EastPillowSnow(rim, cap.y) > .8f && EastPillowSnow(foot, cap.y) < .05f, "snow on wall");
        previous = &cap;
    }
    // Sight line from a standing start to the edge of the first fall.
    const float lip = EastPillowRim(EastPillows.front(), 360);
    Require(lip > 348.f && lip <= 353.f, "first pillow too far from drop");
    const float eye = field.Sample(345, 360).surface + 1.7f;
    // Clear the rolled snow edge at ski-tip height.
    const float top = field.Sample(lip, 360).surface + .07f;
    for (int i = 1; i < 120; ++i)
    {
        const float t = i / 120.f;
        Require(field.Sample(std::lerp(345.f, lip, t), 360).surface <
                std::lerp(eye, top, t), "first pillow hidden by approach");
    }
}

void CheckEastPillows(SnowField& field)
{
    CheckEastGeometry(field);
    for (bool wet : {false, true})
    {
        for (float y : {360.f, 376.f})
        {
            field.Reset(wet);
            SnowRun run;
            run.Begin(field, 345, y);
            run.ToggleMovement(field);
            const auto& m = run.motion;
            int airTicks = 0;
            int wallTicks = 0;
            int unloaded = 0;
            float takeoff = 0.f, vertical = 0.f, entry = 0.f;
            float clearance = 0.f;
            std::size_t contacts = 0;
            int station = 3451;
            float lastHeight = field.Undisturbed(345, y).surface;
            for (int tick = 0; tick < 120 * 90 && m.x < 548; ++tick)
            {
                const float oldX = m.x;
                const float oldY = m.y;
                run.Advance(Tick, {}, field);
                Require(std::isfinite(m.speed) && m.y >= 341.f && m.y <= 384.f, "lost East line");
                Require(m.hipHeight > (std::max)(m.skis[0].height, m.skis[1].height),
                        "landing drove hips below a ski");
                // Also follow the actual lateral drift between landings.
                while (station / 10.f <= m.x)
                {
                    const float x = station / 10.f;
                    const float pathY = std::lerp(oldY, m.y, (x - oldX) / (m.x - oldX));
                    const float height = field.Undisturbed(x, pathY).surface;
                    Require(height - lastHeight < .1f * std::tan(24.f / 57.29578f), "uphill unsteered route");
                    lastHeight = height;
                    ++station;
                }
                const bool airborne = m.skis[0].load + m.skis[1].load == 0.f;
                if (m.x >= 350.f && m.x <= 421.f)
                {
                    ++wallTicks;
                    unloaded += airborne;
                }
                if (airborne)
                {
                    if (!airTicks)
                    {
                        takeoff = m.x;
                        vertical = .91354546f * m.hipSpeed - .40673664f * m.speed * std::cos(m.heading);
                        entry = m.speed;
                        clearance = 0.f;
                    }
                    ++airTicks;
                    const float ski = .5f * (m.skis[0].height + m.skis[1].height);
                    clearance = (std::max)(clearance, ski - field.Undisturbed(m.x, m.y).surface);
                    continue;
                }
                // A fast line can skip several rungs before loading a ski.
                // Count the final landing on the apron, but time only the wall.
                if (takeoff <= 420.f && airTicks >= 30 && clearance >= 1.f)
                {
                    Require(vertical < 0.f, "neutral lip launched the skier upward");
                    Require(contacts || entry > 4.f, "too little run-in speed");
                    Require(y == 360.f && m.x < 440.f, "air on bypass or overshot apron");
                    std::printf("%s East %.1f to %.1f, %.2f s, %.2f m clearance, entry %.2f m/s, vertical %.2f m/s\n",
                                wet ? "Wet" : "Dry", takeoff, m.x, airTicks * Tick, clearance, entry, vertical);
                    ++contacts;
                }
                airTicks = 0;
            }
            Require(m.x >= 548.f && m.speed > 5.f, "East exit stalled");
            std::printf("%s y=%.0f: %.2f s unloaded of %.2f s (%.1f%%), %zu reloads, exit %.1f m/s\n",
                        wet ? "Wet" : "Dry", y, unloaded * Tick, wallTicks * Tick,
                        100.f * unloaded / wallTicks, contacts, m.speed);
            Require(y != 360.f || (contacts >= 6 && unloaded * 2 >= wallTicks), "incomplete East chain");
        }

        // Isolate every lip from the momentum and rebound of earlier falls.
        for (const auto& cap : EastPillows)
        {
            field.Reset(wet);
            SnowRun run;
            const float rim = EastPillowRim(cap, cap.y);
            const float foot = EastPillowFoot(cap, cap.y);
            run.Begin(field, rim - 1.4f, cap.y);
            run.motion.speed = 1.f;
            run.ToggleMovement(field);
            const auto& m = run.motion;
            int air = 0;
            float vertical = 0.f;
            for (int tick = 0; tick < 120 * 6; ++tick)
            {
                run.Advance(Tick, {}, field);
                if (m.skis[0].load + m.skis[1].load == 0.f)
                {
                    if (!air)
                    {
                        vertical = .91354546f * m.hipSpeed - .40673664f * m.speed * std::cos(m.heading);
                    }
                    ++air;
                }
                else if (m.x >= foot)
                {
                    break;
                }
                else
                {
                    air = 0;
                }
            }
            Require(vertical < 0.f && air >= 48 && m.x > foot && m.x < foot + 5.f &&
                    m.skis[0].load + m.skis[1].load > 0.f, "slow ski-off failed");
            std::printf("%s 1 m/s step-off %.1f: %.2f s air, landed %.1f\n",
                        wet ? "Wet" : "Dry", rim, air * Tick, m.x);
        }
    }
}

void CheckBlenderTerrain()
{
    std::ifstream file("Content/Mountain/Hokkaido.bin", std::ios::binary);
    const std::vector<std::uint8_t> bytes(std::istreambuf_iterator<char>{file}, {});
    HokkaidoMountain world;
    Require(!world.LoadBlenderGrid({}) && world.LoadBlenderGrid(bytes), "Blender grid import");
    SnowField field{world};
    constexpr int side = HokkaidoMountain::BlenderSide;
    constexpr int step = HokkaidoMountain::BlenderSpacing;
    const auto height = [&](int i, int j)
    {
        const int k = 2 * (i * side + j);
        const int cm = bytes[k] + 256 * int(bytes[k + 1]);
        return (cm < 32768 ? cm : cm - 65536) * .01f;
    };
    for (int i = 0; i < side; ++i)
    {
        for (int j = 0; j < side; ++j)
        {
            const float x = float(i * step);
            const float y = float(j * step - HokkaidoMountain::HalfWidth);
            Require(world.BakedHeight(x, y) == height(i, j) &&
                    field.Sample(x, y).surface == height(i, j) + EastPillowRelief(x, y),
                    "Blender vertex or runtime relief mismatch");
            if (i == side - 1 || j == side - 1)
            {
                continue;
            }
            // Off both the half-metre cover grid and the 5 cm track grid.
            const float edge = .21875f * height(i + 1, j) + .28125f * height(i, j + 1);
            const float a = field.Undisturbed(x + .875f, y + 1.125f).surface;
            const float b = field.Sample(x + 2.875f, y + 3.125f).surface;
            Require(std::abs(a - (.5f * height(i, j) + edge + EastPillowRelief(x + .875f, y + 1.125f))) < .0001f &&
                    std::abs(b - (.5f * height(i + 1, j + 1) + edge + EastPillowRelief(x + 2.875f, y + 3.125f))) < .0001f,
                    "contact cut across triangle diagonal");
        }
    }
    Require(field.EditedTileCount() == 0, "sampling mesh materialized tracks");
    CheckEastPillows(field);
    const float lip = field.Sample(64, 0).surface;
    field.Stamp(64, 0, 0, .25f);
    Require(field.Sample(64, 0).surface < lip && field.Undisturbed(64, 0).surface == lip,
            "deformation changed the imported base");

    // Same starts as SnowGym. Even without steering, each must clear a
    // natural takeoff, reconnect with the snow and keep running to the fan.
    struct Drop { float x, y; };
    for (Drop start : {Drop{4, 0}, Drop{268, -160}, Drop{345, 360}, Drop{1428, -30}, Drop{2888, -1080}})
    {
        field.Reset(false);
        SnowRun run;
        run.Begin(field, start.x, start.y);
        run.ToggleMovement(field);
        int ticks = 0, flight = 0, landings = 0;
        float peakSpeed = 0.f;
        while (run.moving && ticks < 120 * 300)
        {
            run.Advance(Tick, {}, field);
            const auto& m = run.motion;
            Require(std::isfinite(m.speed) && std::isfinite(m.hipHeight) && !m.hitBoundary,
                    "unstable baked descent");
            peakSpeed = (std::max)(peakSpeed, m.speed);
            if (m.skis[0].load + m.skis[1].load == 0.f)
            {
                ++flight;
            }
            else
            {
                if (flight >= 30)
                {
                    ++landings;
                }
                flight = 0;
            }
            ++ticks;
        }
        Require(run.AtEnd() && peakSpeed > 17.f && landings >= 3, "drop lacks speed, airs or exit");
        std::printf("Drop %.0f,%.0f: %.1f s, peak %.1f m/s, %d landings after >=250 ms unloaded\n",
                    start.x, start.y, ticks * Tick, peakSpeed, landings);
    }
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
    CheckBlenderTerrain();
}
