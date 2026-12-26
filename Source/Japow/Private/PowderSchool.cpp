#include "PowderSchool.h"

#include <algorithm>
#include <cmath>

namespace JapowSim
{
int PowderSchool::Phase(int at) const
{
    if (jump)
    {
        return (at >= Lip) + (at >= Grab) + (at >= Unwind);
    }
    return (at >= Flex) + (at >= Release) + (at >= Pop);
}

SkiInput PowderSchool::Target(int at) const
{
    SkiInput input;
    const int phase = Phase(at);
    if (jump)
    {
        input.SetTriggers(phase == 0, phase == 0 || phase == 2);
    }
    else if (phase < 2)
    {
        input.steer = 1.f;
        input.SetTriggers(phase == 1, 1.f);
    }
    return input;
}

int PowderSchool::Miss() const
{
    for (int i = 0; i < 4; ++i)
    {
        if (!passed[i]) return i;
    }
    return error > 2.5f ? 4 : -1;
}

namespace
{
// Locate a real sustained flight with a tucked pass. The lip moves with
// terrain exports, snow contact and approach speed. Ignore short skips.
int FindApproach(SnowField& snow)
{
    SnowRun probe;
    probe.Begin(snow);
    probe.ToggleMovement(snow);
    SkiInput tuck;
    tuck.SetTriggers(1.f, 1.f);
    AirStyle air;
    constexpr int sustained = 48;
    int freeTicks = 0;
    for (int i = 0; i < 2400; ++i)
    {
        probe.Advance(PowderSchool::StepSeconds, tuck, snow);
        air.Step(PowderSchool::StepSeconds, probe.motion, {0.f, 1.f, 1.f});
        freeTicks = air.airborne ? freeTicks + 1 : 0;
        if (freeTicks == sustained && i > sustained + PowderSchool::Lip + 22)
        {
            // Begin extending 22 ticks before the tucked skier leaves the snow.
            return i + 1 - sustained - 22 - PowderSchool::Lip;
        }
    }
    return -1;
}
}

bool PowderSchool::Prepare(bool safety, SnowField& practice, SnowRun& player, AirStyle& style)
{
    *this = PowderSchool{};
    jump = safety;
    if (!practice.Mountain()) return false;
    practice.Reset(false);
    const int approach = jump ? FindApproach(practice) : 500;
    if (approach < 0) return false;
    if (jump) practice.Reset(false);
    player = SnowRun{};
    player.Begin(practice);
    player.ToggleMovement(practice);
    style = {};
    SkiInput approachInput;
    if (jump) approachInput.SetTriggers(1.f, 1.f);
    for (int i = 0; i < approach; ++i)
    {
        player.Advance(StepSeconds, approachInput, practice);
        style.Step(StepSeconds, player.motion, {0.f, approachInput.flex, approachInput.edge});
    }
    player.moving = false;
    previous = style;
    previousFlex = player.motion.flexion;

    // Clone the stamped run-in once. Only the reference advances from here.
    SnowField reference = practice;
    SnowRun coach = player;
    coach.ToggleMovement(reference);
    AirStyle pose = style;
    ghost.reserve(Finish() + Lead + 1);
    ghost.push_back({coach.motion, pose});
    for (int i = 0; i < Finish() + Lead; ++i)
    {
        const auto input = Target(i);
        coach.Advance(StepSeconds, input, reference);
        pose.Step(StepSeconds, coach.motion, {0.f, input.flex, input.edge});
        ghost.push_back({coach.motion, pose});
    }
    return true;
}

void PowderSchool::Observe(const SkiInput& input, const AirStyleInput& hands,
                           const SkiMotion& m, const AirStyle& style)
{
    if (Done()) return;
    const auto& target = ghost[tick + 1].motion;
    error = (std::max)(error, std::hypot(m.x - target.x, m.y - target.y));
    const float grip = (std::max)(hands.leftGrab, hands.rightGrab);
    const bool neutral = (std::max)({std::abs(input.steer), std::abs(input.aft), std::abs(input.sweep),
        std::abs(input.pressure), input.edge, input.flex, input.brake, grip}) < 0.2f;
    if (jump)
    {
        if (tick < Lip && input.flex > 0.7f && m.flexion > 0.7f)
            passed[0] = ++flexed >= 40;
        if (tick >= Lip - 8 && tick <= Lip + 12 && previousFlex > 0.5f && grip <= 0.1f && input.flex <= 0.1f)
            passed[1] = true;
        if (!landed && passed[1] && style.airborne && input.flex <= 0.1f &&
            ((hands.leftGrab > 0.1f && hands.rightGrab <= 0.1f && style.grab[0] > 0.75f) ||
             (hands.rightGrab > 0.1f && hands.leftGrab <= 0.1f && style.grab[1] > 0.75f)))
            passed[2] = true;
        if (!landed && previous.airTime > 0.15f && !style.airborne)
        {
            // AirStyle automatically blends out near snow. Require the rider
            // to actually let go too, even if the automatic pose looks right.
            landed = true;
            passed[3] = neutral && (std::max)(previous.grab[0], previous.grab[1]) < 0.1f &&
                        std::abs(previous.skiYaw) < 0.1f;
        }
        previousFlex = m.flexion;
        previous = style;
    }
    else
    {
        const float load = m.skis[0].load + m.skis[1].load;
        const float reach = m.hipHeight - 0.5f * (m.skis[0].height + m.skis[1].height);
        if (tick < Flex + 16 && input.steer > 0.55f && input.edge > 0.55f && m.flexion < 0.4f &&
            load > 400.f && m.skis[0].load > m.skis[1].load)
            passed[0] = ++loaded >= 16;
        if (tick >= Flex && tick < Release + 18 && input.steer > 0.55f && m.flexion > 0.7f && load > 400.f)
        {
            tucked = (std::min)(tucked, reach);
            passed[1] = ++flexed >= 30;
        }
        if (tick >= Release - 18)
        {
            peakLoad = (std::max)(peakLoad, load);
            if (tick < Pop && passed[1] && neutral && m.release > 0.12f && m.flexion < 0.4f)
                passed[2] = true;
            if (passed[2] && neutral)
            {
                extension = (std::max)(extension, reach - tucked);
                if (reach - tucked >= 0.18f && load < 0.65f * peakLoad) passed[3] = true;
            }
        }
    }
    ++tick;
}
}
