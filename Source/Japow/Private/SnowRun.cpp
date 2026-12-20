#include "SnowRun.h"

#include <algorithm>
#include <cmath>

namespace JapowSim
{
namespace
{
SkiProfile Profile(const SnowField& field, const SkiMotion& motion, const SkiBlade& ski)
{
    const float x = motion.x + ski.offsetX;
    const float y = motion.y + ski.offsetY;
    const float dx = ContactArm * std::cos(ski.yaw);
    const float dy = ContactArm * std::sin(ski.yaw);
    auto sample = [&](float a, float b)
    {
        const auto s = field.Sample(a, b);
        return SkiContact{s.surface, s.depth, s.density, s.water, s.compaction};
    };
    // A rut changes support locally. Use the original grade for the background slope.
    const float gradeX = field.Undisturbed(x + 0.5f, y).surface - field.Undisturbed(x - 0.5f, y).surface;
    const float gradeY = field.Undisturbed(x, y + 0.5f).surface - field.Undisturbed(x, y - 0.5f).surface;
    return {sample(x + dx, y + dy), sample(x, y), sample(x - dx, y - dy), gradeX, gradeY};
}
}

void SnowRun::Begin(const SnowField& field)
{
    // Keep the player's tuning when returning to the same snow.
    SnowRun fresh;
    fresh.motion.planingLift = motion.planingLift;
    fresh.motion.sinkDamping = motion.sinkDamping;
    fresh.motion.lateralDrag = motion.lateralDrag;
    fresh.motion.turnRebound = motion.turnRebound;
    fresh.motion.tipDiveThreshold = motion.tipDiveThreshold;
    *this = fresh;
    for (auto& ski : motion.skis)
    {
        ski.height = field.Sample(motion.x, motion.y + ski.offsetY).surface;
    }
    motion.hipHeight += 0.5f * (motion.skis[0].height + motion.skis[1].height);
}

void SnowRun::ToggleMovement(const SnowField& field)
{
    if (AtEnd())
    {
        Begin(field);
    }
    moving = !moving;
}

void SnowRun::AdvancePole(float dt, const SkiInput& input, SnowField& field)
{
    auto& pole = motion.pole;
    plantedThisStep = false;
    pole.support = 0.f;
    // Returning upright ends the previous carve, even during pole recovery.
    // Feathering the trigger while still leaning must not rearm this hand.
    const int outside = motion.lean > 0.f ? 0 : 1;
    if (std::abs(motion.lean) <= 0.12f || lastPlant != outside)
    {
        lastPlant = -1;
    }
    const float fx = std::cos(motion.heading);
    const float fy = std::sin(motion.heading);
    const float travel = motion.speed * dt;
    if (pole.planted)
    {
        plantAge += dt;
        const float dx = pole.x - motion.x;
        const float dy = pole.y - motion.y;
        const float behind = -(dx * fx + dy * fy);
        // Keep the tip anchored only within arm and pole reach.
        if (plantAge < 0.14f && behind < 0.58f && motion.speed > 1.f)
        {
            pole.support = initialSupport * (1.f - plantAge / 0.14f);
            return;
        }
        pole.planted = false;
    }
    if (pole.side >= 0 && !armed)
    {
        pole.reach = (std::max)(0.f, pole.reach - 7.f * dt);
        pole.x += travel * fx;
        pole.y += travel * fy;
        pole.z += 1.8f * dt;
        if (pole.reach == 0.f)
        {
            pole.side = -1;
        }
        return;
    }
    // Prepare the outside hand during the arc. A falling edge effort or a
    // reversal starts contact while the old edges are still engaged.
    if (pole.side < 0 && lastPlant != outside && std::abs(motion.lean) > 0.23f && motion.speed > 2.f)
    {
        pole.side = outside;
        armed = true;
        swingTime = 0.f;
    }
    if (!armed)
    {
        return;
    }
    const float direction = pole.side == 0 ? 1.f : -1.f;
    const float side = -direction * 0.69f;
    swingTime += dt;
    pole.reach = (std::min)(0.92f, swingTime * 4.5f);
    pole.x = motion.x + 0.53f * fx - side * fy;
    pole.y = motion.y + 0.53f * fy + side * fx;
    const auto snow = field.Sample(pole.x, pole.y);
    pole.z = snow.surface + 0.11f;
    const float edge = 0.5f * (motion.skis[0].edge + motion.skis[1].edge) * direction;
    if (edge <= 0.f || motion.speed < 1.f)
    {
        armed = false;
        return;
    }
    const bool feather = motion.edgeEffort > 0.32f && input.edge < 0.24f;
    if (pole.reach >= 0.90f && (input.steer * direction < 0.22f || feather))
    {
        armed = false;
        if (snow.depth < 0.06f || std::abs(pole.y) > 15.f ||
            motion.skis[pole.side].load <= 0.f || motion.hipHeight - snow.surface > 0.93f)
        {
            return;
        }
        const float depth = (std::min)(snow.depth, 0.135f);
        field.Puncture(pole.x, pole.y, depth);
        pole.z = snow.surface - depth;
        pole.reach = 1.f;
        pole.planted = true;
        // Store compression at contact. Resampling the punctured mesh would
        // make the support impulse depend on the tip's position in a grid cell.
        initialSupport = 46.f * depth / 0.135f;
        pole.support = initialSupport;
        plantedThisStep = true;
        plantAge = 0.f;
        lastPlant = pole.side;
        ++plants;
    }
}

void SnowRun::Advance(float dt, const SkiInput& input, SnowField& field)
{
    const SkiProfile snow[] = {Profile(field, motion, motion.skis[0]), Profile(field, motion, motion.skis[1])};
    const bool tracked = snow[0].tip.compaction > 0.02f || snow[1].tip.compaction > 0.02f;
    enteredTrack = tracked && !wasTracked;
    crossings += enteredTrack ? 1 : 0;
    wasTracked = tracked;
    const SkiMotion previous = motion;
    AdvancePole(dt, input, field);
    motion.StepProfiles(dt, input, snow);
    if (AtEnd())
    {
        moving = false;
    }
    for (int side = 0; side < 2; ++side)
    {
        const auto& ski = motion.skis[side];
        stampedThisStep[side] = false;
        const float x = previous.x + previous.skis[side].offsetX;
        const float y = previous.y + previous.skis[side].offsetY;
        // Only sweep actual travel into a wall. The reset of the stance is
        // instantaneous and must not carve a diagonal between boot poses.
        const float dx = motion.hitBoundary ? motion.x - previous.x : motion.x + ski.offsetX - x;
        const float dy = motion.hitBoundary ? motion.y - previous.y : motion.y + ski.offsetY - y;
        const float distance = std::hypot(dx, dy);
        if (distance <= 0.f)
        {
            continue;
        }
        float& next = distanceToStamp[side];
        while (next <= distance)
        {
            if (ski.sink > 0.f)
            {
                const float yaw = motion.hitBoundary ? previous.skis[side].yaw : ski.yaw;
                field.Stamp(x + dx * next / distance, y + dy * next / distance, yaw, ski.sink);
                stampedThisStep[side] = true;
            }
            next += 0.04f;
        }
        next -= distance;
    }
}
}
