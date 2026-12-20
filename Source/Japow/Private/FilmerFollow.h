#pragma once

#include "SkiMotion.h"
#include "SnowField.h"
#include <algorithm>
#include <cmath>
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
    // One instance per skier. UpdatePose(0) snaps to a fresh take on retry.
    FilmerShot Update(const SkiMotion& m, const SnowField& snow, float dt)
    {
        const bool crowns = snow.HasPillows() || snow.Mountain();
        const float speed = std::clamp(m.speed, 0.f, 24.f);
        const float lens = (crowns ? 63.f : 68.f) + (std::min)(10.f, speed * 0.45f);
        const float load = m.skis[0].load + m.skis[1].load;
        const float compression = std::clamp((load - 1350.f) / 2000.f, 0.f, 1.f);
        // Hips can sink below the surface on landing. Never pull the sightline
        // underground or chase the bed as the skier flies across a hollow.
        const float anchor = (std::max)(m.hipHeight, snow.Sample(m.x, m.y).surface + 0.10f);
        constexpr float circle = 2.f * std::numbers::pi_v<float>;
        const bool snap = !ready || dt <= 0.f || !std::isfinite(dt);
        if (snap)
        {
            ready = true;
            yaw = m.heading;
            hip = anchor;
            fov = lens;
            impact = travel = 0.f;
        }
        else
        {
            yaw += std::remainder(m.heading - yaw, circle) * (1.f - std::exp(-5.f * dt));
            hip = std::lerp(hip, anchor, 1.f - std::exp(-12.f * dt));
            fov = std::lerp(fov, lens, 1.f - std::exp(-6.f * dt));
            impact = (std::max)(compression, impact * std::exp(-9.f * dt));
            travel = std::fmod(travel + speed * dt, 10.f);
        }

        const float forward = std::cos(yaw);
        const float across = std::sin(yaw);
        const float back = crowns ? 5.05f : 5.6f;
        const float side = crowns ? 1.52f : 0.f;
        const float sway = 0.018f * std::sin(circle * travel / 10.f);
        // At the tree line, trade lateral travel for uphill distance.
        // Keep at least 3 m of separation even at maximum traverse.
        const float desiredY = m.y - back * across + side * forward;
        const float limit = float(snow.HalfWidth() - 1);
        const float eyeY = std::clamp(desiredY, -limit, limit);
        FilmerShot::Point eye{
            m.x - back * forward - side * across - 1.2f * std::abs(desiredY - eyeY),
            eyeY,
            hip + 2.25f + sway - 0.09f * impact
        };

        // The procedural meshes have no collision. Lift the eye just enough to
        // see the skier over intervening crowns, including the lip behind a drop.
        const float chest = anchor + 0.35f;
        for (int i = 1; i <= 16; ++i)
        {
            const float t = i / 16.f;
            const float ground = snow.Sample(std::lerp(m.x, eye.x, t), std::lerp(m.y, eye.y, t)).surface;
            eye.z = (std::max)(eye.z, chest + (ground + 0.22f - chest) / t);
        }

        // At constant turn rate the yaw lag is about 0.2 s of rotation.
        // Aim along the chord of the next 0.2 s of the arc, bounded on reversals.
        const float halfTurn = std::clamp(0.5f * std::remainder(m.heading - yaw, circle), -0.16f, 0.16f);
        const float arc = std::clamp(speed * 0.2f, 1.2f, 2.4f);
        const float chord = arc * (std::abs(halfTurn) < 0.001f ? 1.f : std::sin(halfTurn) / halfTurn);
        const FilmerShot::Point target{
            m.x + chord * std::cos(m.heading + halfTurn),
            m.y + chord * std::sin(m.heading + halfTurn),
            hip + 0.16f
        };
        const float roll = std::clamp(3.f * m.bank, -2.5f, 2.5f);
        return {eye, target, roll, fov};
    }

private:
    bool ready = false;
    float yaw = 0.f, hip = 0.f, fov = 0.f;
    float impact = 0.f, travel = 0.f;
};
}
