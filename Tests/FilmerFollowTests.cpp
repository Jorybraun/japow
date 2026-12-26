// Compile as C++20 with SkiMotion.cpp, SnowField.cpp and SnowRun.cpp. Run from the repo root.
#include "../Source/Japow/Private/FilmerFollow.h"
#include "../Source/Japow/Private/SnowRun.h"

#include "TestMountain.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>

namespace
{
using namespace JapowSim;
using Point = FilmerShot::Point;
constexpr float Radians = std::numbers::pi_v<float> / 180.f;

void Require(bool condition, const char* message)
{
    if (!condition)
    {
        std::fprintf(stderr, "Filmer failure: %s\n", message);
        std::exit(EXIT_FAILURE);
    }
}

// Mirror the course rotation, horizon-level look-at, bank roll and horizontal
// FOV of ASnowSkier. Screen coordinates run from -1 to +1, up positive.
Point Project(const FilmerShot& shot, Point p)
{
    const auto world = [&](Point a)
    {
        const float dx = a.x - shot.eye.x;
        const float dz = a.z - shot.eye.z;
        const float c = std::cos(24.f * Radians), s = std::sin(24.f * Radians);
        return Point{dx * c + dz * s, a.y - shot.eye.y, dz * c - dx * s};
    };
    const Point aim = world(shot.target);
    const Point v = world(p);
    const float yaw = std::atan2(aim.y, aim.x);
    const float pitch = std::atan2(aim.z, std::hypot(aim.x, aim.y));
    const float roll = shot.rollDegrees * Radians;
    const float along = v.x * std::cos(yaw) + v.y * std::sin(yaw);
    const float right = v.y * std::cos(yaw) - v.x * std::sin(yaw);
    const float up = v.z * std::cos(pitch) - along * std::sin(pitch);
    const float depth = along * std::cos(pitch) + v.z * std::sin(pitch);
    const float width = depth * std::tan(0.5f * shot.fovDegrees * Radians);
    return {(right * std::cos(roll) - up * std::sin(roll)) / width,
            (right * std::sin(roll) + up * std::cos(roll)) * (16.f / 9.f) / width, depth};
}

void CheckVisible(const FilmerShot& shot, Point point)
{
    const Point screen = Project(shot, point);
    Require(screen.z > 0.f && std::abs(screen.x) < 0.95f && std::abs(screen.y) < 0.95f,
            "subject outside safe frame");
}

float Clearance(const SnowField& snow, Point eye, Point subject)
{
    float minimum = 100.f;
    for (int i = 1; i <= 192; ++i)
    {
        const float t = i / 192.f;
        const float ground = snow.Sample(std::lerp(subject.x, eye.x, t), std::lerp(subject.y, eye.y, t)).surface;
        minimum = (std::min)(minimum, std::lerp(subject.z, eye.z, t) - ground);
    }
    return minimum;
}

void CheckTurn(const SnowField& snow, int fps, float rate)
{
    SkiMotion m;
    m.x = 1024.f;
    m.y = 1024.f;
    m.speed = 16.f;
    FilmerFollow camera;
    FilmerShot shot{};
    // End a constant-rate arc facing downhill. The skis point the other way.
    for (int i = 0; i <= fps; ++i)
    {
        m.heading = rate * (float(i) / fps - 1.f);
        m.skis[0].yaw = m.skis[1].yaw = -rate;
        m.x += m.speed * std::cos(m.heading) / fps;
        m.y += m.speed * std::sin(m.heading) / fps;
        shot = camera.Update(m, snow, 1.f / fps);
    }
    const Point rider{m.x, m.y, m.hipHeight};
    const Point next{m.x + m.speed * std::sin(rate) / rate,
                     m.y + m.speed * (1.f - std::cos(rate)) / rate, 0.35f};
    const Point a = Project(shot, rider), b = Project(shot, next);
    Require(std::abs(shot.eye.y - m.y - 1.25f) < 0.65f, "boom lag exceeded 0.12 seconds");
    Require(a.y < -0.25f && b.y > 0.f, "insufficient downhill space");
    Require(std::abs(0.42f * a.x + 0.58f * b.x) < 0.02f &&
            std::abs(0.42f * a.y + 0.58f * b.y) < 0.02f, "view missed the one-second arc");
    const auto retry = camera.Update(m, snow, 0.f);
    const auto fresh = FilmerFollow{}.Update(m, snow, 0.f);
    Require(retry.eye.y == fresh.eye.y && retry.eye.z == fresh.eye.z &&
            retry.target.y == fresh.target.y, "retry retained camera motion");
}

void CheckRidge()
{
    // Flat reach outside the procedural relief, then a steep 4 m crest.
    HokkaidoMountain mountain;
    constexpr int side = 4096 / 4 + 1;
    std::vector<float> grid(side * side);
    std::fill_n(grid.begin() + (2048 / 4) * side, side, 4.f);
    Require(mountain.SetHeightmap(4, std::move(grid)), "ridge import");
    SnowField snow{std::move(mountain)};
    for (int fps : {30, 60, 120})
    {
        CheckTurn(snow, fps, 0.6f);
        CheckTurn(snow, fps, -0.6f);
    }
    SkiMotion m;
    m.x = 2036.f;
    m.y = 1024.f;
    m.speed = 20.f;
    FilmerFollow camera;
    const auto approach = camera.Update(m, snow, 0.f);
    Require(m.x - approach.eye.x > 9.f && approach.eye.z - m.hipHeight > 4.9f,
            "mountain camera stayed close");
    const Point lip{2048.f, m.y, 4.25f};
    CheckVisible(approach, lip);
    CheckVisible(approach, {m.x, m.y, 0.f});
    Require(Clearance(snow, approach.eye, lip) > 0.1f, "hidden lip");
    auto reference = m;
    reference.x -= 100.f;
    const auto flat = FilmerFollow{}.Update(reference, snow, 0.f);
    Require(Project(approach, {m.x, m.y, m.hipHeight}).y <
            Project(flat, {reference.x, m.y, m.hipHeight}).y - 0.05f, "camera ignored incoming lip");
    m.x = 2052.f;
    const auto drop = camera.Update(m, snow, 1.f / 60.f);
    Require(drop.eye.z > approach.eye.z + 1.f, "eye failed to rise");
    Require(Clearance(snow, drop.eye, {m.x, m.y, m.hipHeight + 0.25f}) > 0.15f,
            "crest occluded rider");
    CheckVisible(drop, {m.x, m.y, 0.f});
    m.x += 12.f;
    const auto release = camera.Update(m, snow, 1.f / 60.f);
    Require(release.eye.z < drop.eye.z && release.eye.z > drop.eye.z - 0.5f, "snapped off ridge");
    const auto retry = camera.Update(m, snow, 0.f);
    Require(retry.eye.z == approach.eye.z, "retry retained ridge lift");
    Require(snow.EditedTileCount() == 0, "camera modified snow");
}

void CheckOrbit(const SnowField& snow, int fps, bool right)
{
    SkiMotion m;
    m.x = 1024.f;
    m.y = 1024.f;
    m.speed = 18.f;
    FilmerFollow camera;
    const float dt = 1.f / fps;
    const auto follow = camera.Update(m, snow, 0.f);
    const FilmerFollow::Look button{!right, right};
    auto shot = follow;
    for (int i = 0; i < fps * 2; ++i)
    {
        shot = camera.Update(m, snow, dt, button);
        CheckVisible(shot, {m.x, m.y, 0.f});
        CheckVisible(shot, {m.x, m.y, m.hipHeight + 0.85f});
        if (i == fps - 1)
        {
            Require((m.y - shot.eye.y) * (right ? 1.f : -1.f) > 7.f, "wrong orbit direction");
        }
    }
    Require(shot.eye.x > m.x + 7.f, "cannot look back uphill");

    SkiMotion edge = m;
    edge.y = (right ? -1.f : 1.f) * (snow.HalfWidth() - 1);
    FilmerFollow boundary;
    boundary.Update(edge, snow, 0.f);
    for (int i = 0; i < 2 * fps; ++i)
    {
        const auto view = boundary.Update(edge, snow, dt, button);
        const float dx = (view.target.x - view.eye.x) * std::cos(24.f * Radians)
                       + (view.target.z - view.eye.z) * std::sin(24.f * Radians);
        Require(std::hypot(dx, view.target.y - view.eye.y) > 2.f, "orbit crossed vertical at boundary");
    }
    Require(camera.Update(m, snow, 0.5f).eye.x == shot.eye.x, "lost released angle");
    for (int i = 0; i < 4 * fps; ++i)
    {
        shot = camera.Update(m, snow, dt);
    }
    Require(shot.eye.x == follow.eye.x, "orbit failed to return");
    camera.Update(m, snow, dt, button);
    Require(camera.Update(m, snow, dt, {true, true}).eye.y == follow.eye.y, "reset failed");
    Require(camera.Update(m, snow, dt, button).eye.y == follow.eye.y, "staggered release moved camera");
}

void CheckRun(SnowField& snow, float x, float y, bool steer = true)
{
    SnowRun run;
    run.Begin(snow, x, y);
    run.ToggleMovement(snow);
    FilmerFollow camera;
    float clearance = 100.f;
    for (int frame = 0; frame < 600 && run.moving; ++frame)
    {
        const auto& m = run.motion;
        const auto shot = camera.Update(m, snow, 1.f / 30.f);
        CheckVisible(shot, {m.x, m.y, m.hipHeight + 0.85f});
        for (const auto& ski : m.skis)
        {
            CheckVisible(shot, {m.x + ski.offsetX, m.y + ski.offsetY, ski.height});
        }
        const float chest = (std::max)(m.hipHeight, snow.Sample(m.x, m.y).surface + 0.1f) + 0.25f;
        clearance = (std::min)(clearance, Clearance(snow, shot.eye, {m.x, m.y, chest}));
        SkiInput input;
        input.flex = steer ? 1.f : 0.f;
        input.steer = steer ? 0.55f * std::sin(frame * 0.06f) : 0.f;
        for (int i = 0; i < 4 && run.moving; ++i)
        {
            run.Advance(1.f / 120.f, input, snow);
        }
    }
    std::printf("Drop %.0f, %.0f: minimum rider sightline clearance %.3f m\n", x, y, clearance);
    Require(clearance > 0.15f && run.motion.x > x + 40.f, "blocked or stalled run");
}
}

int main()
{
    CheckRidge();
    HokkaidoMountain level;
    Require(level.SetHeightmap(4096, {0.f, 0.f, 0.f, 0.f}), "flat orbit grid");
    SnowField flat{std::move(level)};
    for (int fps : {30, 60, 120})
    {
        CheckOrbit(flat, fps, false);
        CheckOrbit(flat, fps, true);
    }
    SnowField crowns{true};
    CheckRun(crowns, 4.f, 0.f);
    HokkaidoMountain mountain;
    Require(LoadGrid(mountain), "Blender terrain load");
    SnowField snow{std::move(mountain)};
    CheckRun(snow, 4.f, 0.f);
    CheckRun(snow, 268.f, -160.f);
    CheckRun(snow, 345.f, 360.f);
    snow.Reset(false);
    CheckRun(snow, 345.f, 360.f, false);
    CheckRun(snow, 1428.f, -30.f);
    CheckRun(snow, 2888.f, -1080.f);
}
