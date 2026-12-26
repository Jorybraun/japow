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
constexpr float TailAreaShare = 0.25f;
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
    const float oldEffort = std::abs(m.legLean) + 0.45f * m.edgeEffort;
    // Quicker foot response through centre, retaining fine aim at small
    // deflections and the same maximum lean on a committed edge.
    const float rollInput = steer * (1.f + 0.28f * std::abs(steer) * (1.f - std::abs(steer)));
    m.legLean = Approach(m.legLean, 0.62f * rollInput, 30.f, dt);
    // Move the hips inside the arc with the lateral reaction. The feet
    // can change edge while the body is still crossing the skis.
    m.lean = Approach(m.lean, m.legLean + 0.21f * m.bank, 18.f, dt);
    const float brake = std::clamp(input.brake, 0.f, 1.f);
    // Keep the old right-stick pressure curve, but only the dedicated brake
    // twists the boots into a wedge. A light pull blends from forward trim.
    const float trim = std::clamp(input.aft + (std::min)(input.pressure, 0.f), -1.f, 1.f);
    const float pull = std::cbrt(std::clamp(input.pressure, brake, 1.f));
    const float back = (std::max)(trim, std::lerp((std::min)(trim, 0.f), 1.f, pull));
    m.trim = Approach(m.trim, std::clamp(back, -1.f, 1.f), 10.f, dt);
    m.hipSetback = 0.34f * (std::max)(m.trim, 0.f);
    m.wedge = Approach(m.wedge, std::sqrt(brake), 10.f, dt);
    m.sweepEffort = Approach(m.sweepEffort, std::clamp(input.sweep, -1.f, 1.f), 18.f, dt);
    m.edgeEffort = Approach(m.edgeEffort, edge * std::abs(steer), 24.f, dt);
    // Feet can redirect quickly in a short swing. Sustained steering rolls
    // progressively onto the edge even without a trigger. A reversal must
    // build its own arc, irrespective of which way the skier is travelling.
    const float commitment = std::clamp(2.f * std::abs(steer) - 1.f, 0.f, 1.f);
    const auto& outside = m.skis[steer > 0.f ? 0 : 1];
    const float support = std::clamp(outside.load / (0.5f * Mass * NormalGravity), 0.f, 1.f);
    m.heldSteer = steer * outside.lateral > 0.f ? Approach(m.heldSteer, support * std::abs(steer), 3.f, dt) : 0.f;
    m.carve = commitment * std::clamp(2.f * m.heldSteer - 1.f, 0.f, 1.f);
    const float flex = std::clamp(input.flex, 0.f, 1.f);
    m.extensionEffort = (std::max)(0.f, m.flexion - flex);
    m.flexion = Approach(m.flexion, flex, 16.f, dt);

    // Retraction responds to falling effort, including a one-thumb change of edge.
    const float effortDrop = oldEffort - std::abs(m.legLean) - 0.45f * m.edgeEffort;
    m.release = std::clamp(m.release * std::exp(-(8.f - 3.f * Scale(m.turnRebound)) * dt) + effortDrop, 0.f, 0.65f);
}

float TailPressure(const SkiMotion& m)
{
    return std::clamp((m.hipSetback - 0.15f) / 0.19f, 0.f, 1.f);
}

