// From the repo root: g++ -std=c++20 -O2 Tests/SkiMotionTests.cpp Source/Japow/Private/SkiMotion.cpp -o SkiMotionTests
#include "../Source/Japow/Private/SkiMotion.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <numbers>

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
            Require(ski.compression >= 0.f && ski.compression <= 1.f, "Invalid tail preload");
            Require(ski.load >= 0.f && ski.grip >= 0.f && ski.tipLoad >= 0.f && ski.tailLoad >= 0.f
                    && ski.tailLoad <= ski.load, "Invalid ski support or grip");
        }
    }
    return motion;
}

void CheckTriggers()
{
    SkiInput input{.steer = -1.f, .pressure = 0.6f};
    input.SetTriggers(0.8f, 0.f);
    Require(input.edge == 0.8f && input.flex == 0.f, "Single trigger tucked the skier");
    input.SetTriggers(0.8f, 0.35f);
    Require(input.edge == 0.8f && input.flex == 0.35f, "Left edge lost shared flex");
    input.steer = 1.f;
    input.SetTriggers(0.8f, 0.35f);
    Require(input.edge == 0.35f && input.flex == 0.35f, "Right edge used the wrong trigger");
    input.SetTriggers(0.25f, 0.7f, true, false);
    Require(input.edge == 1.f && input.flex == 0.25f, "Shift changed flex");
    input.SetTriggers(0.f, 0.7f, false, true);
    Require(input.edge == 0.7f && input.flex == 1.f && input.pressure == 0.6f,
            "Ctrl failed to tuck independently of edge and pressure");

    SkiInput stance;
    stance.SetTriggers(1.f, 1.f);
    const auto tucked = Ride({}, 120, stance);
    const auto held = Ride(tucked, 30, stance);
    stance.SetTriggers(0.f, 0.f);
    const auto extended = Ride(tucked, 30, stance);
    Require(tucked.flexion > 0.99f && extended.flexion < 0.03f
            && extended.hipHeight > held.hipHeight + 0.1f, "Trigger release failed to extend the legs");
}

void CheckShovels(SkiContact snow)
{
    SkiMotion entry;
    entry.speed = 13.f;
    const auto coast = Ride(entry, 120, {}, snow);
    const auto forward = Ride(entry, 120, {.pressure = -1.f}, snow);
    Require(forward.speed > entry.speed && forward.speed > coast.speed - 0.2f
            && forward.skid == 0.f, "Forward pressure lost downhill acceleration");
    for (const auto& ski : forward.skis)
    {
        Require(ski.tipLoad > coast.skis[0].tipLoad && ski.tipLoad > ski.tailLoad
                && ski.tipClearance < coast.skis[0].tipClearance, "Shovel failed to load");
    }
    const auto arc = Ride(entry, 60, {1.f, 0.f, 1.f}, snow);
    const auto tight = Ride(entry, 60, {1.f, -1.f, 1.f}, snow);
    Require(tight.heading > arc.heading + 0.01f && tight.speed > arc.speed - 0.2f
            && tight.slip < arc.slip, "Forward pressure failed to tighten the arc");
}

void CheckHeldArcs(SkiContact snow, float direction)
{
    SkiMotion m;
    m.speed = 11.f;
    m = Ride(m, 60, {}, snow);
    for (int arc = 0; arc < 3; ++arc)
    {
        // Enter directly from centre, then hold long enough to cross the fall line.
        const int duration = arc == 0 ? 120 : 210;
        for (int i = 0; i < duration; ++i)
        {
            const float before = m.heading;
            m = Ride(m, 1, {direction, 0.f, 1.f}, snow);
            const float change = direction * (m.heading - before);
            Require(!m.hitBoundary && change > 0.f && change < 1.6f * Tick,
                    "Held turn stalled, snapped or needed a countersteer");
        }
        Require(direction * m.heading > 0.55f && std::abs(m.slip) < 0.12f,
                "Held edge failed to establish a broad arc");
        const auto flat = Ride(m, 12, {}, snow);
        for (const auto& ski : flat.skis)
        {
            Require(std::abs(ski.edge) < 0.05f && std::abs(ski.slip) < 0.04f
                    && std::abs(ski.lateral) < 60.f, "Old edge still steering at centre");
        }
        Require(std::abs(flat.heading - m.heading) < 0.04f, "Centre forced a counter-turn");
        m = Ride(flat, 6, {}, snow);
        direction = -direction;
    }
}

