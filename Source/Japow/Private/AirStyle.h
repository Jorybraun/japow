#pragma once

#include "SkiMotion.h"

#include <algorithm>
#include <cmath>

namespace JapowSim
{
struct AirStyleInput
{
    float shifty = 0.f; // -1 left to +1 right
    float leftGrab = 0.f; // independent safety grabs, 0..1
    float rightGrab = 0.f;
    bool cancel = false;
};

// Additive rig pose only. Step after SnowRun::Advance and reset with {} on retry.
struct AirStyle
{
    bool airborne = false;
    bool descending = false;
    float airTime = 0.f;
    float skiYaw = 0.f; // radians about the stance centre, both boots and skis
    float grab[2]{}; // hand blend to the outside edge beside the same-side boot

    float TorsoYaw() const { return -0.25f * skiYaw; }

    // Normalized knee draw. A shifty folds the legs less than a safety grab.
    float Retract() const
    {
        return (std::max)({0.45f * std::abs(skiYaw) / MaxYaw, grab[0], grab[1]});
    }

    void Step(float dt, const SkiMotion& motion, const AirStyleInput& input)
    {
        if (!(dt > 0.f) || !std::isfinite(dt))
        {
            return;
        }
        const auto& left = motion.skis[0];
        const auto& right = motion.skis[1];
        // Fresh runs also start with zero loads. Require a real liftoff.
        hasSeenLoad = hasSeenLoad || left.load > 0.f || right.load > 0.f;
        airborne = hasSeenLoad && left.load == 0.f && right.load == 0.f;
        airTime = airborne ? airTime + dt : 0.f;
        descending = airborne && motion.hipSpeed < 0.f;

        // Give the legs about 200 ms to unwind on approach. The tips can
        // still be buried at takeoff, so use clearance only on descent.
        const float clearance = (std::min)(left.tipClearance, right.tipClearance);
        const bool approaching = descending && clearance < -0.20f * motion.hipSpeed;
        const bool pose = airTime >= 0.035f && !approaching && !input.cancel;
        const float shift = std::isfinite(input.shifty) ? std::clamp(input.shifty, -1.f, 1.f) : 0.f;
        skiYaw = Blend(skiYaw, pose ? MaxYaw * shift : 0.f, dt);

        const float squeeze[] = {input.leftGrab, input.rightGrab};
        for (int side = 0; side < 2; ++side)
        {
            // A trigger held for a turn or pop must first be released.
            const float value = std::isfinite(squeeze[side]) ? squeeze[side] : 0.f;
            armed[side] = value <= 0.10f || (armed[side] && airborne && !input.cancel);
            const float reach = std::clamp((value - 0.10f) / 0.90f, 0.f, 1.f);
            grab[side] = Blend(grab[side], pose && armed[side] ? reach : 0.f, dt);
        }
    }

private:
    static constexpr float MaxYaw = 1.12f;
    bool hasSeenLoad = false;
    bool armed[2]{};

    static float Blend(float current, float target, float dt)
    {
        const float rate = target == 0.f ? 22.f : 14.f;
        const float next = target + (current - target) * std::exp(-rate * dt);
        return target == 0.f && std::abs(next) < 0.0001f ? 0.f : next;
    }
};
}