float TurnLeg(SkiMotion& m, SkiBlade& ski, float side, float steer, float dt)
{
    const float leg = m.legLean / 0.62f;
    const float engagement = (std::max)(m.edgeEffort, 0.72f * m.carve);
    const float roll = m.legLean * (0.67f + 0.57f * engagement) - side * 0.14f * leg * leg;
    // Let the feet flatten before the body finishes moving across them.
    // At centre, align with travel instead of winding up a counter-turn.
    const float centred = std::clamp(1.f - 6.f * std::abs(steer), 0.f, 1.f);
    const float flatten = centred * std::clamp((m.release - 0.22f) / 0.12f, 0.f, 1.f);
    const float targetEdge = roll * (1.f - flatten) + 0.32f * m.sweepEffort - side * 0.49f * m.wedge;
    const float edgeRate = std::lerp(23.f, 38.f, flatten);
    ski.edge = Approach(ski.edge, std::clamp(targetEdge, -1.22f, 1.22f), edgeRate, dt);

    // Bounded boot torque steers the skis. A quick sweep skids the tails.
    // Opposite snow moments about the bindings tend to align a loaded ski.
    // On a committed edge let the legs follow the arc. Otherwise the
    // fall-line restoring torque unwinds the boots partway through the turn.
    // Ease the boots downhill as the skier loses the speed to sustain a traverse.
    const float follow = std::clamp((m.speed - 4.f) / 6.f, 0.f, 1.f);
    const float restore = std::clamp(2.f * std::abs(leg), 0.25f, 1.f);
    const float twist = std::clamp((1.15f + 0.31f * m.carve * follow) * leg - m.heading * restore, -1.f, 1.f);
    // With centred pressure the hand leads the edge. A weighted tail or
    // deliberate counter-sweep opens a skid. Avoid stacking two full twists.
    const float slash = (std::max)(TailPressure(m), -leg * m.sweepEffort);
    const float sweep = std::lerp(0.25f, 0.65f, slash) * m.sweepEffort;
    const float overlap = leg * m.sweepEffort > 0.f ? std::abs(leg) : 0.f;
    const float restAngle = (1.f - flatten) * twist * (0.36f + 0.03f * engagement)
                          + sweep * (1.f - overlap) - side * 0.22f * m.wedge;
    const float error = restAngle - (ski.yaw - m.heading);
    // Divide the hip reaction between ski yaw and the fore/aft shear
    // couple that the stance can transmit through the two contacts.
    const float stabilize = 5.f * (m.torsoYaw - 0.70f * m.heading) + m.torsoRate;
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
    float tip = 0.f;
    float tail = 0.f;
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
    // Add progressive support as a deep impact crushes the pore space.
    // The onset and late compression curve are tuning parameters.
    const float strain = sink / (std::max)(0.12f, snow.depth);
    const float crushing = (std::max)(0.f, strain - 0.42f);
    const float elastic = stiffness * strain * (1.f + 22.f * crushing * crushing);
    // Crushed powder does little work on the ski as it unloads.
    const float packing = std::clamp(crushing * 8.f, 0.f, 1.f);
    const float viscous = (650.f + 530.f * damping + 5200.f * water + 5800.f * packing) * closing;
    const float unload = std::clamp(-closing, 0.f, 1.f);
    const float support = area * (std::max)(0.f, elastic * (1.f - packing * unload) + dynamic + viscous);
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
    const float transfer = std::clamp(0.76f * m.lean + 0.30f * m.edgeCatch, -0.65f, 0.65f);
    // A tuck can load the outside leg without sitting back on the tails.
    // Only a resolved snow reaction can preload the spring.
    const float pressure = TailPressure(m);
    const float load = std::clamp(ski.tailLoad / 140.f, 0.f, 1.f);
    const float bite = std::clamp(ski.lateral * ski.edge / (0.5f * Mass * NormalGravity), 0.f, 1.f);
    const float tail = pressure * load * (0.4f + 0.6f * (std::min)(1.f, std::abs(ski.edge)));
    const float preload = (std::max)(tail, m.flexion * bite);
    ski.compression = Approach(ski.compression, preload, 12.f, dt);
    const float rebound = Scale(m.turnRebound);
    const float retract = (0.14f + 0.06f * ski.compression) * m.release * rebound;
    // Brace against the last resolved edge reaction. As the edge lets go,
    // the leg takes up that travel and the snow lifts the unloaded ski.
    const float press = 0.04f * ski.compression * bite;
    // Flexion shortens both legs. Standing up pushes through the same springs
    // and boot reactions, so only external contact can lift the whole skier.
    const float reach = (std::max)(0.40f, 0.76f + press - retract - 0.12f * pressure - 0.08f * ski.compression * rebound
                                    - 0.05f * std::abs(m.sweepEffort) - 0.31f * m.flexion);
    const float active = BodyMass * NormalGravity * 0.5f * (1.f - side * transfer);
    const float spring = 2200.f * (reach - extension);
    const float resistance = 145.f * relativeSpeed;
    // Muscle force saturates. As the leg folds, passive compression
    // transfers the remaining impact to the ski instead of letting the
    // pelvis pass through the binding.
    constexpr float braceLength = 0.56f;
    const float folded = (std::max)(0.f, braceLength - extension);
    // Brace on a fast fall or a bank driving a ski up into the body.
    // A normal short hop leaves the skier free to absorb it in a tuck.
    if (m.hipSpeed < -4.1f || relativeSpeed < -4.1f)
    {
        ski.bracedLanding = true;
    }
    // A held tuck can settle below braceLength. Release as soon as the
    // recovering leg reaches its requested length in that stance.
    else if (relativeSpeed >= 0.f && extension >= (std::min)(braceLength, reach))
    {
        ski.bracedLanding = false;
    }
    const float cushion = ski.bracedLanding
        ? folded * (std::max)(0.f, 5500.f - 12800.f * relativeSpeed) : 0.f;
    // Absorb a bottomed landing before extending again. Slow the
    // extension of a folded leg so it cannot spring the rider off the bed.
    const float recovery = ski.bracedLanding ? 1250.f * (std::max)(0.f, relativeSpeed) : 0.f;
    const float effort = std::clamp(active + spring - resistance - recovery, -85.f, 1200.f) + cushion;
    m.legWork += effort * relativeSpeed * dt;
    ski.legForce = effort;
    return effort;
}