void CheckCommittedArc(SkiContact snow, float direction)
{
    SkiMotion m;
    m.speed = 11.f;
    m = Ride(m, 60, {}, snow);
    const auto gentle = Ride(m, 162, {.steer = 0.5f * direction, .edge = 1.f}, snow);
    Require(gentle.heading * direction > 0.f && gentle.heading * direction < 0.6f
            && gentle.carve == 0.f, "Half-stick steering engaged a hard carve");

    // Fixed input durations, with 100 ms flat between the two halves of the S.
    constexpr SkiInput flat{.pressure = 1.f};
    for (int arc = 0; arc < 2; ++arc)
    {
        auto input = flat;
        input.steer = direction;
        input.SetTriggers(direction < 0.f ? 1.f : 0.f, direction > 0.f ? 1.f : 0.f);
        const int duration = arc == 0 ? 162 : 234;
        for (int tick = 0; tick < duration; ++tick)
        {
            const float before = m.heading;
            m = Ride(m, 1, input, snow);
            Require(!m.hitBoundary && m.speed > 5.f && direction * (m.heading - before) > 0.f,
                    "Committed edge stalled or needed countersteer");
        }
        const float degrees = m.heading * 180.f / std::numbers::pi_v<float>;
        std::printf("Density %.0f held arc %+.1f degrees at %.1f m/s\n", snow.density, degrees, m.speed);
        Require(std::abs(degrees * direction - 60.f) < 4.f && std::abs(m.slip) < 0.12f,
                "Loaded arc missed 60 degrees or skidded");
        m = Ride(m, 12, flat, snow);
        Require(std::abs(m.skis[0].edge) < 0.05f && std::abs(m.skis[1].edge) < 0.05f,
                "Committed edge failed to release");
        direction = -direction;
    }
}

void CheckPowderRhythm(SkiContact snow)
{
    SkiMotion m;
    m.speed = 11.f;
    m = Ride(m, 60, {}, snow);
    for (int turn = 0; turn < 6; ++turn)
    {
        const int outside = turn % 2;
        const float direction = outside == 0 ? 1.f : -1.f;
        const SkiInput slash{.steer = direction, .edge = 1.f, .pressure = 1.f};
        const auto loaded = Ride(m, 48, slash, snow);
        const auto& tail = loaded.skis[outside];
        Require(loaded.heading * direction > 0.f && loaded.skid > 0.05f
                && tail.compression > loaded.skis[1 - outside].compression,
                "Short slash failed to load the outside tail");
        const auto hold = Ride(loaded, 12, slash, snow);
        m = Ride(loaded, 12, {.pressure = 1.f}, snow);
        const auto& released = m.skis[outside];
        Require(released.compression > 0.f && released.compression < tail.compression
                && released.tipClearance > hold.skis[outside].tipClearance
                && m.skis[0].load + m.skis[1].load < hold.skis[0].load + hold.skis[1].load - 20.f,
                "Tail release lost its progressive unloading and tip rise");
        Require(m.speed > 4.f && !m.hitBoundary, "Linked powder slashes stalled");
    }
}

void CheckTuckRelease(SkiContact snow)
{
    SkiMotion m;
    m.speed = 10.3f;
    m = Ride(m, 100, {}, snow);
    auto tuck = Right;
    tuck.SetTriggers(1.f, 1.f);
    const auto loaded = Ride(m, 72, tuck, snow);
    const auto standing = Ride(m, 72, {.steer = 1.f, .edge = 1.f}, snow);
    Require(loaded.leftSink > m.leftSink + 0.1f && loaded.skis[0].compression > 0.8f
            && standing.skis[0].compression == 0.f, "Tuck did not load the outside ski independently of edging");

    // Unweight at the end of the turn. The shovel should pitch up before
    // the body finishes extending, then the line should pick up speed.
    const auto held = Ride(loaded, 72, tuck, snow);
    const auto pop = Ride(loaded, 12, {}, snow);
    const auto exit = Ride(pop, 60, {}, snow);
    Require(pop.skis[0].pitch > 0.04f && pop.skis[0].tipClearance > loaded.skis[0].tipClearance + 0.03f
            && pop.skis[0].compression < 0.5f, "Extension failed to lift the loaded shovel");
    Require(exit.hipHeight > held.hipHeight + 0.3f && exit.leftSink < held.leftSink - 0.08f
            && exit.speed > loaded.speed && exit.speed > held.speed + 0.5f,
            "Release failed to rebound and accelerate out of the turn");
}

