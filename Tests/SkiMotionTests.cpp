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
        for (const auto& ski : motion.skis)
        {
            Require(ski.load >= 0.f && ski.grip >= 0.f && ski.tailLoad >= 0.f
                    && ski.tailLoad <= ski.load, "Invalid ski support or grip");
        }
    }
    return motion;
}

void CheckSkidAndCatch(SkiContact snow)
{
    SkiMotion entry;
    entry.speed = 13.f;
    // Stacking lean, edge, aft and sweep used to invert the outside ski's area.
    Ride(entry, 120, {1.f, 1.f, 1.f, 0.f, 1.f}, snow);
    Ride(entry, 120, {-1.f, 1.f, 1.f, 0.f, -1.f}, snow);

    constexpr SkiInput Aft{0.f, 1.f};
    const auto coast = Ride(entry, 60, {}, snow);
    const auto partial = Ride(entry, 120, {0.f, 0.f, 0.f, 0.4f}, snow);
    Require(partial.skid > 0.3f && partial.speed < entry.speed, "Moderate brake missed tail shear");
    const auto forwardBrake = Ride(entry, 12, {0.f, -1.f, 0.f, 0.01f}, snow);
    Require(forwardBrake.trim < 0.f && forwardBrake.hipSetback == 0.f,
            "Light brake overrode forward pressure");
    const auto skid = Ride(entry, 60, Aft, snow);
    Require(skid.hipSetback > 0.2f && skid.skid > 0.5f && skid.speed < coast.speed - 1.f,
            "Deep aft stance failed to scrub speed");
    for (const auto& ski : skid.skis)
    {
        Require(ski.tailLoad > 0.30f * ski.load && ski.tailSink > ski.sink, "Tails did not bite");
    }

    auto gap = snow;
    gap.surface = -5.f;
    const auto flight = Ride(entry, 60, Aft, gap);
    Require(flight.skid > 0.5f && flight.snowLoss == 0.f
            && std::abs(flight.speed - Ride(entry, 60, {}, gap).speed) < 1e-4f, "Air braking");

    // During takeoff the boots can still be buried after normal force vanishes.
    auto launch = entry;
    launch.hipHeight -= 0.08f;
    launch.hipSpeed = 4.f;
    for (auto& ski : launch.skis)
    {
        ski.height = -0.08f;
        ski.verticalSpeed = 4.f;
    }
    const auto unloaded = Ride(launch, 1, Aft, snow);
    Require(unloaded.leftSink > 0.04f && unloaded.skis[0].load == 0.f
            && unloaded.snowLoss == 0.f, "Unloaded boot drag");

    // Hold left steer and edge for 0.4 s, add right sweep for 0.7 s, then ease off.
    const auto turn = Ride(entry, 48, {-1.f, 0.f, 1.f}, snow);
    const auto caught = Ride(turn, 84, {-1.f, 0.f, 1.f, 0.f, 1.f}, snow);
    const auto eased = Ride(caught, 72, {}, snow);
    Require(turn.bank < 0.f && std::abs(turn.edgeCatch) < 0.01f && caught.edgeCatch > 0.2f
            && caught.bank > 0.f, "Counter-sweep failed to catch the edge");
    Require(std::abs(eased.edgeCatch) < 0.05f && eased.speed > 0.f, "Edge catch failed to release");
}
}

int main()
{
    CheckSkidAndCatch(Dry);
    CheckSkidAndCatch(Wet);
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
