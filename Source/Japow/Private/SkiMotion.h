#pragma once

namespace JapowSim
{
struct SkiContact
{
    float surface = 0.0f; // metres normal to the nominal slope
    float depth = 0.0f;
    float density = 0.0f;
    float water = 0.0f;
    float compaction = 0.0f;
    unsigned region = 0; // optional terrain flags returned on loaded contact
};

constexpr float ContactArm = 0.72f;
constexpr float CourseEnd = 398.f;

struct SkiBounds
{
    float finish = CourseEnd;
    float side = 14.f;
};

struct SkiProfile
{
    SkiContact tip, boot, tail;
    float gradeX = 0.f; // undisturbed surface derivatives in course coordinates
    float gradeY = 0.f;
};

struct SkiInput
{
    float steer = 0.f; // right positive
    float aft = 0.f;
    float edge = 0.f;
    float brake = 0.f;
    float sweep = 0.f; // signed tail sweep
    float flex = 0.f; // both legs, 0 standing to 1 tucked
    float pressure = 0.f; // right stick, positive toward tails

    void SetTriggers(float left, float right, bool fullEdge = false, bool fullFlex = false);
};

// Positions in metres, angles in radians, forces in N. Index 0 is the left leg.
struct SkiBlade
{
    float yaw = 0.f;
    float yawRate = 0.f;
    float pitch = 0.f;
    float pitchRate = 0.f;
    float edge = 0.f;
    float slip = 0.f; // ski direction minus local velocity direction
    float offsetX = 0.f;
    float offsetY = 0.f;
    float height = 0.f;
    float verticalSpeed = 0.f;
    float load = 0.f;
    float grip = 0.f;
    float lateral = 0.f;
    float drag = 0.f;
    float tipClearance = 0.f; // signed clearance at the front contact strip
    float sink = 0.f;
    float tipLoad = 0.f;
    float tailLoad = 0.f;
    float tailSink = 0.f;
    float compression = 0.f; // preload from weighted tails or a flexed, loaded edge
    float legForce = 0.f;
    bool bracedLanding = false;
};

struct PolePlant
{
    int side = -1;
    float reach = 0.f;
    float x = 0.f, y = 0.f, z = 0.f;
    bool planted = false;
    float support = 0.f;
};

struct SkiMotion
{
    float x = 4.f;
    float y = 0.f;
    float heading = 0.f; // direction of COM velocity, independent of ski yaw
    float speed = 0.f;
    bool hitBoundary = false;
    float pitch = 0.f;
    float leftSink = 0.f;
    float rightSink = 0.f;
    float bank = 0.f;
    float slip = 0.f;
    float leftSinkRate = 0.f;
    float rightSinkRate = 0.f;

    SkiBlade skis[2];
    PolePlant pole;
    float hipHeight = 0.76f;
    float hipSpeed = 0.f;
    float legLean = 0.f; // roll requested at the boots
    float lean = 0.f; // hip inclination under lateral snow reaction
    float trim = 0.f;
    float torsoYaw = 0.f;
    float torsoRate = 0.f;
    float edgeEffort = 0.f;
    float heldSteer = 0.f; // sustained steering on the current side, 0..1
    float carve = 0.f; // committed edge, 0..1
    float hipSetback = 0.f; // displacement behind the binding, m
    float wedge = 0.f; // deliberate braking stance
    float skid = 0.f; // measured tail shear, 0..1
    float edgeCatch = 0.f; // roll induced by catching the uphill edge, rad
    float sweepEffort = 0.f;
    float flexion = 0.f;
    float extensionEffort = 0.f; // active opening of the legs, 0..1
    float release = 0.f;
    float steeringWork = 0.f; // net internal yaw work, J
    float legWork = 0.f; // net work from both legs, J
    float snowLoss = 0.f; // tangential dissipation, J

    float planingLift = 1.f;
    float sinkDamping = 1.f;
    float lateralDrag = 1.f;
    float turnRebound = 1.f;
    float tipDiveThreshold = 1.f;

    SkiMotion();
    void Step(float dt, const SkiInput& input, const SkiContact& left, const SkiContact& right);
    unsigned StepProfiles(float dt, const SkiInput& input, const SkiProfile (&snow)[2], SkiBounds bounds = {});
};
}