void CheckPowderSwoop(SkiContact snow)
{
    SkiMotion slow, fast;
    slow.speed = 6.f;
    fast.speed = 14.f;
    auto noLift = fast;
    noLift.planingLift = 0.f;
    slow = Ride(slow, 180, {}, snow);
    fast = Ride(fast, 180, {}, snow);
    noLift = Ride(noLift, 180, {}, snow);
    Require(fast.leftSink + 0.02f < slow.leftSink && fast.leftSink + 0.04f < noLift.leftSink,
            "Speed-dependent planing failed to lift the skis");
    std::printf("Density %.0f planing %.1f m/s %.1f cm, %.1f m/s %.1f cm\n",
                snow.density, slow.speed, slow.leftSink * 100.f, fast.speed, fast.leftSink * 100.f);

    // Hold tail pressure throughout. Compare 200 ms of release against
    // continuing the same arc from exactly the same loaded state.
    const SkiInput flat{.pressure = 1.f};
    SkiMotion m;
    m.speed = 11.f;
    m = Ride(m, 180, flat, snow);
    for (int turn = 0; turn < 6; ++turn)
    {
        const int outside = turn % 2;
        auto arc = flat;
        arc.steer = outside == 0 ? 1.f : -1.f;
        arc.SetTriggers(arc.steer < 0.f ? 1.f : 0.f, arc.steer > 0.f ? 1.f : 0.f);
        const float start = m.skis[outside].sink;
        const auto loaded = Ride(m, 48, arc, snow);
        const float depth = loaded.skis[outside].sink;
        Require(depth > start + 0.03f && loaded.skis[outside].load > loaded.skis[1 - outside].load,
                "Turn failed to sink the loaded outside ski");
        const auto held = Ride(loaded, 24, arc, snow);
        m = loaded;
        for (int tick = 0; tick < 24; ++tick)
        {
            const float previous = m.skis[outside].sink;
            m = Ride(m, 1, flat, snow);
            Require(std::abs(m.skis[outside].sink - previous) < 0.015f && !m.hitBoundary,
                    "Abrupt ski travel during release");
        }
        const float end = m.skis[outside].sink;
        const float rise = depth - end;
        std::printf("Turn %d outside depth %.1f -> %.1f cm, rise %.1f cm in 200 ms\n",
                    turn + 1, depth * 100.f, end * 100.f, rise * 100.f);
        Require(rise > (snow.water == 0.f ? 0.07f : 0.03f) && end < held.skis[outside].sink - 0.03f
                && m.leftSink + m.rightSink < loaded.leftSink + loaded.rightSink,
                "Release failed to lift the skis before the next turn");
    }
}

void CheckDeepLanding(SkiContact snow)
{
    // Free fall onto the next tread with both feet level. The legs can
    // fold under this impact, but the hips must stay above the bindings.
    SkiMotion m;
    m.speed = 6.f;
    m.hipHeight += 4.5f;
    for (auto& ski : m.skis)
    {
        ski.height += 4.5f;
    }
    SkiInput tuck;
    tuck.SetTriggers(1.f, 1.f);
    const auto held = Ride(m, 480, tuck, snow);
    const auto settled = Ride({}, 480, tuck, snow);
    for (const auto& ski : held.skis)
    {
        Require(!ski.bracedLanding, "Hard landing locked the skier out of full tuck");
        Require(std::abs((held.hipHeight - ski.height) - (settled.hipHeight - settled.skis[0].height)) < 0.01f,
                "Held tuck failed to return to the requested stance");
    }

    SkiMotion bank;
    bank.speed = 12.f;
    bank.hipHeight = 0.34f;
    bank.skis[0].verticalSpeed = 5.f;
    bank.Step(Tick, Right, snow, snow);
    Require(bank.skis[0].bracedLanding && !bank.skis[1].bracedLanding,
            "Rising bank must brace the closing leg independently");
    float deepest = 0.f;
    for (int tick = 0; tick < 240; ++tick)
    {
        m.Step(Tick, {}, snow, snow);
        for (const auto& ski : m.skis)
        {
            Require(m.hipHeight - ski.height > 0.2f, "Hip passed through the binding on a deep landing");
            deepest = (std::max)(deepest, ski.sink);
        }
    }
    Require(deepest > 0.3f && deepest < snow.depth, "Landing missed the powder or struck the bed");
}