unsigned SupportSki(const SkiMotion& m, SkiBlade& ski, const SkiProfile& p, float dt)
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
    unsigned contacts = 0;
    auto strip = [&](const SkiContact& snow, float arm, float height, float share)
    {
        const float sink = std::clamp(snow.surface - height, 0.f, snow.depth);
        const float before = force.normal;
        Patch(force, snow, sink, arm, area * share, incidence, m.speed, lift,
              closing - arm * ski.pitchRate, damp);
        if (force.normal > before)
        {
            contacts |= snow.region;
        }
    };
    strip(p.tip, ContactArm, ski.height + tipHeight, 0.25f);
    ski.tipLoad = force.normal;
    strip(p.boot, 0.f, ski.height, 0.5f);
    const float frontAndBoot = force.normal;
    strip(p.tail, -ContactArm, ski.height - tipHeight, TailAreaShare);

    ski.tailLoad = force.normal - frontAndBoot;

    // The ankle shifts the line of action. The snow moment resists pitch.
    const float dive = std::clamp(Scale(m.tipDiveThreshold) - m.speed / 4.f, 0.f, 1.f);
    // As the legs extend, rock onto the loaded tails to lift the shovels.
    const float rock = 0.28f * m.extensionEffort * ski.compression * Scale(m.turnRebound);
    const float ankle = ski.legForce * (0.12f * m.trim + 0.55f * m.hipSetback + rock - 0.045f * dive);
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
        if (reaction > 0.f)
        {
            if (bed == p.boot.surface - p.boot.depth) contacts |= p.boot.region;
            if (bed == p.tip.surface - p.tip.depth - offset) contacts |= p.tip.region;
            if (bed == p.tail.surface - p.tail.depth + offset) contacts |= p.tail.region;
        }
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
    // A deep impact displaces powder in front of the boots. Limit
    // this drag to the momentum available from the contact reaction.
    const float impact = std::clamp((-m.hipSpeed - 4.f) / 5.f, 0.f, 1.f);
    const float buried = std::clamp((ski.sink - .25f) / .35f, 0.f, 1.f);
    force.drag += .8f * impact * buried * force.normal;
    const float bootArea = force.normal > 0.f ? width * (std::max)(0.f, ski.sink - 0.04f) : 0.f;
    ski.drag = force.drag + 0.5f * p.boot.density * bootArea * m.speed * m.speed;
    ski.load = force.normal;
    ski.grip = force.grip * (0.72f + 0.94f * std::abs(ski.edge));
    return contacts;
}

