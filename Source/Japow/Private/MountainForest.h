#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <random>
#include <type_traits>

namespace MountainForest
{
struct FSettings
{
    std::uint32_t Seed = 97;
    double Density = 0.8;       // Fraction of the 450 planting sites.
    double Wind = 0.;           // -1 left to +1 right across the run.
    double DetailLimit = 26.;   // Metres from the centreline.
};

// Append to CrownGrove's FGrove. Ground(X,Y) returns the bank surface in
// slope-relative metres. Quad owns indexing and the conversion to centimetres.
template<class Grove, class Surface>
void Append(Grove& Out, Surface&& Ground, FSettings Settings = {})
{
    using Point = std::remove_cvref_t<decltype(Out.Points[0])>;
    using Color = std::remove_cvref_t<decltype(Out.Colors[0])>;
    const Color Ink{17, 12, 24}, Bark{104, 57, 68}, Birch{211, 184, 177};
    const Color Needles{33, 29, 43}, Sasa{67, 75, 64};
    const Color Shade{147, 110, 130}, Snow{241, 221, 208};
    const double Wind = std::isfinite(Settings.Wind) ? std::clamp(Settings.Wind, -1., 1.) : 0.;
    std::mt19937 Sites(Settings.Seed);
    for (int Site = 0; Site < 450; ++Site)
    {
        // Independent streams keep the same roots when density or detail changes.
        std::minstd_rand Shape(Sites());
        auto Unit = [&]() { return std::generate_canonical<double, 24>(Shape); };
        if (!(Unit() < Settings.Density))
        {
            continue;
        }
        const double X = 4. * (Site / 10) + 0.5 + 3. * Unit();
        const double Distance = 17. + 4. * ((Site / 2) % 5) + 3. * Unit();
        const double Y = Site % 2 ? Distance : -Distance;
        const double Base = Ground(X, Y);
        if (!std::isfinite(Base))
        {
            continue;
        }

        const bool Detailed = Distance < Settings.DetailLimit;
        const bool Fir = Unit() < 0.35;
        // Reserve 30% of height for the full crown, including lean, outside |Y| = 15.
        const double Height = (std::min)(7. + 12. * Unit(), (Distance - 15.) / 0.30);
        const double Radius = Height * 0.014;
        const double Lean = 0.06 * Wind + 0.04 * (Unit() - 0.5);
        const double Yaw = 2. * Unit() - 1.;
        const double Cos = std::cos(Yaw), Sin = std::sin(Yaw);
        auto At = [&](double Depth, double Across, double Up) -> Point
        {
            // Rotate each crown independently, then undo the course's 24 degree pitch.
            const double Forward = Depth * Cos - Across * Sin;
            return {X + 0.914 * Forward - 0.407 * Up,
                    Y + Depth * Sin + Across * Cos + Lean * Up,
                    Base + 0.407 * Forward + 0.914 * Up};
        };

        // Four tapered faces around a branch. The upper facets carry the snow load.
        auto Limb = [&](double Y0, double Z0, double Y1, double Z1, double Root, double Tip,
                        Color Lower, Color Upper)
        {
            const double Length = std::hypot(Y1 - Y0, Z1 - Z0);
            const double Across = (Z1 - Z0) / Length, Up = (Y0 - Y1) / Length;
            auto Ring = [&](double Side, double Rise, double Width)
            {
                return std::array{At(-Width, Side, Rise),
                                  At(0., Side + Across * Width, Rise + Up * Width),
                                  At(Width, Side, Rise),
                                  At(0., Side - Across * Width, Rise - Up * Width)};
            };
            const auto A = Ring(Y0, Z0, Root);
            const auto B = Ring(Y1, Z1, Tip);
            for (int Face = 0; Face < 4; ++Face)
            {
                const int Next = (Face + 1) % 4;
                const Color Tint = (Face < 2) == (Up >= 0.) ? Upper : Lower;
                Out.Quad(A[Face], A[Next], B[Next], B[Face], Tint, Tint);
            }
            return B;
        };

        Limb(0., -0.7, 0., Height, Radius, 0.012, Ink, Fir ? Bark : Birch);
        const int Tiers = Detailed ? 6 : 3;
        for (int Tier = 0; Tier < Tiers; ++Tier)
        {
            const double T = double(Tier) / (Tiers - 1);
            const double First = Fir ? 0.19 : 0.36;
            for (int Sign : {-1, 1})
            {
                const double Rise = Height * (First + (0.88 - First) * T + 0.04 * Unit());
                const double Span = Height * (0.11 + 0.05 * Unit()) * (1. - 0.65 * T);
                const double End = Sign * Span;
                if (Fir)
                {
                    Limb(0., Rise, End, Rise - Span * 0.33, Span * 0.26, Span * 0.06, Needles, Snow);
                }
                else
                {
                    const double Fork = Rise + 0.46 * Span;
                    Limb(0., Rise, End, Fork, Radius * 0.45, Radius * 0.16, Ink, Birch);
                    if (Detailed)
                    {
                        Limb(End, Fork, End * 1.22, Fork + Span * 0.74, Radius * 0.18, 0.006, Ink, Bark);
                        Limb(End, Fork, End * 0.82, Fork + Span * 0.45, Radius * 0.12, 0.004, Ink, Ink);
                    }
                }
            }
        }
        if (Detailed)
        {
            // Mushroom of wind-packed snow over the root, with dwarf bamboo poking through.
            const double Width = Radius * 2.8;
            Limb(0., -0.35, 0., 0.18, Width * 0.8, Width, Shade, Shade);
            const auto Cap = Limb(0., 0.18, 0., Width + 0.18, Width, Radius * 1.2, Shade, Snow);
            Out.Quad(Cap[0], Cap[1], Cap[2], Cap[3], Snow, Snow);
            for (int Blade = 0; Blade < 5; ++Blade)
            {
                const double Side = Blade % 2 ? Width : -Width;
                const double Reach = Side * (1. + Unit());
                Limb(Side, -0.18, Reach, 0.24 + 0.46 * Unit(), 0.065, 0.006, Ink, Sasa);
            }
        }
    }
}
}
