// From the repo root, build with C++20 and PowderSchool, SnowRun, SkiMotion and SnowField.
#include "../Source/Japow/Private/PowderSchool.h"

#include <cstdlib>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iterator>

using namespace JapowSim;

void Require(bool condition)
{
    if (!condition)
    {
        std::fflush(stdout);
        std::abort();
    }
}

template<class Mountain>
void LoadGrid(Mountain& mountain)
{
    std::ifstream file("Content/Mountain/Hokkaido.bin", std::ios::binary);
    const std::vector<std::uint8_t> bytes(std::istreambuf_iterator<char>{file}, {});
    Require(!bytes.empty());
    if constexpr (requires { mountain.LoadBlenderGrid(bytes); })
    {
        const bool loaded = mountain.LoadBlenderGrid(bytes);
        Require(loaded);
    }
    else
    {
        std::vector<float> heights;
        for (std::size_t i = 0; i + 1 < bytes.size(); i += 2)
        {
            const int cm = bytes[i] + 256 * bytes[i + 1];
            heights.push_back((cm < 32768 ? cm : cm - 65536) * 0.01f);
        }
        const bool loaded = mountain.SetHeightmap(8, std::move(heights));
        Require(loaded);
    }
}

int main()
{
    HokkaidoMountain mountain;
    LoadGrid(mountain);
    SnowField practice(mountain);
    SnowRun player;
    AirStyle pose;
    PowderSchool school;
    enum Take { Follow, Keyboard, StayTall, StayTucked, HoldBoth, SkipGrab, HoldGrab, LeftHand };
    auto ride = [&](bool jump, Take take, int delay = 0)
    {
        const bool ready = school.Prepare(jump, practice, player, pose);
        Require(ready && !player.moving && school.tick == 0 && school.error == 0);
        Require(school.ghost.size() == std::size_t(school.Finish() + PowderSchool::Lead + 1));
        player.ToggleMovement(practice);
        float flight = 0, reach = 0;
        while (!school.Done())
        {
            const int t = school.tick;
            auto input = school.Target((std::max)(0, t - delay));
            AirStyleInput air{0.f, input.flex, input.edge};
            if (take == Keyboard)
            {
                input.SetTriggers(0.f, 0.f, !jump && input.edge > 0, input.flex > 0);
                air = {0.f, 0.f, jump && school.Phase(t - delay) == 2 ? 1.f : 0.f};
            }
            if (take == StayTall) input.flex = 0.f;
            if (take == StayTucked && t >= school.Release)
            {
                input = school.Target(school.Release - 1);
                air = {0.f, 1.f, 1.f};
            }
            if (take == HoldBoth)
            {
                input.SetTriggers(1.f, 1.f);
                air = {0.f, 1.f, 1.f};
            }
            if (take == SkipGrab && t >= school.Grab) air = {};
            if (take == HoldGrab && t >= school.Grab) air.rightGrab = 1.f;
            if (take == LeftHand && t >= school.Grab) std::swap(air.leftGrab, air.rightGrab);
            player.Advance(school.StepSeconds, input, practice);
            pose.Step(school.StepSeconds, player.motion, air);
            school.Observe(input, air, player.motion, pose);
            flight = (std::max)(flight, pose.airTime);
            reach = (std::max)({reach, pose.grab[0], pose.grab[1]});
        }
        std::printf("jump %d take %d delay %d miss %d error %.2f flight %.3f grab %.2f rise %.2f\n",
                    jump, take, delay, school.Miss(), school.error, flight, reach, school.extension);
        if (take == Follow) Require(school.error == 0.f);
        if (take == HoldBoth) Require(reach == 0.f);
        if (jump && school.Miss() < 0) Require(flight > 0.25f && reach > 0.75f && !pose.airborne);
        return school.Miss();
    };
    Require(ride(false, Follow) == -1);
    Require(ride(false, StayTall) == 1);
    Require(ride(false, StayTucked) == 2);
    Require(ride(false, Keyboard, 10) == -1);
    Require(ride(true, Follow) == -1);
    Require(ride(true, HoldBoth) == 1);
    Require(ride(true, SkipGrab) == 2);
    Require(ride(true, HoldGrab) == 3);
    Require(ride(true, LeftHand) == -1);
    Require(ride(true, Keyboard, 4) == -1);
    Require(ride(false, Follow) == -1);
}
