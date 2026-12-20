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

void CheckPillowLine()
{
    SnowField snow(true);
    SnowRun approach;
    approach.Begin(snow);
    SkiInput tuck;
    tuck.flex = tuck.edge = 1.f;
    for (int tick = 0; tick < 460; ++tick)
    {
        approach.Advance(Tick, tick >= 355 ? tuck : SkiInput{}, snow);
    }
    for (bool extend : {false, true})
    {
        auto run = approach;
        auto field = snow;
        bool airborne = false;
        float landing = 0.f;
        bool touchedMiddle = false;
        for (int tick = 460; tick < 900; ++tick)
        {
            SkiInput input;
            if (!extend && tick < 540)
            {
                input = tuck;
            }
            if (tick >= 650)
            {
                input.steer = 0.85f * std::sin((tick - 650) * 2.f * std::numbers::pi_v<float> / 300.f);
            }
            run.Advance(Tick, input, field);
            const auto& m = run.motion;
            const float support = m.skis[0].load + m.skis[1].load;
            Require(m.speed > 4.f && std::isfinite(support), "Lost momentum across the pillows");
            if (m.x > 31.f && support == 0.f)
            {
                airborne = true;
            }
            if (airborne && support > 0.f && landing == 0.f)
            {
                landing = m.x;
            }
            if (m.x > 35.f && m.x < 37.f && support > 0.f)
            {
                touchedMiddle = true;
            }
        }
        Require(touchedMiddle != extend, "Both routes used the same pillow");
        Require(extend ? landing > 39.f && landing < 43.f : landing > 33.f && landing < 36.f,
                "First contact missed the expected cap");
        Require(run.motion.y > 2.f && run.motion.heading < 0.f, "Failed to link the next turn");
        bool tracked = false;
        for (int ix = 680; ix <= 760; ++ix)
        {
            for (int iy = -20; iy <= 20; ++iy)
            {
                tracked |= field.Sample(ix * 0.05f, iy * 0.05f).compaction > 0.f;
            }
        }
        Require(tracked != extend, "Middle cap track disagrees with contact");
        std::printf("Extend %d landing %.2f m, exit %.2f m/s, y %.2f m\n",
                    extend, landing, run.motion.speed, run.motion.y);
    }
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
            Require(phase == (feather ? 40 : 60), "Plant missed release");
        }
        Require(run.plants == (tick >= (feather ? 400 : 420)) + (tick >= (feather ? 540 : 560)),
                "Expected one plant per arc");
    }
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
    CheckPillowLine();
    for (float direction : {-1.f, 1.f})
    {
        CheckRepeatedCarves(direction, false);
        CheckRepeatedCarves(direction, true);
        CheckWallAndIdle(direction);
    }
    for (bool wet : {false, true})
    {
        CheckLinkedTurns(wet, 1.f);
        CheckLinkedTurns(wet, -1.f);
        CheckRelease(wet);
    }
}
