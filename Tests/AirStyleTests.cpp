// Compile as C++20 with SkiMotion.cpp, SnowField.cpp, SnowRun.cpp and SkiRigPose.cpp.
#include "../Source/Japow/Private/AirStyle.h"
#include "../Source/Japow/Private/SkiRigPose.h"
#include "../Source/Japow/Private/SnowRun.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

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

void CheckCrownAir(bool clear, int hand)
{
    const int releaseTick = clear ? 452 : 552;
    SnowField field(true);
    SnowRun run;
    run.Begin(field);
    run.ToggleMovement(field);
    const float direction = hand == 0 ? -1.f : 1.f;
    AirStyle style, cancelled, neutral, half;
    AirStyleInput controls{direction, 1.f, 1.f};
    style.Step(Tick, run.motion, controls);
    Require(!style.airborne, "Uninitialized loads counted as takeoff");

    int airTicks = 0;
    int landings = 0;
    float peakYaw = 0.f;
    bool apex = false;
    bool singleSkiRecovery = false;
    for (int tick = 0; tick < 900 && run.moving; ++tick)
    {
        SkiInput input;
        input.flex = tick < releaseTick ? 1.f : 0.f;
        run.Advance(Tick, input, field);
        const auto& m = run.motion;
        const bool loaded = m.skis[0].load > 0.f || m.skis[1].load > 0.f;
        airTicks = loaded ? 0 : airTicks + 1;
        // Carry both triggers off the lip, release one and squeeze it again.
        const float squeeze = airTicks >= 2 && airTicks < 6 ? 0.f : 1.f;
        controls.leftGrab = hand == 0 ? squeeze : 1.f;
        controls.rightGrab = hand == 1 ? squeeze : 1.f;
        const auto before = style;
        style.Step(Tick, m, controls);
        neutral.Step(Tick, m, {});
        half.Step(Tick, m, {0.5f * direction, 0.55f * squeeze, 0.55f * squeeze});
        auto cancel = controls;
        cancel.cancel = airTicks > 25;
        cancelled.Step(Tick, m, cancel);

        Require(style.airborne == !loaded && (style.airTime > 0.f) == !loaded, "Wrong flight state");
        Require(neutral.Retract() == 0.f, "Idle input generated a trick");
        Require(style.grab[1 - hand] == 0.f, "Preloaded trigger caused a grab");
        Require(style.Retract() >= style.grab[hand] && style.Retract() <= 1.f, "Bad knee draw");
        Require(std::abs(style.skiYaw - before.skiYaw) < 0.20f &&
                std::abs(style.grab[hand] - before.grab[hand]) < 0.17f, "Pose snapped");
        const float yaw = direction * style.skiYaw;
        peakYaw = (std::max)(peakYaw, yaw);
        // The opening drop has room for a full pose on both lines. Later
        // hops can already be unwinding by this point.
        if (landings == 0 && airTicks == 20)
        {
            Require(yaw > 0.8f && direction * style.TorsoYaw() < -0.18f, "Missing counter-rotation");
            Require(style.grab[hand] > 0.75f, "Fresh airborne squeeze failed");
            Require(std::abs(half.skiYaw - 0.5f * style.skiYaw) < 0.001f &&
                    std::abs(half.grab[0] - 0.5f * style.grab[hand]) < 0.001f &&
                    half.grab[0] == half.grab[1], "Lost analog shifty or double safety control");
            auto released = before;
            released.Step(Tick, m, {});
            Require(released.Retract() > 0.f && released.Retract() < before.Retract(),
                    "Releasing controls failed to ease the pose");
            auto paused = before;
            paused.Step(0.f, m, {});
            Require(paused.airTime == before.airTime && paused.skiYaw == before.skiYaw, "Pause advanced pose");
        }
        if (before.airborne && !before.descending && style.descending && airTicks > 45)
        {
            apex = true;
            Require(yaw > 1.f && style.grab[hand] > 0.95f, "Released too early at apex");
            Require(cancelled.Retract() < 0.02f, "Cancel failed while controls were held");
            auto tucked = m;
            tucked.hipHeight -= 0.25f * style.Retract();
            const auto pose = SkiRigTiming{}.solve(tucked, m.skis[0].height, m.skis[1].height, Tick, style.grab);
            const auto& side = pose.sides[hand];
            Require((side.hand - side.ankle).length() < 0.16, "Glove missed the binding at apex");
            Require(std::abs((side.hand - side.elbow).length() - 0.33) < 0.001 &&
                    std::abs((side.ankle - side.knee).length() - 0.425) < 0.001, "Stretched grab links");
        }
        if (before.airborne && loaded)
        {
            ++landings;
            if (before.airTime > 0.5f)
            {
                Require(before.Retract() < 0.1f, "Missed unwind before touchdown");
            }
            if ((m.skis[0].load > 0.f) != (m.skis[1].load > 0.f) && before.Retract() > 0.5f)
            {
                Require(style.Retract() > 0.f && style.Retract() < before.Retract(),
                        "One loaded ski must start a smooth recovery");
                singleSkiRecovery = true;
            }
        }
        if (loaded)
        {
            Require(style.Retract() <= before.Retract(), "Style increased on contact");
        }
    }
    Require(run.touchedFirst && run.touchedLast, "Replay missed crown contacts");
    Require(run.touchedMiddle != clear && landings >= 2, "Wrong crown trajectory");
    Require(clear ? apex : singleSkiRecovery, "Expected recovery case not exercised");
    Require(peakYaw > 0.8f && style.Retract() == 0.f && style.skiYaw == 0.f, "Failed to return to neutral");
    std::printf("Release %d, hand %d, peak yaw %.2f rad, %d landings\n", releaseTick, hand, peakYaw, landings);
}
}

int main()
{
    CheckCrownAir(true, 0);
    CheckCrownAir(true, 1);
    CheckCrownAir(false, 1);
}
