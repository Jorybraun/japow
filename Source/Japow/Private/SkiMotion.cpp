#include "SkiMotion.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace JapowSim
{
namespace
{
// Snow Gym hypotheses, not calibrated material constants. See docs/snow-gym/powder-trim.md.
constexpr float SkierMass = 80.0f;
constexpr float SkiLength = 1.75f;
constexpr float SlopeAngle = 24.0f * std::numbers::pi_v<float> / 180.0f;

float TuningScale(float value)
{
    return std::clamp(value, 0.0f, 2.0f);
}

float EdgeHold(const SkiContact& snow)
{
    // Shear capacity is separate from compressive stiffness. Interlock grows
    // in a track and weakens in wet snow. Keep residual ploughing resistance.
    return 1.0f + 0.20f * std::clamp(snow.compaction, 0.0f, 1.0f)
        - 0.40f * std::clamp(snow.water / 0.08f, 0.0f, 1.0f);
}

float SkiResistance(const SkiMotion& motion, const SkiContact& snow, float load,
                    float dt, float& sink, float& rate)
{
    const float depth = (std::max)(0.0f, snow.depth);
    const float density = std::clamp(snow.density, 20.0f, 917.0f);
    const float water = std::clamp(snow.water, 0.0f, 0.2f);
    const float compact = std::clamp(snow.compaction, 0.0f, 1.0f);
    const float speedSquared = motion.speed * motion.speed;

    // One uniform layer per ski. Approximate the loss of projected base area in a bank.
    // Solve load/area = K*z/H + q*min(z/h,1) for equilibrium sink z. The wetted
    // fraction of a 15 cm shovel ramps up from zero. q models snow closing against
    // an effective 0.18 rad rocker, with less mobile snow in a packed track.
    const float area = SkiLength * 0.11f * std::cos(motion.bank);
    const float pressure = load / area;
    const float stiffness = (8000.0f + 45.0f * density) * (1.0f + 3.0f * compact);
    const float incidence = 0.18f + motion.pitch;
    const float closing = motion.speed * std::sin(incidence);
    const float dynamicPressure = TuningScale(motion.planingLift) * (1.0f - compact)
        * 3.0f * density * closing * closing / (1.0f + 8.0f * water);
    constexpr float WetHeight = 0.15f;
    const float partial = pressure * depth / (stiffness + dynamicPressure * depth / WetHeight);
    const float full = (pressure - dynamicPressure) * depth / stiffness;
    const float target = std::clamp((std::max)(partial, full), 0.0f, depth);

    // Damped vertical response around equilibrium. Faster recovery on unloading
    // gives the release between turns, with no impulse added to downhill speed.
    const float frequency = sink > target ? 7.0f + 5.0f * TuningScale(motion.turnRebound) : 10.0f;
    const float damping = 0.35f + (0.38f + 4.0f * water) * TuningScale(motion.sinkDamping);
    rate += dt * (frequency * frequency * (target - sink) - 2.0f * damping * frequency * rate);
    sink = std::clamp(sink + rate * dt, 0.0f, depth);
    if (sink == 0.0f || sink == depth)
    {
        rate = 0.0f;
    }

    // Resolve that same dynamic support into pressure drag. Add sliding and
    // snow hitting only the exposed boot margins (45 mm total width per ski).
    const float wetted = (std::min)(sink / WetHeight, 1.0f);
    const float support = (std::min)(load, area * dynamicPressure * wetted);
    const float bootArea = 0.045f * (std::max)(0.0f, sink - 0.04f);
    const float sliding = load * (0.045f + 1.25f * water);
    return sliding + support * std::tan(incidence) + 0.5f * density * bootArea * speedSquared;
}
}

void SkiMotion::Step(float dt, const SkiInput& input, const SkiContact& left, const SkiContact& right)
{
    if (x >= 398.0f)
    {
        x = 398.0f;
        speed = 0.0f;
        return;
    }

    const float downhill = 9.81f * std::sin(SlopeAngle);
    const float normal = 9.81f * std::cos(SlopeAngle);
    const float steer = std::clamp(input.steer, -1.0f, 1.0f);
    const float edge = std::clamp(input.edge, 0.0f, 1.0f);
    const float brake = std::clamp(input.brake, 0.0f, 1.0f);
    const float aft = std::clamp(input.aft, -1.0f, 1.0f);

    // The stick aims a traverse. The legs pivot first, then lateral resistance
    // bends the velocity. Edging needs less slip and sustains a larger side load.
    const float aim = 1.15f * steer - heading;
    const float desiredSlip = std::clamp(aim, -1.0f, 1.0f) * (0.40f - 0.24f * edge);
    slip += (desiredSlip - slip) * dt / (0.16f - 0.07f * edge);
    const float leftShare = 0.5f + 0.42f * std::sin(bank);
    const float hold = std::lerp(EdgeHold(right), EdgeHold(left), leftShare);
    const float grip = normal * (0.80f + 0.65f * edge) * hold;
    const float lateral = std::clamp(speed * speed * std::sin(slip) * (0.24f + 0.68f * edge),
                                     -grip, grip);
    bank += (std::atan2(lateral, normal) - bank) * dt / 0.12f;

    // Transfer normal load to the outside ski without increasing its sum.
    const float weight = SkierMass * normal;
    const float leftDrag = SkiResistance(*this, left, weight * leftShare, dt, leftSink, leftSinkRate);
    const float rightDrag = SkiResistance(*this, right, weight * (1.0f - leftShare), dt, rightSink, rightSinkRate);

    // Linear pressure moment about the binding: sin(pitch) ~ 12*lever*sink/L^2.
    // A forward bias at low speed approximates loss of tip support.
    const float diveSpeed = 4.0f * TuningScale(tipDiveThreshold);
    const float dive = std::clamp((diveSpeed - speed) / 4.0f, 0.0f, 1.0f);
    const float lever = 0.12f * aft - 0.045f * dive;
    const float trim = 6.0f * lever * (leftSink + rightSink) / (SkiLength * SkiLength);
    pitch += (std::clamp(trim, -0.14f, 0.14f) - pitch) * dt / 0.14f;

    // Project gravity onto the path and its perpendicular. Regularize yaw
    // below walking speed. A skidding ski loses work in proportion to slip.
    const float yawRate = (lateral - downhill * std::sin(heading)) / (std::max)(speed, 1.0f);
    const float scrub = TuningScale(lateralDrag) * lateral * std::tan(slip);
    const float airDrag = 0.5f * 1.2f * 0.65f * speed * speed; // air density * CdA
    const float drag = (leftDrag + rightDrag + airDrag) / SkierMass + scrub + normal * brake;
    speed = (std::max)(0.0f, speed + dt * (downhill * std::cos(heading) - drag));
    heading += yawRate * dt;

    x += dt * speed * std::cos(heading);
    y += dt * speed * std::sin(heading);
    if (std::abs(y) > 14.0f)
    {
        // Inelastic side boundary: keep only the downhill component.
        y = std::clamp(y, -14.0f, 14.0f);
        speed *= std::cos(heading);
        heading = 0.0f;
        slip = 0.0f;
    }
    if (x >= 398.0f)
    {
        x = 398.0f;
        speed = 0.0f;
    }
}
}
