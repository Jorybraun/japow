// Compile as C++20 with SkiMotion.cpp, SnowField.cpp and SnowRun.cpp.
#include "../Source/Japow/Private/SnowRun.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <numbers>

namespace
{
using namespace JapowSim;
constexpr float Tick = 1.f / 120.f;

void Require(bool condition, const char* message)
{
    if (!condition)
    {
        std::puts(message);
        std::exit(EXIT_FAILURE);
    }
}

void CheckLinkedTurns(bool wet, float direction)
{
    SnowField field;
    field.Reset(wet);
    SnowRun run;
    run.Begin(field);
    int arcs = 0;
    float next = direction;
    float plantX = 0.f;
    float plantY = 0.f;
    float minLoad = 10000.f;
    float maxLoad = 0.f;
    for (int tick = 0; tick < 1080; ++tick)
    {
        const int phase = (std::max)(0, tick - 360);
        const float wave = std::sin(2.f * std::numbers::pi_v<float> * phase / 300.f);
        const auto before = run.motion;
        run.Advance(Tick, {direction * 0.85f * wave}, field);
        const auto& m = run.motion;
        Require(std::isfinite(m.speed) && m.x >= before.x && std::abs(m.y) < 14.f, "Lost the line");
        if (tick >= 360)
        {
            Require(m.speed > 4.f, "One-stick turn stalled");
            const float load = m.skis[0].load + m.skis[1].load;
            minLoad = (std::min)(load, minLoad);
            maxLoad = (std::max)(load, maxLoad);
            if (next * (m.heading - before.heading) / Tick > 0.20f)
            {
                ++arcs;
                next = -next;
            }
        }
        const auto& pole = m.pole;
        if (run.plantedThisStep)
        {
            plantX = pole.x;
            plantY = pole.y;
            const float oldEdge = before.skis[0].edge + before.skis[1].edge;
            Require(pole.side == (oldEdge > 0.f ? 0 : 1), "Wrong outside pole");
            Require(field.Sample(plantX, plantY).compaction > 0.f, "Plant left no puncture");
            Require(pole.z < field.Undisturbed(plantX, plantY).surface, "Pole missed surface");
        }
        if (pole.planted)
        {
            Require(pole.x == plantX && pole.y == plantY, "Planted tip moved");
            Require(pole.support > 0.f && pole.support <= 46.01f, "Plant support out of range");
        }
        else
        {
            Require(pole.support == 0.f, "Pole force after release");
        }
    }
    std::printf("wet %d direction %+.0f arcs %d plants %d exit %.2f m/s total support %.1f..%.1f N\n",
                wet, direction, arcs, run.plants, run.motion.speed, minLoad, maxLoad);
    Require(arcs >= 4 && run.plants == 4, "Missing reversal or extra pole plant");
    Require(maxLoad - minLoad > 100.f, "Combined support stayed fixed");
}

// Approximate lateral pelvis travel from the pressure stance. Measure the
// actual path independently from successive positions.
float HipY(const SkiMotion& m)
{
    return m.y - (0.15f + m.hipSetback + 0.11f * (std::min)(m.trim, 0.f)) * std::sin(m.heading)
               + 0.41f * std::sin(m.lean) * std::cos(m.heading);
}

void CheckCarvePath(bool wet, float direction)
{
    SnowField field;
    field.Reset(wet);
    SnowRun run;
    run.Begin(field);
    auto& m = run.motion;
    m.speed = 11.f;
    for (int tick = 0; tick < 60; ++tick)
    {
        run.Advance(Tick, {}, field);
    }

    const auto start = m;
    SkiInput input{.steer = direction, .pressure = 1.f};
    input.SetTriggers(direction < 0.f ? 1.f : 0.f, direction > 0.f ? 1.f : 0.f);
    float length = 0.f;
    float travel = 0.f;
    float yaw = 0.f;
    for (int tick = 1; tick <= 162; ++tick)
    {
        const float x = m.x;
        const float y = m.y;
        run.Advance(Tick, input, field);
        const float dx = m.x - x;
        const float dy = m.y - y;
        length += std::hypot(dx, dy);
        travel = std::atan2(dy, dx);
        yaw = 0.5f * (m.skis[0].yaw + m.skis[1].yaw);
        Require(!m.hitBoundary && m.speed > 8.f && std::abs(travel - m.heading) < 0.001f,
                "Hard turn lost travel or reported the wrong velocity");
        if (tick == 8)
        {
            Require(m.pole.side == (direction < 0.f ? 1 : 0) && m.pole.reach > 0.3f
                    && !m.pole.planted && std::abs(travel) < 0.02f,
                    "Outside hand did not lead the arc");
        }
        if (tick == 24)
        {
            Require(direction * travel > 0.10f && direction * (m.y - start.y) > 0.08f,
                    "Skis swivelled without early lateral acceleration");
        }
        if (tick >= 60)
        {
            Require(direction * travel > 0.35f && std::abs(yaw - travel) < 0.14f,
                    "Ski yaw outran the COM trajectory");
        }
    }
    const float displacement = m.y - start.y;
    const float hip = HipY(m) - HipY(start);
    const float radius = length / std::abs(travel - start.heading);
    constexpr float degrees = 180.f / std::numbers::pi_v<float>;
    std::printf("wet %d ski %+.1f deg, travel %+.1f deg, COM %+.2f m, hip %+.2f m, mean radius %.2f m\n",
                wet, yaw * degrees, travel * degrees, displacement, hip, radius);
    Require(std::abs(direction * travel * degrees - 60.f) < 5.f
            && direction * displacement > 6.f && direction * hip > 6.f && radius > 10.f && radius < 17.f,
            "Hard carve failed to bend the actual path");
    Require(direction * 0.41f * std::sin(m.lean) > 0.27f, "Hips failed to move inside the loaded arc");
    Require(direction * m.torsoYaw > 0.35f && direction * m.torsoYaw < direction * travel,
            "Torso counter-rotated away from the carve or locked to the feet");
    for (int tick = 0; tick < 12; ++tick)
    {
        run.Advance(Tick, {.pressure = 1.f}, field);
    }
    input.steer = -direction;
    input.SetTriggers(direction > 0.f ? 1.f : 0.f, direction < 0.f ? 1.f : 0.f);
    for (int tick = 0; tick < 48; ++tick)
    {
        run.Advance(Tick, input, field);
    }
    Require(!m.hitBoundary && direction * 0.41f * std::sin(m.lean) < -0.25f
            && direction * (m.heading - travel) < -0.30f, "Hip crossover failed to redirect travel");
}

void CheckRelease(bool wet)
{
    SnowField field;
    field.Reset(wet);
    SnowRun hold;
    hold.Begin(field);
    for (int tick = 0; tick < 440; ++tick)
    {
        hold.Advance(Tick, {tick >= 360 ? 0.85f : 0.f, 0.f, tick >= 360 ? 0.85f : 0.f}, field);
    }
    auto copy = field;
    auto ease = hold;
    float drop = 0.f;
    float rise = 0.f;
    for (int tick = 0; tick < 40; ++tick)
    {
        hold.Advance(Tick, {0.85f, 0.f, 0.85f}, field);
        ease.Advance(Tick, {0.85f}, copy);
        const auto& a = hold.motion.skis;
        const auto& b = ease.motion.skis;
        drop = (std::max)(drop, a[0].load + a[1].load - b[0].load - b[1].load);
        if (drop > 10.f && b[0].sink > 0.f)
        {
            rise = (std::max)(rise, b[0].tipClearance - a[0].tipClearance);
        }
    }
    std::printf("Release wet %d peak load reduction %.1f N, front clearance gain %.4f m\n", wet, drop, rise);
    Require(drop > 10.f && rise > 0.001f, "Release did not change pressure and tip clearance");
    Require(ease.plants == 1, "Trigger release should plant once");
}

void CheckRepeatedCarves(float direction, bool feather)
{
    SnowField field;
    SnowRun run;
    run.Begin(field);
    for (int tick = 0; tick < 640; ++tick)
    {
        const int phase = (tick - 360) % 140;
        const bool turning = tick >= 360 && phase < 60;
        const float edge = turning && feather && phase < 40 ? 0.85f : 0.f;
        run.Advance(Tick, {turning ? direction * 0.85f : 0.f, 0.f, edge}, field);
        if (run.plantedThisStep)
        {
            Require(run.motion.pole.side == (direction > 0.f ? 0 : 1), "Wrong hand on repeat");
            const int release = feather ? 40 : 60;
            Require(phase > release && phase <= release + 12, "Plant missed edge change");
        }
        if (turning && (!feather || phase < 40))
        {
            Require(!run.motion.pole.planted && run.motion.pole.reach < 0.5f, "Basket parked in front");
        }
        if (phase == 95)
        {
            Require(run.plants == 1 + (tick - 360) / 140, "Expected one plant per arc");
        }
    }
}

void CheckCrownLine(int releaseTick, bool clear)
{
    SnowField field(true);
    SnowRun run;
    run.Begin(field);
    run.ToggleMovement(field);
    float first = 0.f;
    float next = 0.f;
    float exitSpeed = 0.f;
    float maxY = 0.f;
    bool flying = false;
    bool returning = false;
    for (int tick = 0; tick < 1900 && run.moving; ++tick)
    {
        SkiInput input;
        const float squeeze = tick < releaseTick ? 1.f : 0.f;
        if (tick >= 650 && tick < 950)
        {
            input.steer = 0.85f * std::sin((tick - 650) * 2.f * std::numbers::pi_v<float> / 300.f);
        }
        input.SetTriggers(squeeze, squeeze);
        run.Advance(Tick, input, field);
        const auto& m = run.motion;
        Require(!m.hitBoundary && std::isfinite(m.hipHeight), "Unstable crown run");
        if (m.x > 20.f && m.x < 50.f)
        {
            const bool unloaded = m.skis[0].load + m.skis[1].load == 0.f;
            Require(m.speed > 5.f, "Lost momentum on the crowns");
            if (flying && !unloaded)
            {
                if (!first)
                {
                    first = m.x;
                }
                else if (!next && m.x > 33.f)
                {
                    next = m.x;
                }
            }
            flying = unloaded;
        }
        maxY = (std::max)(maxY, m.y);
        returning |= m.x > 55.f && m.heading < -0.05f;
        if (tick == 899)
        {
            exitSpeed = m.speed;
        }
    }
    std::printf("Release %d first %.2f next %.2f exit %.2f m/s turn %.2f m\n",
                releaseTick, first, next, exitSpeed, maxY);
    Require(first > 27.f && first < 27.2f, "Entry missed the first shoulder");
    Require(clear ? next > 40.f && next < 43.f : next > 33.f && next < 36.f,
            "Pressure at first contact did not change next landing");
    Require(run.touchedMiddle != clear && run.touchedLast && run.touchedFirst, "Wrong contact sequence");
    bool tracked = false;
    for (int x = 680; x <= 750; ++x)
    {
        for (int y = -12; y <= 12; ++y)
        {
            tracked |= field.Sample(x * 0.05f, y * 0.05f).compaction > 0.f;
        }
    }
    Require(tracked != clear, "Skipped crown was stamped or touched crown stayed pristine");
    Require(maxY > 3.f && returning && exitSpeed > 10.f, "Landing failed to link into the turn");
    Require(run.AtEnd() && !run.moving && run.motion.speed == 0.f, "Missed the short finish");
    run.ToggleMovement(field);
    Require(run.moving && !run.touchedMiddle && !run.touchedFirst && !run.touchedLast, "Stale retry");
    for (int i = 0; i < 120; ++i)
    {
        run.Advance(Tick, {}, field);
    }
    Require(run.motion.x > 5.f && run.crossings > 0, "Retry did not cross the first approach");
}

void CheckBankFinish(float steer, int start, int duration)
{
    SnowField field(true);
    SnowRun run;
    run.Begin(field);
    run.ToggleMovement(field);
    for (int tick = 0; tick < 3500 && run.moving; ++tick)
    {
        const bool turn = tick >= start && tick < start + duration;
        run.Advance(Tick, {turn ? steer : 0.f}, field);
    }
    const auto& m = run.motion;
    const float clearance = m.hipHeight - field.Sample(m.x, m.y).surface;
    std::printf("Finish steer %.2f y %.2f clearance %.3f m\n", steer, m.y, clearance);
    Require(run.AtEnd() && clearance >= 0.4f, "Finish froze the skier underground");
}

void CheckRetry(bool wet)
{
    SnowField field;
    field.Reset(wet);
    SnowRun run;
    run.Begin(field);
    run.motion.lateralDrag = 1.2f;
    run.ToggleMovement(field);
    for (int tick = 0; tick < 120 * 90 && run.moving; ++tick)
    {
        run.Advance(Tick, {}, field);
    }
    Require(run.AtEnd() && !run.moving && run.motion.speed == 0.f, "Run failed to stop at the bottom");
    const float groove = field.Sample(20.f, 0.2f).compaction;
    Require(groove > 0.f, "Missing first track");
    run.ToggleMovement(field);
    Require(run.moving && !run.AtEnd() && run.motion.x == 4.f, "One press did not retry");
    Require(run.motion.lateralDrag == 1.2f && field.Sample(20.f, 0.2f).compaction == groove,
            "Retry lost tuning or tracks");
    for (int tick = 0; tick < 240 && run.moving; ++tick)
    {
        run.Advance(Tick, {}, field);
    }
    Require(run.moving && run.motion.x > 4.f && run.motion.speed > 0.f, "Retry stalled");
    const float x = run.motion.x;
    run.ToggleMovement(field);
    Require(!run.moving && run.motion.x == x, "Pause reset the skier");
    run.ToggleMovement(field);
    Require(run.moving && run.motion.x == x, "Resume reset the skier");
    run.Begin(field);
    Require(!run.moving && run.motion.x == 4.f, "Manual return should wait at the top");
}

void CheckBankRecovery(bool wet)
{
    SnowField field(true);
    field.Reset(wet);
    SnowRun run;
    run.Begin(field);
    const int coast = wet ? 270 : 228;
    for (int tick = 0; tick < coast + 600; ++tick)
    {
        SkiInput input;
        if (tick >= coast)
        {
            input.steer = 1.f;
            input.SetTriggers(1.f, 1.f);
        }
        run.Advance(Tick, input, field);
    }
    const float start = run.motion.x;
    for (int tick = 0; tick < 600 && !run.AtEnd(); ++tick)
    {
        run.Advance(Tick, {}, field);
    }
    std::printf("Bank recovery wet %d from %.2f to %.2f at %.2f m/s\n",
                wet, start, run.motion.x, run.motion.speed);
    Require(run.motion.x > start + 2.f, "Neutral release left skier stuck on bank");
}

void CheckBankExit(float side)
{
    SnowField field(true);
    SnowRun run;
    run.Begin(field);
    auto& m = run.motion;
    m.x = 65.f;
    m.y = 14.f * side;
    m.hipHeight += field.Sample(m.x, m.y).surface - m.skis[0].height;
    for (auto& ski : m.skis)
    {
        ski.height = field.Sample(m.x, m.y + ski.offsetY).surface;
    }
    for (int tick = 0; tick < 240; ++tick)
    {
        run.Advance(Tick, {.brake = 1.f}, field);
    }
    const float start = m.x;
    for (int tick = 0; tick < 600; ++tick)
    {
        run.Advance(Tick, {.steer = -side * 0.5f}, field);
    }
    Require(m.x > start + 2.f && side * m.y < 13.9f, "Brake release stranded skier against bank");
}

void CheckBrakeAtWall()
{
    SnowField field;
    SnowRun run;
    run.Begin(field);
    for (int tick = 0; tick < 900; ++tick)
    {
        run.Advance(Tick, {}, field);
    }
    SkiInput brake{.steer = -1.f, .brake = 1.f};
    brake.SetTriggers(1.f, 1.f);
    for (int tick = 0; tick < 1200; ++tick)
    {
        run.Advance(Tick, brake, field);
    }
    Require(run.motion.speed == 0.f && !run.AtEnd(), "Wall cancelled braking");
}

void CheckWallAndIdle(float side)
{
    SnowField field;
    SnowRun run;
    run.Begin(field);
    for (int tick = 0; tick < 120; ++tick)
    {
        run.Advance(Tick, {0.f, 0.f, 0.f, 1.f}, field);
        Require(!run.stampedThisStep[0] && !run.stampedThisStep[1], "Dirty tile at rest");
    }
    auto& m = run.motion;
    m.y = side * 13.999f;
    m.speed = 6.f;
    m.heading = side * 1.2f;
    for (int i = 0; i < 2; ++i)
    {
        const float offset = i == 0 ? -0.2f : 0.2f;
        m.skis[i].yaw = m.heading;
        m.skis[i].offsetX = -offset * std::sin(m.heading);
        m.skis[i].offsetY = offset * std::cos(m.heading);
    }
    run.Advance(Tick, {}, field);
    Require(m.hitBoundary && m.y == side * 14.f, "Expected wall contact");
    for (int i = 0; i < 2; ++i)
    {
        const auto& ski = m.skis[i];
        Require(ski.yaw == 0.f && ski.offsetX == 0.f && ski.offsetY == (i == 0 ? -0.2f : 0.2f),
                "Wall left a rotated boot");
    }
    run.Advance(Tick, {}, field);
    Require(!run.stampedThisStep[0] && !run.stampedThisStep[1], "Phantom stamp after wall");
}
}

int main()
{
    CheckBankRecovery(false);
    CheckBankRecovery(true);
    CheckBrakeAtWall();
    CheckCrownLine(452, true);
    CheckCrownLine(480, true);
    CheckCrownLine(552, false);
    for (float direction : {-1.f, 1.f})
    {
        CheckRepeatedCarves(direction, false);
        CheckRepeatedCarves(direction, true);
        CheckWallAndIdle(direction);
        CheckBankExit(direction);
        CheckBankFinish(0.7f * direction, 700, 310);
        CheckBankFinish(0.7f * direction, 700, 240);
        CheckBankFinish(0.7f * direction, 700, 260);
        CheckBankFinish(direction, 960, 240);
    }
    for (bool wet : {false, true})
    {
        CheckLinkedTurns(wet, 1.f);
        CheckLinkedTurns(wet, -1.f);
        CheckCarvePath(wet, 1.f);
        CheckCarvePath(wet, -1.f);
        CheckRelease(wet);
        CheckRetry(wet);
    }
}
