// g++ -std=c++20 -O2 Tests/CarveTrace.cpp Source/Japow/Private/SkiMotion.cpp -o CarveTrace
// ./CarveTrace > turns.csv   (turn summaries and failures go to stderr)
#include "../Source/Japow/Private/SkiMotion.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <numbers>
#include <vector>

namespace
{
using namespace JapowSim;
constexpr float Tick = 1.f / 120.f;
constexpr SkiContact Powder{0.f, 1.2f, 40.f};
constexpr int RunIn = 360;
constexpr int HalfTurn = 150;
constexpr int End = RunIn + 4 * HalfTurn;
constexpr int Span = 3; // 25 ms each side to reduce float position noise

void Require(bool ok, const char* message, int tick = 0)
{
    if (!ok)
    {
        std::fprintf(stderr, "CarveTrace tick %d: %s\n", tick, message);
        std::exit(EXIT_FAILURE);
    }
}

struct Point { double x, y; };

// Central differences for (vx*ay - vy*ax) / speed^3. Equal sample intervals cancel.
double Curvature(Point a, Point b, Point c)
{
    const double vx = (c.x - a.x) * 0.5, vy = (c.y - a.y) * 0.5;
    const double ax = c.x - 2 * b.x + a.x, ay = c.y - 2 * b.y + a.y;
    const double distance = std::hypot(vx, vy);
    Require(distance > 0., "stationary curvature sample");
    return (vx * ay - vy * ax) / (distance * distance * distance);
}

void CheckCurvature()
{
    auto circle = [](double angle)
    {
        return Point{10. * std::sin(angle), 10. * (1. - std::cos(angle))};
    };
    const double coarse = Curvature(circle(-0.1), {}, circle(0.1));
    const double fine = Curvature(circle(-0.01), {}, circle(0.01));
    Require(std::abs(fine - 0.1) < 1e-5 && std::abs(fine - 0.1) < std::abs(coarse - 0.1)
            && std::abs(Curvature(circle(0.01), {}, circle(-0.01)) + fine) < 1e-9,
            "signed circle curvature or convergence");
}

// Project the USkiRig::Pose hip offset onto the rightward binding axis.
double HipAcross(const SkiMotion& m)
{
    const double angle = 0.5 * (m.skis[0].yaw + m.skis[1].yaw) - m.heading;
    const double across = 0.41 * std::sin(m.lean) + 0.22 * m.edgeCatch;
    const double back = 0.15 + m.hipSetback + 0.11 * std::fmin(m.trim, 0.f);
    return across * std::cos(angle) + back * std::sin(angle);
}

float Steer(int tick)
{
    if (tick <= RunIn) return 0.f;
    return 0.85f * std::sin(std::numbers::pi_v<float> * (tick - RunIn) / HalfTurn);
}

std::vector<SkiMotion> Ride(float edge)
{
    std::vector<SkiMotion> samples(End + Span + 1);
    SkiMotion mirror;
    samples[0].speed = mirror.speed = 1.f;
    for (int t = 1; t <= End + Span; ++t)
    {
        auto& m = samples[t];
        m = samples[t - 1];
        m.Step(Tick, {Steer(t), 0.f, edge}, Powder, Powder);
        mirror.Step(Tick, {-Steer(t), 0.f, edge}, Powder, Powder);
        Require(!m.hitBoundary && !mirror.hitBoundary && m.x > samples[t - 1].x && m.speed > 0.f,
                "lost downhill progress or touched wall", t);
        Require(std::abs(m.x - mirror.x) < 1e-3f && std::abs(m.y + mirror.y) < 1e-3f
                && std::abs(m.speed - mirror.speed) < 1e-4f && std::abs(m.heading + mirror.heading) < 1e-4f
                && std::abs(m.bank + mirror.bank) < 1e-4f && std::abs(HipAcross(m) + HipAcross(mirror)) < 1e-4,
                "asymmetric path or pose", t);
        for (int i = 0; i < 2; ++i)
        {
            const auto& ski = m.skis[i];
            const auto& other = mirror.skis[1 - i];
            Require(std::abs(ski.slip + other.slip) < 1e-4f && std::abs(ski.edge + other.edge) < 1e-4f
                    && std::abs(ski.sink - other.sink) < 1e-4f && std::abs(ski.load - other.load) < 0.1f
                    && ski.load >= 0.f, "invalid or asymmetric ski response", t);
            if (t <= RunIn)
            {
                Require(std::abs(ski.slip) < 1e-5f, "straight-line slip", t);
            }
        }
    }
    return samples;
}

void Trace(float edge)
{
    const auto samples = Ride(edge);
    auto point = [&](int t) { return Point{samples[t].x, samples[t].y}; };
    auto rate = [&](int t) { return (samples[t].heading - samples[t - 1].heading) / Tick; };
    for (int start = RunIn; start < End; start += HalfTurn)
    {
        const int peak = start + HalfTurn / 2;
        const int direction = Steer(peak) > 0.f ? 1 : -1;
        // Gravity can turn the path before steer crosses zero. Search from the previous peak.
        int entry = start - HalfTurn / 2;
        while (entry <= peak && direction * rate(entry) < 0.20f) ++entry;
        Require(entry <= peak, "missing turn response", start);
        double loadDelta = 0.;
        for (int t = start + 1; t <= start + HalfTurn; ++t)
        {
            const auto& m = samples[t];
            const auto& left = m.skis[0];
            const auto& right = m.skis[1];
            const double k = Curvature(point(t - Span), point(t), point(t + Span));
            loadDelta += direction * (left.load - right.load);
            Require(std::isfinite(k) && std::isfinite(m.release) && std::isfinite(m.hipHeight)
                    && std::isfinite(left.height) && std::isfinite(right.height),
                    "non-finite measurement", t);
            if (t == peak)
            {
                Require(direction * k > 0. && direction * HipAcross(m) > 0.
                        && direction * left.edge > 0.f && direction * right.edge > 0.f,
                        "path, hip or edges failed to change sides", t);
            }
            std::printf("%.0f,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.7f,%.6f,%.6f,%.6f,"
                        "%.6f,%.6f,%.3f,%.3f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f\n",
                        edge, t, t * Tick, Steer(t), m.x, m.y, m.speed, m.heading, rate(t), k,
                        HipAcross(m), m.hipHeight, m.release, left.edge, right.edge,
                        left.load, right.load, left.slip, right.slip, left.sink, right.sink,
                        m.hipHeight - left.height, m.hipHeight - right.height);
        }
        Require(loadDelta > 0., "missing outside load bias", start);
        std::fprintf(stderr, "edge %.0f tick %d %s: lag to 0.20 rad/s %+.1f ms, mean outside minus inside %.1f N\n",
                     edge, start, direction > 0 ? "right" : "left", (entry - start) * Tick * 1000., loadDelta / HalfTurn);
    }
}
}

int main()
{
    CheckCurvature();
    std::puts("edge_input,tick,time_s,steer,x_m,y_m,speed_m_s,heading_rad,turn_rad_s,curvature_per_m,"
              "hip_across_proxy_m,hip_height_m,release,left_edge_rad,right_edge_rad,left_load_N,right_load_N,"
              "left_slip_rad,right_slip_rad,left_sink_m,right_sink_m,left_extension_m,right_extension_m");
    Trace(0.f);
    Trace(1.f);
    return std::fflush(stdout) == 0 && !std::ferror(stdout) ? EXIT_SUCCESS : EXIT_FAILURE;
}
