// From the repo root: g++ -std=c++20 -O2 Tests/SkiMotionTests.cpp Source/Japow/Private/SkiMotion.cpp -o SkiMotionTests
#include "../Source/Japow/Private/SkiMotion.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace
{
using JapowSim::SkiContact;
using JapowSim::SkiInput;
using JapowSim::SkiMotion;

constexpr float Tick = 1.0f / 120.0f;
constexpr SkiContact Dry{0.0f, 1.2f, 40.0f, 0.0f, 0.0f};
constexpr SkiContact Wet{0.0f, 1.2f, 220.0f, 0.05f, 0.0f};
constexpr SkiInput Right{1.0f, 0.0f, 0.0f, 0.0f};
constexpr SkiInput Brake{0.0f, 0.0f, 0.0f, 1.0f};

void Require(bool condition, const char* description)
{
    if (!condition)
    {
        std::puts(description);
        std::exit(EXIT_FAILURE);
    }
}

SkiMotion Ride(SkiMotion motion, int ticks, SkiInput input = {}, SkiContact snow = Dry)
{
    for (int i = 0; i < ticks; ++i)
    {
        const float previousX = motion.x;
        motion.Step(Tick, input, snow, snow);
        Require(motion.x >= previousX && motion.x <= 398.0f && std::abs(motion.y) <= 14.0f,
                "Course bounds or downhill progress");
        Require(motion.speed >= 0.0f && std::isfinite(motion.speed)
                && motion.leftSink >= 0.0f && motion.leftSink <= snow.depth
                && motion.rightSink >= 0.0f && motion.rightSink <= snow.depth, "Speed or penetration");
    }
    return motion;
}
}

int main()
{
    const auto slow = Ride({}, 120);
    const auto coast = Ride({}, 960);
    const auto wet = Ride({}, 960, {}, Wet);
    Require(slow.speed > 3.0f && slow.speed < 4.0f && coast.speed > slow.speed, "Gravity start");
    Require(coast.y == 0.0f && coast.leftSink == coast.rightSink && coast.leftSink < slow.leftSink,
            "Symmetric planing");
    Require(wet.speed < coast.speed && wet.leftSink < coast.leftSink, "Wet vs dry resistance");
    Require(Ride(coast, 600, Brake).speed == 0.0f && Ride({}, 120, Brake).x == 4.0f, "Brake and hold");

    SkiMotion entry;
    entry.speed = 12.0f;
    const auto right = Ride(entry, 96, Right);
    const auto edged = Ride(entry, 96, {1.0f, 0.0f, 1.0f, 0.0f});
    Require(right.bank > 0.0f && right.leftSink > right.rightSink, "Left ski carries right turn");
    Require(edged.heading > right.heading && edged.slip < right.slip, "Edge engagement");
    const auto left = Ride(right, 180, {-1.0f, 0.0f, 0.0f, 0.0f});
    Require(left.heading < 0.0f && left.bank < 0.0f && left.rightSink > left.leftSink, "Linked turn");
    const auto aft = Ride(entry, 96, {0.0f, 1.0f, 0.0f, 0.0f});
    const auto fore = Ride(entry, 96, {0.0f, -1.0f, 0.0f, 0.0f});
    Require(aft.pitch > 0.0f && fore.pitch < 0.0f && aft.leftSink < fore.leftSink, "Fore/aft trim");

    SkiMotion split;
    constexpr SkiContact Track{-0.1f, 1.2f, 40.0f, 0.0f, 0.9f};
    for (int i = 0; i < 120; ++i)
    {
        split.Step(Tick, {}, Track, Dry);
    }
    Require(split.leftSink < split.rightSink, "Independent packed contact");
    split.Step(Tick, {}, {}, Dry);
    Require(split.leftSink == 0.0f && split.leftSinkRate == 0.0f, "Bed contact");

    SkiMotion tuned = entry;
    tuned.planingLift = 0.0f;
    Require(Ride(tuned, 96).leftSink > Ride(entry, 96).leftSink, "Planing scale");
    tuned = entry;
    tuned.sinkDamping = 2.0f;
    Require(Ride(tuned, 24).leftSink < Ride(entry, 24).leftSink, "Damping scale");
    tuned = entry;
    tuned.lateralDrag = 2.0f;
    Require(Ride(tuned, 96, Right).speed < right.speed, "Scrub scale");
    tuned = right;
    tuned.turnRebound = 2.0f;
    Require(Ride(tuned, 36).leftSink < Ride(right, 36).leftSink, "Release scale");
    tuned = {};
    tuned.tipDiveThreshold = 0.0f;
    Require(Ride(tuned, 60).pitch > Ride({}, 60).pitch, "Tip dive scale");

    const auto wall = Ride(entry, 600, Right);
    Require(wall.y == 14.0f && wall.speed > 0.0f, "Side boundary");
    const auto finish = Ride(wall, 4800);
    Require(finish.x == 398.0f && finish.speed == 0.0f && Ride(finish, 120).speed == 0.0f, "Finish");
    std::puts("SkiMotion tests passed");
}
