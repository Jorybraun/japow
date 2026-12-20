#pragma once

namespace JapowSim
{
struct SkiMotion;

// Slope-local metres, +X downhill and +Y to the skier's right. The same
// landmark solve feeds the renderer and the standalone pose checks.
struct RigPoint
{
    double x, y, z;

    RigPoint operator+(RigPoint p) const { return {x + p.x, y + p.y, z + p.z}; }
    RigPoint operator-(RigPoint p) const { return {x - p.x, y - p.y, z - p.z}; }
    RigPoint operator*(double scale) const { return {x * scale, y * scale, z * scale}; }
    double dot(RigPoint p) const { return x * p.x + y * p.y + z * p.z; }
    double length() const;
};

struct SkiRigPose
{
    RigPoint hip, shoulders, head, tail;
    double pitch, yaw, roll; // jacket, radians
    double lookPitch, lookYaw, lookRoll;

    struct Side
    {
        RigPoint ankle, knee, socket;
        RigPoint shoulder, elbow, hand, tip;
    };
    Side sides[2];
};

struct SkiRigTiming
{
    SkiRigPose solve(const SkiMotion& motion, double leftHeight, double rightHeight, double dt,
                     const float* grabs = nullptr);

private:
    double crossover = 0.;
    double pressure = 0.;
    double counter = 0.;
    double absorption = 0.;
    double upperFlex = 0.;
    double chestYaw = 0.;
    double trail = 0.;
};
}
