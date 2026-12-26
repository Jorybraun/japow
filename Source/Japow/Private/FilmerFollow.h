#pragma once

#include "SkiMotion.h"
#include "SnowField.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace JapowSim
{
struct FilmerShot
{
    // Course metres. Convert both points to world space before applying roll.
    struct Point { float x, y, z; };
    Point eye, target;
    float rollDegrees, fovDegrees;
};

class FilmerFollow
{
public:
    struct Look
    {
        bool left, right;
    };

    // One instance per skier. UpdateCamera(0) snaps to a fresh take on retry.
    FilmerShot Update(const SkiMotion& m, const SnowField& snow, float dt, Look look = {})
    {
        const bool mountain = snow.Mountain() != nullptr;
        const float speed = std::clamp(m.speed, 0.f, 32.f);
        const float lens = (mountain ? 70.f : 66.f) + (std::min)(10.f, speed * 0.45f);
        const float load = m.skis[0].load + m.skis[1].load;
        const float compression = std::clamp((load - 1350.f) / 2000.f, 0.f, 1.f);
        // Hips can sink below the surface on landing. Never pull the sightline
        // underground or chase the bed as the skier flies across a hollow.
        const float anchor = (std::max)(m.hipHeight, snow.Sample(m.x, m.y).surface + 0.10f);
        // A lip can hide the entire next landing. Measure the drop along
        // the actual line of travel before the skis leave the snow.
        float exposure = 0.f;
        if (mountain)
        {
            const float ahead = snow.Undisturbed(m.x + 9.f * std::cos(m.heading),
                                                 m.y + 9.f * std::sin(m.heading)).surface;
            exposure = std::clamp((anchor - ahead - 2.4f) / 3.6f, 0.f, 1.f);
        }
        constexpr float circle = 2.f * std::numbers::pi_v<float>;
        const bool snap = !ready || dt <= 0.f || !std::isfinite(dt);
        if (snap)
        {
            ready = true;
            yaw = lastHeading = m.heading;
            hip = anchor;
            fov = lens;
            impact = travel = turnRate = lift = 0.f;
            orbit = hold = 0.f;
            centering = false;
            cliff = exposure;
        }
        else
        {
            // COM velocity keeps tracking the line when the skis slash or spin.
            // Filter its angular velocity separately from the trailing arm.
            const float rate = std::remainder(m.heading - lastHeading, circle) / dt;
            lastHeading = m.heading;
            turnRate = std::lerp(turnRate, std::clamp(rate, -1.5f, 1.5f), 1.f - std::exp(-8.f * dt));
            yaw += std::remainder(m.heading - yaw, circle) * (1.f - std::exp(-10.f * dt));
            hip = std::lerp(hip, anchor, 1.f - std::exp(-12.f * dt));
            fov = std::lerp(fov, lens, 1.f - std::exp(-6.f * dt));
            impact = (std::max)(compression, impact * std::exp(-9.f * dt));
            travel = std::fmod(travel + speed * dt, 10.f);
            lift *= std::exp(-4.f * dt);
            Orbit(look, dt);
            cliff = std::lerp(cliff, exposure, 1.f - std::exp(-(exposure > cliff ? 5.f : 1.5f) * dt));
        }

        const float forward = std::cos(yaw + orbit);
        const float across = std::sin(yaw + orbit);
        const float pace = std::clamp(speed / 20.f, 0.f, 1.f);
        const float overhead = cliff * (std::max)(0.f, 1.f - std::abs(orbit));
        const float back = mountain ? 7.6f + 1.6f * pace - 3.5f * overhead : 5.8f + 0.9f * pace;
        const float height = mountain ? 3.9f + 1.1f * pace + 2.9f * overhead : 2.6f + 0.5f * pace;
        const float side = mountain || snow.HasPillows() ? 1.25f : 0.f;
        const float sway = 0.018f * std::sin(circle * travel / 10.f);
        // At the tree line, trade lateral travel for uphill distance.
        // Let a manual orbit extend past the course boundary. Pinning
        // the boom to the rider's Y flips yaw when it passes overhead.
        const float desiredY = m.y - back * across + side * forward;
        const float limit = float(snow.HalfWidth() - 1);
        const float boundaryY = std::clamp(desiredY, -limit, limit);
        const float eyeY = std::lerp(boundaryY, desiredY, std::clamp(std::abs(orbit) / 0.85f, 0.f, 1.f));
        FilmerShot::Point eye{
            m.x - back * forward - side * across - 1.2f * std::abs(desiredY - eyeY),
            eyeY,
            hip + height + sway - 0.09f * impact
        };

        // Mesh collision is disabled. Rise immediately to clear a lip behind
        // the rider and decay only the excess height between frames.
        const float chest = anchor + 0.25f;
        constexpr int probes = 48;
        for (int i = 1; i <= probes; ++i)
        {
            const float t = float(i) / probes;
            const float ground = snow.Sample(std::lerp(m.x, eye.x, t), std::lerp(m.y, eye.y, t)).surface;
            lift = (std::max)(lift, chest + (ground + 0.22f - chest) / t - eye.z);
        }
        eye.z += lift;

        // Pull the focus back to the skier as the boom moves broadside.
        // A downhill lead at full orbit would point away from the rider.
        const float focus = std::clamp(std::abs(orbit) / 0.85f + 0.65f * overhead, 0.f, 1.f);
        auto target = FrameLine(m, snow, eye, speed, limit);
        target.x = std::lerp(target.x, m.x, focus);
        target.y = std::lerp(target.y, m.y, focus);
        target.z = std::lerp(target.z, anchor + 0.18f, focus);
        const float roll = std::clamp(3.f * m.bank, -2.5f, 2.5f);
        return {eye, target, roll, fov};
    }

private:
    void Orbit(Look look, float dt)
    {
        // Latch a two-button reset until both bumpers are up, even if
        // their releases are a few frames apart.
        if (look.left && look.right)
        {
            centering = true;
            orbit = hold = lift = 0.f;
        }
        else if (!look.left && !look.right)
        {
            centering = false;
            const float elapsed = (std::max)(0.f, dt - hold);
            hold = (std::max)(0.f, hold - dt);
            orbit *= std::exp(-2.8f * elapsed);
            if (std::abs(orbit) < 0.001f)
            {
                orbit = 0.f;
            }
        }
        else if (!centering)
        {
            constexpr float limit = std::numbers::pi_v<float>;
            orbit = std::clamp(orbit + (look.right ? 1.65f : -1.65f) * dt, -limit, limit);
            hold = 0.75f;
        }
    }

    FilmerShot::Point FrameLine(const SkiMotion& m, const SnowField& snow,
                                FilmerShot::Point eye, float speed, float limit) const
    {
        // Integrate a second of the measured turn. Keep a short sightline
        // at the start, and stop leading into a turn as the skier brakes.
        const float arc = (std::max)(speed, snow.Mountain() ? 6.f : 3.f);
        const float turn = std::clamp(turnRate, -0.75f, 0.75f) * (std::min)(speed / 5.f, 1.f);
        float x = 0.f, y = 0.f, distance = 0.f;
        float slope = -std::numeric_limits<float>::infinity();
        constexpr int samples = 24;
        for (int i = 1; i <= samples; ++i)
        {
            const float t = float(i) / samples;
            const float halfTurn = 0.5f * turn * t;
            const float chord = arc * t * (std::abs(halfTurn) < 0.001f ? 1.f : std::sin(halfTurn) / halfTurn);
            x = std::clamp(m.x + chord * std::cos(m.heading + halfTurn), 0.f, float(snow.Length()));
            y = std::clamp(m.y + chord * std::sin(m.heading + halfTurn), -limit, limit);
            distance = (std::max)(1.f, std::hypot(x - eye.x, y - eye.y));
            // A jump or bank in front of a hidden landing sets the skyline.
            const float surface = snow.Undisturbed(x, y).surface;
            slope = (std::max)(slope, (surface + 0.35f - eye.z) / distance);
        }

        // Split the view in angular space. A long lead must not push the
        // boots out of frame as speed rises or the rider crests a drop.
        const float rise = slope * distance;
        const float riderRange = std::hypot(m.x - eye.x, m.y - eye.y, hip - eye.z);
        const float leadRange = std::hypot(distance, rise);
        constexpr float lead = 0.58f;
        const float weight = lead * riderRange / (lead * riderRange + (1.f - lead) * leadRange);
        return {std::lerp(m.x, x, weight), std::lerp(m.y, y, weight), std::lerp(hip, eye.z + rise, weight)};
    }

    bool ready = false;
    bool centering = false;
    float orbit = 0.f, hold = 0.f;
    float cliff = 0.f;
    float yaw = 0.f, lastHeading = 0.f, turnRate = 0.f;
    float hip = 0.f, fov = 0.f, lift = 0.f;
    float impact = 0.f, travel = 0.f;
};
}