struct PathForces
{
    float across = 0.f;
    float resistance = 0.f;
    float grade = 0.f;
    float skid = 0.f;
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
    // Forward pressure tightens the arc only through a loaded, edged shovel.
    const float shovel = (std::max)(0.f, -m.trim) * ski.tipLoad * std::abs(ski.edge);
    // Catch slip on the loaded edge while running downhill. Fade this
    // extra bite across the hill so a reversal can still pivot freely.
    const float downhill = (std::max)(0.f, 1.f - 2.f * std::abs(m.heading));
    const float entry = downhill * std::clamp(2.f * m.edgeEffort - 1.f, 0.f, 1.f)
                      * std::clamp(ski.slip * ski.edge * 8.f, 0.f, 1.f);
    const float purchase = 1.f + (std::max)(m.carve, entry) * std::abs(ski.edge);
    ski.grip = (ski.grip + shovel) * purchase;
    const float bite = 0.26f + 0.20f * std::abs(ski.edge)
                     + 2.4f * (std::max)(0.f, std::abs(ski.edge) - 0.46f)
                     + shovel / (std::max)(1.f, ski.load);
    const float demand = 0.5f * Mass * bite * purchase * localSlip * m.speed;
    ski.lateral = std::clamp(demand, -ski.grip, ski.grip);
    const float delta = ski.yaw - m.heading;
    const float scrub = (std::max)(0.f, ski.lateral * std::sin(delta));
    // Shearing snow with a buried, yawed tail dissipates energy. The tail
    // cannot brake in the air or if it slides along its own axis.
    const float slip = std::abs(std::sin(delta));
    const float biteDepth = std::clamp(ski.tailSink / 0.15f, 0.f, 1.f);
    // A small cutting angle at low speed must not lock the tails. Only a
    // deliberate wedge can maintain full resistance down to a stop.
    const float shear = (std::min)(1.f, slip * (std::max)(m.speed / 5.f, 11.f * m.wedge));
    const float skid = TailPressure(m) * shear;
    if (ski.tailLoad > 0.f)
    {
        path.skid += 0.5f * skid;
    }
    // A tracking tail cuts in the shovel's wake. Only a sideways tail or
    // deliberate wedge presents the full buried area to undisturbed snow.
    const float exposed = std::clamp(4.f * (slip - 0.06f) + m.wedge, 0.f, 1.f);
    const float tail = (0.45f + 2.15f * m.wedge) * ski.tailLoad * biteDepth * skid * exposed;
    const float sweep = 0.55f * ski.tailLoad * std::abs(m.sweepEffort) * shear * exposed;
    // Limit ploughing by the supported weight as well as available edge grip.
    const float plough = (std::min)({ski.grip, 0.72f * ski.load, tail + sweep});
    path.resistance += ski.drag + Scale(m.lateralDrag) * scrub + plough;
    path.across += ski.lateral * std::cos(delta)
                 - ski.load * (snow.gradeY * alongX - snow.gradeX * alongY);
    path.grade += ski.load * (snow.gradeX * alongX + snow.gradeY * alongY);
}
}

