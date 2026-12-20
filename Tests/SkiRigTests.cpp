// c++ -std=c++20 Tests/SkiRigTests.cpp Source/Japow/Private/SkiMotion.cpp Source/Japow/Private/SkiRigPose.cpp -o SkiRigTests
#include "../Source/Japow/Private/SkiMotion.h"
#include "../Source/Japow/Private/SkiRigPose.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace
{
using namespace JapowSim;
constexpr float Tick = 1.f / 120.f;

void Require(bool condition, const char* message)
{
    if (!condition)
    {
        std::puts(message);
        std::exit(EXIT_FAILURE);
    }
}

bool Near(double value, double expected)
{
    return std::abs(value - expected) < 1.e-5;
}

double Span(const SkiRigPose::Side& side)
{
    return (side.socket - side.ankle).length();
}

void CheckLinks(const SkiRigPose& pose)
{
    for (const auto& side : pose.sides)
    {
        Require(Near((side.knee - side.ankle).length(), 0.425)
                && Near((side.socket - side.knee).length(), 0.425), "Leg length changed");
        Require(Near((side.elbow - side.shoulder).length(), 0.33)
                && Near((side.hand - side.elbow).length(), 0.33), "Arm length changed");
        Require(Near((side.tip - side.hand).length(), 1.14), "Pole length changed");
    }
}

SkiRigPose CheckTurn(int direction)
{
    SkiRigTiming timing;
    SkiMotion motion;
    motion.speed = 10.f;
    const int outside = direction < 0 ? 1 : 0;
    const int inside = 1 - outside;
    const auto neutral = timing.solve(motion, 0., 0., Tick);
    motion.pole = {outside, 0.18f, motion.x + 0.56f, -direction * 0.69f, 0.18f};
    const auto lead = timing.solve(motion, 0., 0., Tick);
    Require(lead.sides[outside].hand.x > neutral.sides[outside].hand.x + 0.06
            && lead.sides[outside].tip.x > neutral.sides[outside].tip.x
            && Near(lead.hip.y, 0.), "Outside wrist and basket must lead the hips");
    motion.pole.reach = 0.36f;
    const SkiContact snow{0.f, 1.2f, 40.f};
    SkiRigPose arc{};
    for (int i = 0; i < 55; ++i)
    {
        motion.Step(Tick, {float(direction), 0.f, 1.f}, snow, snow);
        motion.pole.x = motion.x + 0.56f;
        motion.pole.y = motion.y - direction * 0.69f;
        arc = timing.solve(motion, motion.skis[0].height, motion.skis[1].height, Tick);
        CheckLinks(arc);
    }
    const double stance = 0.5 * (motion.skis[0].yaw + motion.skis[1].yaw);
    const RigPoint across{-std::sin(stance), std::cos(stance), 0.};
    const RigPoint forward{across.y, -across.x, 0.};
    const auto& longLeg = arc.sides[outside];
    Require(arc.hip.dot(across) * direction > 0.20 && arc.roll * direction < -0.10
            && std::abs(arc.yaw) < std::abs(stance), "Hip crossover or chest counterbalance lost");
    Require(Span(longLeg) > Span(neutral.sides[outside]) + 0.08
            && Span(arc.sides[inside]) < Span(neutral.sides[inside]) - 0.05
            && (longLeg.knee - longLeg.ankle).dot(forward) > 0., "Leg separation or ankle flex lost");

    motion.pole.reach = 1.f;
    motion.pole.planted = true;
    motion.pole.z = -0.085f;
    for (int i = 0; i < 6; ++i)
    {
        motion.x += 0.08f;
        const auto planted = timing.solve(motion, motion.skis[0].height, motion.skis[1].height, Tick);
        const auto tip = planted.sides[outside].tip;
        Require(Near(tip.x + motion.x, motion.pole.x) && Near(tip.y + motion.y, motion.pole.y)
                && Near(tip.z, motion.pole.z), "Pole drifted across the snow");
        CheckLinks(planted);
    }

    motion.pole = {};
    SkiRigPose reversed{};
    for (int i = 0; i < 45; ++i)
    {
        motion.Step(Tick, {-float(direction), 0.f, 1.f}, snow, snow);
        reversed = timing.solve(motion, motion.skis[0].height, motion.skis[1].height, Tick);
        CheckLinks(reversed);
    }
    Require(reversed.hip.y * direction < -0.12 && Span(reversed.sides[inside]) > Span(reversed.sides[outside]),
            "Crossover did not swap the long leg");
    const auto reset = timing.solve({}, 0., 0., Tick);
    Require(Near(reset.roll, 0.) && Near(reset.yaw, 0.) && Near(reset.hip.y, 0.)
            && Near(reset.tail.y, 0.), "Old turn leaked into restart");
    return arc;
}

void CheckLanding()
{
    SkiRigTiming timing;
    SkiMotion m;
    m.speed = 12.f;
    m.hipSpeed = -3.f;
    m.skis[0].height = 2.f;
    m.skis[1].height = 2.12f;
    m.hipHeight += 2.06f;
    m.skis[1].edge = 0.34f;
    const auto flight = timing.solve(m, 0., 0.12, Tick);
    Require(Near(flight.sides[0].ankle.z, 0.13)
            && Near(flight.sides[1].ankle.z, 0.12 + 0.13 * std::cos(0.34)), "Lost independent boot frames");
    m.skis[0].load = m.skis[1].load = 1300.f;
    const auto contact = timing.solve(m, 0., 0.12, Tick);
    Require(contact.hip.z < flight.hip.z - 0.01 && Span(contact.sides[1]) < Span(flight.sides[1]),
            "Legs missed impact");
    CheckLinks(contact);
    m.hipSpeed = 0.f;
    m.skis[0].load = m.skis[1].load = 350.f;
    auto settle = contact;
    for (int i = 0; i < 10; ++i)
    {
        settle = timing.solve(m, 0., 0.12, Tick);
    }
    Require(settle.hip.z > contact.hip.z && settle.pitch < contact.pitch - 0.01,
            "Chest should still be settling as the legs rebound");
    for (int i = 0; i < 180; ++i)
    {
        settle = timing.solve(m, 0., 0.12, Tick);
    }
    Require(Near(settle.pitch, flight.pitch) && Near(settle.hip.z, flight.hip.z), "Impact did not decay");
}
}

int main()
{
    SkiMotion tucked;
    tucked.hipHeight = 0.45f;
    const auto centred = SkiRigTiming{}.solve(tucked, 0., 0., Tick);
    tucked.trim = 1.f;
    const auto aft = SkiRigTiming{}.solve(tucked, 0., 0., Tick);
    Require(aft.hip.x < centred.hip.x - 0.10, "Aft trim moved tucked hips toward the tips");
    const auto left = CheckTurn(-1);
    const auto right = CheckTurn(1);
    Require(Near(left.hip.y, -right.hip.y) && Near(left.sides[1].hand.x, right.sides[0].hand.x)
            && Near(left.sides[1].knee.y, -right.sides[0].knee.y), "Turns do not mirror");
    CheckLanding();
    std::puts("SkiRig tests passed");
}
