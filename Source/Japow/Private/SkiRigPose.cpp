#include "SkiRigPose.h"
#include "SkiMotion.h"

#include <algorithm>
#include <cmath>

namespace JapowSim
{
double RigPoint::length() const
{
    return std::sqrt(dot(*this));
}

namespace
{
constexpr RigPoint Up{0., 0., 1.};
constexpr double PoleLength = 1.14;
constexpr double ArmLink = 0.33;
constexpr double LegLink = 0.425;

double Unit(double value)
{
    return std::clamp(value, 0., 1.);
}

RigPoint Direction(RigPoint v)
{
    return v * (1. / (std::max)(v.length(), 1.e-8));
}

// Same pitch/yaw/roll convention as the ski meshes.
struct Axes
{
    RigPoint forward, right, up;

    Axes(double pitch, double yaw, double roll)
    {
        const RigPoint along{std::cos(yaw), std::sin(yaw), 0.};
        const RigPoint across{-along.y, along.x, 0.};
        const RigPoint normal = Up * std::cos(pitch) - along * std::sin(pitch);
        forward = along * std::cos(pitch) + Up * std::sin(pitch);
        right = across * std::cos(roll) - normal * std::sin(roll);
        up = normal * std::cos(roll) + across * std::sin(roll);
    }
};

RigPoint BendDirection(RigPoint axis, RigPoint guide)
{
    RigPoint bend = guide - axis * guide.dot(axis);
    if (bend.length() < 1.e-6)
    {
        const RigPoint fallback = std::abs(axis.z) < 0.9 ? Up : RigPoint{1., 0., 0.};
        bend = fallback - axis * fallback.dot(axis);
    }
    return Direction(bend);
}

RigPoint Joint(RigPoint start, RigPoint end, RigPoint guide, double link)
{
    const RigPoint span = end - start;
    const double flex = std::sqrt((std::max)(0., link * link - 0.25 * span.dot(span)));
    return (start + end) * 0.5 + BendDirection(Direction(span), guide) * flex;
}

// Slide the preferred glove along the pole sphere until it fits the arm.
// For an unreachable late plant, preserve contact and cap arm extension.
RigPoint Grip(RigPoint shoulder, RigPoint aim, RigPoint tip)
{
    constexpr double Reach = 2. * ArmLink - 0.015;
    const RigPoint preferred = tip + Direction(aim - tip) * PoleLength;
    if ((preferred - shoulder).length() <= Reach)
    {
        return preferred;
    }
    const RigPoint span = tip - shoulder;
    const double distance = span.length();
    const RigPoint axis = Direction(span);
    const double along = std::clamp((span.dot(span) + Reach * Reach - PoleLength * PoleLength)
                                    / (2. * (std::max)(distance, 0.001)), -Reach, Reach);
    const double radius = std::sqrt((std::max)(0., Reach * Reach - along * along));
    return shoulder + axis * along + BendDirection(axis, aim - shoulder) * radius;
}

void Swing(SkiRigPose::Side& side, const SkiMotion& m, int index, const Axes& chest,
           double mid, double settle)
{
    const double sign = index == 0 ? -1. : 1.;
    const RigPoint out = chest.right * sign;
    const bool active = m.pole.side == index;
    const double reach = active ? (m.pole.planted ? 1. : Unit(m.pole.reach)) : 0.;
    // Bring the outside fist forward first, even when the hand starts
    // before the new edge. The basket stays behind it during preparation.
    const double lead = (std::max)(Unit(-sign * m.lean / 0.58), Unit(reach / 0.36));
    const double flare = 0.20 + 0.14 * Unit(sign * m.lean / 0.62) + 0.22 * std::abs(m.edgeCatch);
    // Open the elbow on the forward punch and let the hand settle lower
    // through compression. Leave room to flex again at pole contact.
    const RigPoint arm = chest.forward * (0.32 + 0.20 * lead)
        + out * flare - Up * (0.29 - 0.12 * lead + 0.06 * settle);
    const RigPoint carry = side.shoulder + Direction(arm) * (std::min)(arm.length(), 2. * ArmLink - 0.03);
    const double drop = std::clamp(carry.z - 0.18 + 0.08 * lead, 0.25, 0.99);
    const double back = std::sqrt(PoleLength * PoleLength - drop * drop - 0.24 * 0.24);
    RigPoint shaft = out * 0.24 - chest.forward * back - Up * drop;
    side.hand = carry;
    if (reach > 0.)
    {
        const RigPoint contact{m.pole.x - m.x, m.pole.y - m.y, m.pole.z - mid};
        const double swing = reach * reach * (3. - 2. * reach);
        const RigPoint grip = Grip(side.shoulder, carry + Up * 0.055, contact);
        side.hand = carry + (grip - carry) * swing;
        shaft = Direction(shaft * (1. - swing) + (contact - grip) * swing) * PoleLength;
        side.tip = m.pole.planted ? contact : side.hand + shaft;
    }
    else
    {
        side.tip = carry + shaft;
    }
    const RigPoint guide = out * (0.75 + flare) - chest.forward * 0.52 - Up;
    side.elbow = Joint(side.shoulder, side.hand, guide, ArmLink);
}
}

SkiRigPose SkiRigTiming::solve(const SkiMotion& m, double leftHeight, double rightHeight, double dt,
                                 const float* grabs)
{
    // A new drop-in has no speed, snow reaction or residual lean.
    const double load = m.skis[0].load + m.skis[1].load;
    if (m.speed == 0.f && load == 0. && m.lean == 0.f && m.hipSpeed == 0.f)
    {
        *this = {};
    }
    const auto follow = [dt](double& current, double target, double rate)
    {
        current += (target - current) * (1. - std::exp(-rate * dt));
    };
    const double transfer = (m.skis[0].load - m.skis[1].load) / (std::max)(load, 350.);
    // The rendered body follows resolved lateral snow force. Steering can
    // point the boots across the fall line, but cannot lean the torso into
    // a turn that the snow has not actually produced.
    const double turn = std::clamp(m.bank / 0.48, -1., 1.);
    follow(pressure, transfer, 22.);
    follow(crossover, turn, 15.);
    follow(counter, crossover, 9.);
    follow(chestYaw, std::clamp(double(m.torsoYaw), -0.95, 0.95), 12.);
    follow(trail, crossover, 6.);

    // Absorb the relative closing speed once the skis carry weight again.
    // Knees yield first, then the spine folds and takes longer to recover.
    const double closing = 0.5 * (m.skis[0].verticalSpeed + m.skis[1].verticalSpeed) - m.hipSpeed;
    const double impact = Unit((load - 850.) / 950.) * Unit(closing / 1.8);
    follow(absorption, impact, impact > absorption ? 42. : 9.);
    const double mid = m.skis[0].height - leftHeight;
    const double extension = m.hipHeight - mid - 0.5 * (leftHeight + rightHeight);
    const double compression = Unit((0.76 - extension) / 0.31 + 0.6 * absorption);
    follow(upperFlex, compression, 8.);

    SkiRigPose pose{};
    const double stance = 0.5 * (m.skis[0].yaw + m.skis[1].yaw);
    const Axes feet(0., stance, 0.);
    const Axes pelvis(0., 0.72 * stance + 0.28 * chestYaw, 0.);
    const double setback = 0.15 + 0.11 * m.trim
                          + 0.08 * compression
                          - 0.05 * std::abs(crossover) * (1. - compression);
    const double shift = 0.29 * crossover + 0.035 * pressure + 0.19 * m.edgeCatch;
    pose.hip = Up * (m.hipHeight - mid - 0.048 * absorption)
             - feet.forward * setback + feet.right * shift;
    const double hike = 0.036 * crossover + 0.029 * pressure;
    RigPoint kneeGuide[2];
    for (int i = 0; i < 2; ++i)
    {
        auto& side = pose.sides[i];
        const auto& ski = m.skis[i];
        const double sign = i == 0 ? -1. : 1.;
        const Axes boot(ski.pitch, ski.yaw, ski.edge);
        const RigPoint foot{ski.offsetX, ski.offsetY, i == 0 ? leftHeight : rightHeight};
        side.ankle = foot + boot.up * 0.13;
        side.socket = pelvis.right * (sign * 0.12) - Up * (sign * hike);
        // Fit both legs before bending either. The lower boot limits the
        // pelvis on a split landing without pulling its neighbour off line.
        const RigPoint span = pose.hip + side.socket - side.ankle;
        // Keep some ankle flex even at full load, before the knee locks.
        constexpr double Reach = 2. * LegLink - 0.038;
        const double rise = std::sqrt((std::max)(0., Reach * Reach - span.x * span.x - span.y * span.y));
        pose.hip.z -= (std::max)(0., span.z - rise);
        kneeGuide[i] = boot.forward + boot.up * 0.34 + boot.right * (sign * 0.075);
    }

    pose.pitch = -0.33 - 0.24 * m.skid - 0.31 * upperFlex + 0.10 * m.trim;
    pose.yaw = chestYaw;
    pose.roll = -0.21 * counter + 0.74 * m.edgeCatch;
    const Axes spine(pose.pitch, pose.yaw, pose.roll);
    const Axes chest(0., pose.yaw, 0.);
    pose.shoulders = pose.hip + spine.up * 0.50;
    pose.head = pose.shoulders + spine.forward * 0.025 + spine.up * 0.24;
    pose.lookPitch = -0.20 - 0.075 * upperFlex;
    pose.lookYaw = 0.72 * m.heading + 0.28 * chestYaw;
    pose.lookRoll = 0.38 * pose.roll;
    pose.tail = pose.hip - pelvis.forward * 0.58 - Up * (0.20 - 0.11 * compression)
              - pelvis.right * (0.24 * trail);

    for (int i = 0; i < 2; ++i)
    {
        auto& side = pose.sides[i];
        const double sign = i == 0 ? -1. : 1.;
        side.socket = pose.hip + side.socket;
        side.shoulder = pose.shoulders + spine.right * (sign * 0.22) - spine.up * 0.05;
        Swing(side, m, i, chest, mid, upperFlex);
        if (grabs && grabs[i] > 0.f && !m.pole.planted)
        {
            const auto& ski = m.skis[i];
            const Axes boot(ski.pitch, ski.yaw, ski.edge);
            const RigPoint target = side.ankle + boot.right * (sign * 0.065) - boot.up * 0.11;
            const RigPoint reach = target - side.shoulder;
            const RigPoint grip = side.shoulder + Direction(reach) * (std::min)(reach.length(), 2. * ArmLink - 0.01);
            // Draw the free boot toward the bent arm. At full squeeze the
            // glove meets the outside edge without stretching either link.
            if (ski.load == 0.f)
            {
                side.ankle = side.ankle + (grip - target) * grabs[i];
            }
            const RigPoint move = (grip - side.hand) * grabs[i];
            side.hand = side.hand + move;
            side.tip = side.tip + move;
            side.elbow = Joint(side.shoulder, side.hand, chest.right * sign - chest.forward, ArmLink);
        }
        side.knee = Joint(side.ankle, side.socket, kneeGuide[i], LegLink);
    }
    return pose;
}
}
