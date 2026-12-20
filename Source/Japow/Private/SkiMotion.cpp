#include "SkiMotion.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace JapowSim
{
namespace
{
// Reduced athlete and equipment model. All response coefficients are tuning hypotheses.
constexpr float Mass = 80.f;
constexpr float SkiMass = 4.f; // ski, boot and effective lower-leg inertia
constexpr float BodyMass = Mass - 2.f * SkiMass;
constexpr float Slope = 24.f * std::numbers::pi_v<float> / 180.f;
const float NormalGravity = 9.81f * std::cos(Slope);
const float DownhillGravity = 9.81f * std::sin(Slope);

float Scale(float value)
{
    return std::clamp(value, 0.f, 2.f);
}

float Approach(float current, float target, float rate, float dt)
{
    return current + (target - current) * (1.f - std::exp(-rate * dt));
}

void Athlete(SkiMotion& m, const SkiInput& input, float dt)
{
    const float steer = std::clamp(input.steer, -1.f, 1.f);
    const float edge = std::clamp(input.edge, 0.f, 1.f);
    const float oldEffort = std::abs(m.lean) + 0.45f * m.edgeEffort;
    m.lean = Approach(m.lean, 0.62f * steer, 22.f, dt);
    m.trim = Approach(m.trim, std::clamp(input.aft, -1.f, 1.f), 10.f, dt);
    m.brakeEffort = Approach(m.brakeEffort, std::clamp(input.brake, 0.f, 1.f), 20.f, dt);
    m.sweepEffort = Approach(m.sweepEffort, std::clamp(input.sweep, -1.f, 1.f), 18.f, dt);
    m.edgeEffort = Approach(m.edgeEffort, edge * std::abs(steer), 24.f, dt);
    m.flexion = Approach(m.flexion, std::clamp(input.flex, 0.f, 1.f), 16.f, dt);

    // Retraction responds to falling effort, including a one-thumb change of edge.
    const float effortDrop = oldEffort - std::abs(m.lean) - 0.45f * m.edgeEffort;
    m.release = std::clamp(m.release * std::exp(-(8.f - 3.f * Scale(m.turnRebound)) * dt) + effortDrop, 0.f, 0.65f);
}

float TurnLeg(SkiMotion& m, SkiBlade& ski, float side, float dt)
{
    const float leg = m.lean / 0.62f;
    const float engagement = m.edgeEffort;
    const float roll = m.lean * (0.67f + 0.57f * engagement) - side * 0.14f * leg * leg;
    ski.edge = Approach(ski.edge, roll + 0.32f * m.sweepEffort, 17.f, dt);

    // Bounded boot torque steers the skis. A quick sweep skids the tails.
    // Opposite snow moments about the bindings tend to align a loaded ski.
    const float twist = std::clamp(1.15f * leg - m.heading, -1.f, 1.f);
    const float restAngle = twist * (0.46f - 0.07f * engagement) + 0.65f * m.sweepEffort;
    const float error = restAngle - (ski.yaw - m.heading);
    // Divide the hip reaction between ski yaw and the fore/aft shear
    // couple that the stance can transmit through the two contacts.
    const float stabilize = 5.f * m.torsoYaw + 1.f * m.torsoRate;
    const float torque = std::clamp(110.f * error - 9.5f * ski.yawRate + stabilize, -44.f, 44.f);
    m.steeringWork += torque * (ski.yawRate - m.torsoRate) * dt;
    const float moment = torque - 0.032f * ski.lateral;
    ski.yawRate += dt * moment / 0.32f;
    ski.yaw += dt * ski.yawRate;
    return torque;
}

struct Reaction
{
    float normal = 0.f;
    float moment = 0.f;
    float drag = 0.f;
    float grip = 0.f;
};

// Integrate a three-strip approximation to the pressure distribution. The same
// dynamic pressure supplies support and ploughing resistance at each strip.
void Patch(Reaction& force, const SkiContact& snow, float sink, float arm, float area,
           float incidence, float speed, float lift, float closing, float damping)
{
    if (sink <= 0.f || snow.depth <= 0.f)
    {
        return;
    }
    const float density = std::clamp(snow.density, 20.f, 917.f);
    const float compact = std::clamp(snow.compaction, 0.f, 1.f);
    const float water = std::clamp(snow.water, 0.f, 0.2f);
    const float stiffness = (8000.f + 45.f * density) * (1.f + 3.f * compact);
    const float flow = speed * std::sin(incidence);
    const float dynamic = lift * (1.f - compact) * 3.f * density * flow * flow
                        * (std::min)(sink / 0.15f, 1.f) / (1.f + 8.f * water);
    const float elastic = stiffness * sink / (std::max)(0.12f, snow.depth);
    const float viscous = (650.f + 530.f * damping + 5200.f * water) * closing;
    const float support = area * (std::max)(0.f, elastic + dynamic + viscous);
    force.normal += support;
    force.moment += support * arm;
    force.drag += support * (0.045f + 1.25f * water)
                + (std::min)(support, area * dynamic) * std::tan(incidence);
    force.grip += support * (1.f + 0.2f * compact - 0.4f * (std::min)(water / 0.08f, 1.f));
}

float LegSupport(SkiMotion& m, SkiBlade& ski, float side, float dt)
{
    const float extension = m.hipHeight - ski.height;
    const float relativeSpeed = m.hipSpeed - ski.verticalSpeed;
    const float transfer = std::clamp(0.76f * m.lean + 0.16f * m.bank, -0.65f, 0.65f);
    const float retract = 0.14f * m.release * Scale(m.turnRebound);
    // Flexion shortens both legs. Standing up pushes through the same springs
    // and boot reactions, so only external contact can lift the whole skier.
    const float reach = (std::max)(0.40f, 0.76f - retract - 0.08f * m.brakeEffort
                                    - 0.05f * std::abs(m.sweepEffort) - 0.31f * m.flexion);
    const float active = BodyMass * NormalGravity * 0.5f * (1.f - side * transfer);
    const float spring = 2200.f * (reach - extension);
    const float resistance = 145.f * relativeSpeed;
    const float effort = std::clamp(active + spring - resistance, -85.f, 1200.f);
    m.legWork += effort * relativeSpeed * dt;
    ski.legForce = effort;
    return effort;
}

void SupportSki(const SkiMotion& m, SkiBlade& ski, const SkiProfile& p, float dt)
{
    const float sinYaw = std::sin(ski.yaw);
    const float cosYaw = std::cos(ski.yaw);
    const float grade = std::atan(p.gradeX * cosYaw + p.gradeY * sinYaw);
    const float rise = m.speed * (p.gradeX * std::cos(m.heading) + p.gradeY * std::sin(m.heading));
    const float closing = rise - ski.verticalSpeed;
    const float tipHeight = ContactArm * std::sin(ski.pitch);
    const float area = 1.75f * 0.11f * std::cos(ski.edge);
    const float incidence = std::clamp(0.18f + ski.pitch - grade, 0.02f, 0.38f);
    const float lift = Scale(m.planingLift);
    const float damp = Scale(m.sinkDamping);
    Reaction force;
    auto strip = [&](const SkiContact& snow, float arm, float height, float share)
    {
        const float sink = std::clamp(snow.surface - height, 0.f, snow.depth);
        Patch(force, snow, sink, arm, area * share, incidence, m.speed, lift,
              closing - arm * ski.pitchRate, damp);
    };
    strip(p.tip, ContactArm, ski.height + tipHeight, 0.25f);
    strip(p.boot, 0.f, ski.height, 0.5f);
    strip(p.tail, -ContactArm, ski.height - tipHeight, 0.25f);

    // The ankle shifts the line of action. The snow moment resists pitch.
    const float dive = std::clamp(Scale(m.tipDiveThreshold) - m.speed / 4.f, 0.f, 1.f);
    const float ankle = ski.legForce * (0.12f * m.trim - 0.045f * dive);
    // With no support the boots relax toward neutral instead of tracking
    // the slope beneath an airborne ski.
    const float targetPitch = force.normal > 0.f ? grade : 0.f;
    const float pitchMoment = force.moment + ankle + 170.f * (targetPitch - ski.pitch) - 12.f * ski.pitchRate;
    ski.pitchRate = std::clamp(ski.pitchRate + dt * pitchMoment / 0.85f, -3.f, 3.f);
    ski.pitch = std::clamp(ski.pitch + dt * ski.pitchRate, -0.48f, 0.48f);
    ski.verticalSpeed += dt * ((force.normal - ski.legForce) / SkiMass - NormalGravity);
    const float offset = ContactArm * std::sin(ski.pitch);
    const float bed = (std::max)({p.boot.surface - p.boot.depth,
        p.tip.surface - p.tip.depth - offset, p.tail.surface - p.tail.depth + offset});
    ski.height += dt * ski.verticalSpeed;
    if (ski.height < bed)
    {
        const float impulse = SkiMass * (std::max)(0.f, rise - ski.verticalSpeed);
        const float reaction = impulse / dt;
        ski.verticalSpeed += impulse / SkiMass;
        ski.height = bed;
        force.normal += reaction;
        force.grip += reaction;
        force.drag += 0.08f * reaction;
    }
    ski.tipClearance = ski.height + offset - p.tip.surface;
    ski.tailSink = std::clamp(p.tail.surface - ski.height + offset, 0.f, p.tail.depth);
    ski.sink = std::clamp(p.boot.surface - ski.height, 0.f, p.boot.depth);
    // A skidding boot presents part of its side to the flow in addition to
    // the toe margins outside the shovel wake. Effective exposed length is
    // provisional. The boot contribution falls away as the binding clears.
    const float width = 0.045f + 0.18f * std::abs(std::sin(ski.yaw - m.heading));
    const float bootArea = width * (std::max)(0.f, ski.sink - 0.04f);
    ski.drag = force.drag + 0.5f * p.boot.density * bootArea * m.speed * m.speed;
    ski.load = force.normal;
    ski.grip = force.grip * (0.72f + 0.94f * std::abs(ski.edge));
}

struct PathForces
{
    float across = 0.f;
    float resistance = 0.f;
    float grade = 0.f;
};

void ResolveSki(const SkiMotion& m, SkiBlade& ski, const SkiProfile& snow, PathForces& path)
{
    const float alongX = std::cos(m.heading);
    const float alongY = std::sin(m.heading);
    // The legs constrain the boots to a stance. Include the velocity of each
    // binding as the stance pivots and the outside ski travels a longer arc.
    const float stanceRate = 0.5f * (m.skis[0].yawRate + m.skis[1].yawRate);
    const float vx = m.speed * alongX - stanceRate * ski.offsetY;
    const float vy = m.speed * alongY + stanceRate * ski.offsetX;
    const float localAlong = vx * std::cos(ski.yaw) + vy * std::sin(ski.yaw);
    const float localSlip = vx * std::sin(ski.yaw) - vy * std::cos(ski.yaw);
    ski.slip = std::atan2(localSlip, (std::max)(1.f, localAlong));
    // Edge angle changes how effectively slip engages the snow. Grip remains
    // limited by the pressure and material at each contact.
    const float bite = 0.26f + 0.20f * std::abs(ski.edge)
                     + 2.4f * (std::max)(0.f, std::abs(ski.edge) - 0.46f);
    const float demand = 0.5f * Mass * bite * localSlip * m.speed;
    ski.lateral = std::clamp(demand, -ski.grip, ski.grip);
    const float delta = ski.yaw - m.heading;
    const float scrub = (std::max)(0.f, ski.lateral * std::sin(delta));
    const float brake = (std::min)(ski.grip, ski.load * (1.15f * m.brakeEffort + 0.55f * std::abs(m.sweepEffort)));
    path.resistance += ski.drag + Scale(m.lateralDrag) * scrub + brake;
    path.across += ski.lateral * std::cos(delta)
                 - ski.load * (snow.gradeY * alongX - snow.gradeX * alongY);
    path.grade += ski.load * (snow.gradeX * alongX + snow.gradeY * alongY);
}
}

SkiMotion::SkiMotion()
{
    skis[0].offsetY = -0.20f;
    skis[1].offsetY = 0.20f;
}

void SkiMotion::Step(float dt, const SkiInput& input, const SkiContact& left, const SkiContact& right)
{
    const SkiProfile profiles[] = {{left, left, left}, {right, right, right}};
    StepProfiles(dt, input, profiles);
}

void SkiMotion::StepProfiles(float dt, const SkiInput& input, const SkiProfile (&snow)[2])
{
    hitBoundary = false;
    if (x >= 398.f || dt <= 0.f)
    {
        return;
    }
    Athlete(*this, input, dt);
    const float torque = TurnLeg(*this, skis[0], -1.f, dt) + TurnLeg(*this, skis[1], 1.f, dt);
    // The outside snow contact also supplies a restoring moment about the
    // rider through the binding. The boot effort itself cancels internally.
    const float capacity = 0.20f * (skis[0].grip + skis[1].grip);
    const float couple = std::clamp(70.f * (0.22f * heading - torsoYaw) - 24.f * torsoRate, -capacity, capacity);
    torsoRate += dt * (couple - torque) / 5.f;
    torsoYaw += dt * torsoRate;
    const float stance = 0.5f * (skis[0].yaw + skis[1].yaw);

    // Substep the light ski masses against the much stiffer snow springs.
    const int steps = static_cast<int>(std::ceil(dt * 480.f));
    const float h = dt / steps;
    Reaction mean[2];
    for (int step = 0; step < steps; ++step)
    {
        const float left = LegSupport(*this, skis[0], -1.f, h);
        const float right = LegSupport(*this, skis[1], 1.f, h);
        for (int side = 0; side < 2; ++side)
        {
            auto& ski = skis[side];
            SupportSki(*this, ski, snow[side], h);
            mean[side].normal += ski.load / steps;
            mean[side].drag += ski.drag / steps;
            mean[side].grip += ski.grip / steps;
        }
        hipSpeed += h * ((left + right + pole.support) / BodyMass - NormalGravity);
        hipHeight += h * hipSpeed;
    }

    PathForces path;
    for (int i = 0; i < 2; ++i)
    {
        skis[i].load = mean[i].normal;
        skis[i].grip = mean[i].grip;
        skis[i].drag = mean[i].drag;
        const float offset = i == 0 ? -0.20f : 0.20f;
        skis[i].offsetX = -offset * std::sin(stance);
        skis[i].offsetY = offset * std::cos(stance);
        ResolveSki(*this, skis[i], snow[i], path);
    }
    leftSinkRate = snow[0].boot.depth > 0.f ? (skis[0].sink - leftSink) / dt : 0.f;
    rightSinkRate = snow[1].boot.depth > 0.f ? (skis[1].sink - rightSink) / dt : 0.f;
    leftSink = skis[0].sink;
    rightSink = skis[1].sink;
    slip = 0.5f * (skis[0].slip + skis[1].slip);
    pitch = 0.5f * (skis[0].pitch + skis[1].pitch);
    bank = Approach(bank, std::atan2(path.across, Mass * NormalGravity), 9.f, dt);
    // A braced start resists gravity while the athlete settles into the snow.
    const bool braced = speed == 0.f && input.brake >= 0.8f &&
        (skis[0].height <= snow[0].boot.surface || skis[1].height <= snow[1].boot.surface);
    const float acceleration = braced ? 0.f : DownhillGravity * std::cos(heading)
                             - (path.grade + path.resistance + 0.39f * speed * speed) / Mass;
    const float turn = path.across / Mass - DownhillGravity * std::sin(heading);
    snowLoss += path.resistance * speed * dt;
    speed = (std::max)(0.f, speed + acceleration * dt);
    heading = std::clamp(heading + dt * turn / (std::max)(speed, 1.f), -1.48f, 1.48f);

    x += dt * speed * std::cos(heading);
    y += dt * speed * std::sin(heading);
    if (std::abs(y) > 14.f)
    {
        hitBoundary = true;
        y = std::clamp(y, -14.f, 14.f);
        speed *= std::cos(heading);
        heading = 0.f;
        for (int i = 0; i < 2; ++i)
        {
            auto& ski = skis[i];
            ski.yawRate = 0.f;
            ski.yaw = 0.f;
            ski.offsetX = 0.f;
            ski.offsetY = i == 0 ? -0.20f : 0.20f;
        }
    }
    if (x >= 398.f)
    {
        x = 398.f;
        speed = 0.f;
    }
}
}
