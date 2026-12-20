#pragma once

#include "AirStyle.h"
#include "SnowRun.h"

#include <array>
#include <vector>

namespace JapowSim
{
// A take starts at skiing speed on Summit Ridge. The player and coach use
// separate snow, including their own stamps on the approach.
struct PowderSchool
{
    struct Frame
    {
        SkiMotion motion;
        AirStyle style;
    };

    static constexpr float StepSeconds = 1.f / 120.f;
    static constexpr int Lead = 64;
    static constexpr int Lip = 80;
    static constexpr int Grab = Lip + 31;
    static constexpr int Unwind = Grab + 21;
    static constexpr int Flex = 42;
    static constexpr int Release = Flex + 98; // median 0.82 s dual-trigger hold
    static constexpr int Pop = 188;

    bool jump = false;
    int tick = 0;
    std::array<bool, 4> passed{};
    std::vector<Frame> ghost;
    float error = 0.f;
    float extension = 0.f;

    int Finish() const { return jump ? 220 : 260; }
    bool Done() const { return tick >= Finish(); }
    float Rate() const { return jump && tick >= Lip - 10 && tick < Unwind + 12 ? 0.14f : 0.25f; }
    int Phase(int at) const;
    SkiInput Target(int at) const;
    int Miss() const;
    bool Prepare(bool safety, SnowField& practice, SnowRun& player, AirStyle& style);
    void Observe(const SkiInput& input, const AirStyleInput& hands, const SkiMotion& m, const AirStyle& style);

private:
    int loaded = 0, flexed = 0;
    float tucked = 2.f, peakLoad = 0.f;
    float previousFlex = 0.f;
    AirStyle previous;
    bool landed = false;
};
}