void CheckSweepContact(SkiContact snow)
{
    SkiMotion entry;
    entry.speed = 13.f;
    entry.lateralDrag = 0.f; // Isolate tail ploughing from lateral scrub.
    for (auto& ski : entry.skis)
    {
        ski.height = -0.08f;
        ski.yaw = 0.3f;
    }
    auto gap = snow;
    gap.surface = -0.5f;
    auto sweepLoss = [&](SkiContact leftTail)
    {
        auto motion = entry;
        const JapowSim::SkiProfile profiles[] = {{snow, snow, leftTail}, {snow, snow, gap}};
        motion.StepProfiles(Tick, {.sweep = 1.f}, profiles);
        const auto& left = motion.skis[0];
        const auto& right = motion.skis[1];
        Require(left.load > left.tipLoad + left.tailLoad && right.load > right.tipLoad && right.tailLoad == 0.f,
                "Expected loaded boots and a clear right tail");
        Require((left.tailLoad > 0.f) == (leftTail.surface == snow.surface),
                "Unexpected left tail contact");
        return motion.snowLoss - (left.drag + right.drag) * entry.speed * Tick;
    };
    Require(std::abs(sweepLoss(gap)) < 1e-4f, "Clear tails still ploughed snow during a sweep");
    Require(sweepLoss(snow) > 0.01f, "Tail ploughing failed to resume on one-ski contact");
}

void CheckSkidAndCatch(SkiContact snow)
{
    SkiMotion entry;
    entry.speed = 13.f;
    // Stacking lean, edge, aft and sweep used to invert the outside ski's area.
    Ride(entry, 120, {1.f, 1.f, 1.f, 0.f, 1.f}, snow);
    Ride(entry, 120, {-1.f, 1.f, 1.f, 0.f, -1.f}, snow);

    constexpr SkiInput Aft{.pressure = 1.f};
    const auto coast = Ride(entry, 60, {}, snow);
    const auto partial = Ride(entry, 120, {0.f, 0.f, 0.f, 0.4f}, snow);
    Require(partial.skid > 0.3f && partial.speed < entry.speed, "Moderate brake missed tail shear");
    const auto forwardBrake = Ride(entry, 12, {0.f, -1.f, 0.f, 0.01f}, snow);
    Require(forwardBrake.trim < 0.f && forwardBrake.hipSetback == 0.f,
            "Light brake overrode forward pressure");
    const auto aft = Ride(entry, 60, Aft, snow);
    Require(aft.hipSetback > 0.2f && aft.skid == 0.f && aft.speed > entry.speed
            && aft.speed > coast.speed - 0.4f, "Straight tail pressure braked");
    Require(Ride({}, 120, {0.f, 1.f}, snow).speed > 2.f, "Aft trim braced the start");
    for (const auto& ski : aft.skis)
    {
        Require(ski.tailLoad > 0.30f * ski.load && ski.tailSink > ski.sink && ski.compression > 0.2f
                && ski.tipClearance > coast.skis[0].tipClearance && ski.yaw == 0.f, "Tails did not load straight");
    }
    const auto slash = Ride(entry, 60, {.sweep = 0.65f, .pressure = 1.f}, snow);
    Require(slash.skid > 0.4f && slash.speed < aft.speed - 1.f && slash.slip > 0.15f,
            "Loaded tail sweep failed to scrub");

    auto gap = snow;
    gap.surface = -5.f;
    const auto flight = Ride(entry, 60, {.sweep = 1.f, .pressure = 1.f}, gap);
    Require(flight.skid == 0.f && flight.skis[0].compression == 0.f && flight.snowLoss == 0.f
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
    CheckTriggers();
    for (const auto& snow : {Dry, Wet})
    {
        CheckDeepLanding(snow);
        CheckSweepContact(snow);
        CheckSkidAndCatch(snow);
        CheckShovels(snow);
        CheckHeldArcs(snow, 1.f);
        CheckHeldArcs(snow, -1.f);
        CheckCommittedArc(snow, 1.f);
        CheckCommittedArc(snow, -1.f);
        CheckPowderRhythm(snow);
        CheckTuckRelease(snow);
        CheckPowderSwoop(snow);
    }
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