void SkiInput::SetTriggers(float left, float right, bool fullEdge, bool fullFlex)
{
    edge = fullEdge ? 1.f : (steer < 0.f ? left : right);
    flex = fullFlex ? 1.f : (std::min)(left, right);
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

unsigned SkiMotion::StepProfiles(float dt, const SkiInput& input, const SkiProfile (&snow)[2], SkiBounds bounds)
{
    hitBoundary = false;
    if (x >= bounds.finish || dt <= 0.f)
    {
        return 0;
    }
    Athlete(*this, input, dt);
    const float torque = TurnLeg(*this, skis[0], -1.f, input.steer, dt)
                       + TurnLeg(*this, skis[1], 1.f, input.steer, dt);
    // The outside snow contact also supplies a restoring moment about the
    // rider through the binding. The boot effort itself cancels internally.
    const float capacity = 0.20f * (skis[0].grip + skis[1].grip);
    // Feed the binding reaction back through loaded skis. With no contact
    // capacity, twisting the boots still counter-rotates the upper body.
    const float follow = 160.f * (0.70f * heading - torsoYaw) - 50.f * torsoRate;
    const float couple = std::clamp(follow + torque, -capacity, capacity);
    torsoRate += dt * (couple - torque) / 5.f;
    torsoYaw += dt * torsoRate;
    const float stance = 0.5f * (skis[0].yaw + skis[1].yaw);

    // Substep the light ski masses against the much stiffer snow springs.
    const bool landing = hipSpeed < -4.f || skis[0].bracedLanding || skis[1].bracedLanding;
    const int steps = static_cast<int>(std::ceil(dt * (landing ? 1920.f : 480.f)));
    const float h = dt / steps;
    Reaction mean[2];
    unsigned contacts = 0;
    for (int step = 0; step < steps; ++step)
    {
        const float left = LegSupport(*this, skis[0], -1.f, h);
        const float right = LegSupport(*this, skis[1], 1.f, h);
        for (int side = 0; side < 2; ++side)
        {
            auto& ski = skis[side];
            contacts |= SupportSki(*this, ski, snow[side], h);
            mean[side].normal += ski.load / steps;
            mean[side].tip += ski.tipLoad / steps;
            mean[side].tail += ski.tailLoad / steps;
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
        skis[i].tipLoad = mean[i].tip;
        skis[i].tailLoad = mean[i].tail;
        skis[i].grip = mean[i].grip;
        skis[i].drag = mean[i].drag;
        const float offset = i == 0 ? -0.20f : 0.20f;
        skis[i].offsetX = -offset * std::sin(stance);
        skis[i].offsetY = offset * std::cos(stance);
        ResolveSki(*this, skis[i], snow[i], path);
    }
    skid = path.skid;
    leftSinkRate = snow[0].boot.depth > 0.f ? (skis[0].sink - leftSink) / dt : 0.f;
    rightSinkRate = snow[1].boot.depth > 0.f ? (skis[1].sink - rightSink) / dt : 0.f;
    leftSink = skis[0].sink;
    rightSink = skis[1].sink;
    slip = 0.5f * (skis[0].slip + skis[1].slip);
    pitch = 0.5f * (skis[0].pitch + skis[1].pitch);
    // A counter-sweep with the old edge still engaged catches the uphill
    // edge. The lateral snow reaction tips the body until pressure eases.
    const float opposed = std::clamp(-legLean * sweepEffort * 2.f, 0.f, 1.f);
    const float oldEdge = 0.5f * (skis[0].edge + skis[1].edge);
    const float hold = std::clamp((std::abs(oldEdge) - 0.12f) / 0.30f, 0.f, 1.f);
    const float catchRoll = opposed * hold * std::atan2(path.across, Mass * NormalGravity);
    edgeCatch = Approach(edgeCatch, std::clamp(catchRoll, -0.64f, 0.64f), 7.f, dt);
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
    if (speed == 0.f && input.brake < 0.8f && skis[0].load + skis[1].load > 0.f)
    {
        // At rest there is no velocity direction. Restart along the local
        // gravity projection, even if the last traverse ended facing uphill.
        const float gx = DownhillGravity - 0.5f * NormalGravity * (snow[0].gradeX + snow[1].gradeX);
        const float gy = -0.5f * NormalGravity * (snow[0].gradeY + snow[1].gradeY);
        heading = std::clamp(std::atan2(gy, gx), -1.48f, 1.48f);
    }

    x += dt * speed * std::cos(heading);
    y += dt * speed * std::sin(heading);
    if (std::abs(y) > bounds.side)
    {
        hitBoundary = true;
        y = std::clamp(y, -bounds.side, bounds.side);
        speed *= std::cos(heading);
        heading = 0.f;
        for (int i = 0; i < 2; ++i)
        {
            auto& ski = skis[i];
            ski.yawRate = 0.f;
            // A wall removes lateral velocity, but held braking still
            // needs the wedge to produce shear along the boundary.
            ski.yaw = input.brake > 0.f ? (i == 0 ? 0.22f : -0.22f) * wedge : 0.f;
            ski.offsetX = 0.f;
            ski.offsetY = i == 0 ? -0.20f : 0.20f;
        }
    }
    if (x >= bounds.finish)
    {
        x = bounds.finish;
        speed = 0.f;
    }
    return contacts;
}
}
