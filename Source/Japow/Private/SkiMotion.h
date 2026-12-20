#pragma once

namespace JapowSim
{
struct SkiContact
{
    float surface = 0.0f; // m above the plane. The caller places the boot at surface - sink.
    float depth = 0.0f;   // m of deformable snow along the slope normal
    float density = 0.0f; // bulk kg/m^3
    float water = 0.0f;   // liquid volume fraction
    float compaction = 0.0f;
};

struct SkiInput
{
    float steer = 0.0f; // [-1, 1], right positive
    float aft = 0.0f;   // [-1, 1], back positive
    float edge = 0.0f;  // [0, 1]
    float brake = 0.0f; // [0, 1]
};

struct SkiMotion
{
    float x = 4.0f;       // m downhill
    float y = 0.0f;       // m right
    float heading = 0.0f; // travel direction, rad right of downhill
    float speed = 0.0f;   // m/s
    float pitch = 0.0f;   // rad nose up
    float leftSink = 0.0f;
    float rightSink = 0.0f;
    float bank = 0.0f;    // rad right
    float slip = 0.0f;    // ski yaw minus heading, rad
    float leftSinkRate = 0.0f;
    float rightSinkRate = 0.0f;

    // Live dimensionless F5 scales. Step limits each to [0, 2].
    float planingLift = 1.0f;
    float sinkDamping = 1.0f;
    float lateralDrag = 1.0f;
    float turnRebound = 1.0f;
    float tipDiveThreshold = 1.0f;

    // One fixed 1/120 s tick. Both sinks are metres below the local surface.
    void Step(float dt, const SkiInput& input, const SkiContact& left, const SkiContact& right);
};
}
