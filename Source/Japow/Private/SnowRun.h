#pragma once

#include "SkiMotion.h"
#include "SnowField.h"

namespace JapowSim
{
// Shared fixed-tick path for the playable and the native replay.
constexpr float CrownFinish = 142.f;

struct SnowRun
{
    SkiMotion motion;
    bool moving = false;
    bool touchedFirst = false;
    bool touchedMiddle = false;
    bool touchedLast = false;
    int crossings = 0;
    int plants = 0;
    bool plantedThisStep = false;
    bool stampedThisStep[2]{};
    bool enteredTrack = false;

    void Begin(const SnowField& field, float startX = 4.f, float startY = 0.f);
    bool AtEnd() const { return motion.x >= bounds.finish; }
    void ToggleMovement(const SnowField& field);
    void Advance(float dt, const SkiInput& input, SnowField& field);

private:
    SkiBounds bounds;
    float distanceToStamp[2]{};
    bool wasTracked = false;
    bool armed = false;
    bool releasing = false;
    int lastPlant = -1;
    float initialSupport = 0.f;
    float plantAge = 0.f;
    float swingTime = 0.f;
    void AdvancePole(float dt, const SkiInput& input, SnowField& field);
};
}
