#pragma once

#include "CoreMinimal.h"

// A hamlet across the fall line. Three Crowns stops at 142 m and the first
// ridge is an opaque curtain at 154 m, so keep the street on its near side.
template<class T>
void BuildJapanVillage(T& Grove)
{
    // Undo the course's -24 degree pitch for plumb walls and level beams.
    const FVector Up(-0.406737, 0., 0.913545);
    const FVector Along(0.913545, 0., 0.406737);
    const FVector Across(0., 1., 0.);
    const FColor Ink(9, 5, 13);
    const FColor Cedar(40, 13, 19);
    const FColor Lacquer(114, 23, 24);
    const FColor Powder(235, 218, 211);
    const FColor Shade(93, 88, 135);
    const FColor Glass(66, 79, 112);
    const FColor Amber(255, 146, 53);

    auto Panel = [&](FVector Origin, FVector Axis, double Width, double Height, FColor Low, FColor High)
    {
        const FVector Left = Origin - Axis * (Width * 0.5);
        const FVector Right = Origin + Axis * (Width * 0.5);
        Grove.Quad(Left, Right, Right + Up * Height, Left + Up * Height, Low, High);
    };

    auto House = [&](FVector Foot, double HalfWidth, double Eaves, double Rise, double Yaw, bool bLit)
    {
        const FVector DepthAxis = Along * FMath::Cos(Yaw) + Across * FMath::Sin(Yaw);
        const FVector FrontAxis = Across * FMath::Cos(Yaw) - Along * FMath::Sin(Yaw);
        auto Facade = [&](FVector Origin, double Width, double Height, FColor Low, FColor High)
        {
            Panel(Origin, FrontAxis, Width, Height, Low, High);
        };
        auto Point = [&](double Depth, double Offset, double Height)
        {
            return Foot + DepthAxis * Depth + FrontAxis * Offset + Up * Height;
        };
        const double Ridge = Eaves + Rise;
        const double Span = HalfWidth + 0.62;
        const double Plate = Ridge - Rise * HalfWidth / Span;

        // Bury the foundation on the downhill side. The crossbeam and king
        // post divide the cedar gable above the sliding windows.
        Facade(Point(0., 0., -3.5), 2. * HalfWidth, 3.5 + Plate, Lacquer, Cedar);
        Grove.Quad(Point(0., -HalfWidth, Plate), Point(0., HalfWidth, Plate),
                   Point(0., 0.06, Ridge), Point(0., -0.06, Ridge), Cedar, Lacquer);
        for (int Board = -9; Board <= 9; ++Board)
        {
            const double Offset = HalfWidth * Board * 0.1;
            const double Top = Ridge - Rise * FMath::Abs(Offset) / Span;
            const FColor Timber = Board % 2 == 0 ? Cedar : Lacquer;
            Facade(Point(-0.015, Offset, -0.45), 0.095, Top + 0.39, Ink, Timber);
        }
        Facade(Point(-0.04, 0., Plate - 0.17), HalfWidth * 2., 0.17, Ink, Ink);
        Facade(Point(-0.05, 0., Plate), 0.16, Ridge - Plate, Ink, Ink);
        for (int Side : {-1, 1})
        {
            const double Y = Side * HalfWidth;
            const double Start = Side > 0 ? 0. : 3.8;
            const double End = 3.8 - Start;
            Grove.Quad(Point(Start, Y, -3.5), Point(End, Y, -3.5),
                       Point(End, Y, Plate), Point(Start, Y, Plate), Ink, Side > 0 ? Cedar : Ink);
            Facade(Point(-0.035, Y - Side * 0.09, -1.), 0.18, Plate + 1., Ink, Ink);
            Facade(Point(-0.045, Y * 0.52, Plate), 0.1, (Ridge - Plate) * 0.48, Ink, Ink);
            // The smaller houses use their right bay as a sheltered entry.
            if (bLit && Side > 0)
            {
                continue;
            }
            const double Bay = Y * (bLit ? 0.47 : 0.56);
            const double Pane = HalfWidth * (bLit ? 0.24 : 0.20);
            Facade(Point(-0.03, Bay, 0.62), 3. * Pane + 0.18, 1.44, Ink, Ink);
            for (int I = -1; I <= 1; ++I)
            {
                const double Center = Bay + I * Pane;
                Facade(Point(-0.05, Center, 0.72), Pane - 0.065, 1.23,
                       bLit ? Amber : Glass, bLit ? Lacquer : Shade);
                Facade(Point(-0.06, Center, 1.65), Pane - 0.065, 0.09,
                       bLit ? Amber : Powder, bLit ? Lacquer : Shade);
            }
            Facade(Point(-0.07, Bay, 1.58), 3. * Pane, 0.065, Ink, Ink);
            Facade(Point(-0.08, Bay, 0.62), 3. * Pane + 0.26, 0.09, Shade, Powder);
        }

        // Paired sliding doors sit on the axis of the porch roof.
        const double Entry = bLit ? HalfWidth * 0.47 : 0.;
        Facade(Point(-0.04, Entry, -0.35), 1.50, 2.40, Ink, Ink);
        for (int Side : {-1, 1})
        {
            const double Leaf = Entry + Side * 0.34;
            Facade(Point(-0.06, Leaf, -0.30), 0.62, 2.22, Cedar, Lacquer);
            Facade(Point(-0.08, Leaf, 1.04), 0.48, 0.74, bLit ? Amber : Glass, bLit ? Lacquer : Shade);
            Facade(Point(-0.10, Leaf, 1.04), 0.055, 0.74, Ink, Ink);
        }

        // The larger houses shelter the whole veranda under a second roof.
        const double Awning = bLit ? 1.43 : HalfWidth - 0.08;
        const FVector Lintel = Point(-1.24, Entry, bLit ? 2.03 : 2.26);
        const FVector Overhang = FrontAxis * Awning;
        const FVector Pitch = DepthAxis * 1.25 + Up * 0.31;
        Facade(Lintel, Awning * 2., 0.13, Ink, Lacquer);
        Facade(Lintel + Up * 0.13, Awning * 2., 0.29, Shade, Powder);
        const FVector SnowTop = Lintel + Up * 0.42;
        Grove.Quad(SnowTop - Overhang, SnowTop + Overhang, SnowTop + Overhang + Pitch,
                   SnowTop - Overhang + Pitch, Powder, Shade);
        for (int Side : {-1, 1})
        {
            const FVector Post = Lintel + FrontAxis * ((Awning - 0.28) * Side) + DepthAxis * 0.16;
            Facade(Post - Up * 3., 0.12, 3.05, Ink, Ink);
            const FVector A = Lintel + Overhang * Side;
            const FVector B = A + Pitch;
            const FVector Start = Side > 0 ? A : B;
            const FVector End = Side > 0 ? B : A;
            Grove.Quad(Start, End, End + Up * 0.42, Start + Up * 0.42, Ink, Shade);
        }

        // Continuous gable roof. The powder curls down over the metal fascia,
        // with a deeper load on the lee pitch and a flattened snowy crest.
        auto Edge = [&](double Run)
        {
            return Point(-0.68, Span * Run, Ridge - Rise * FMath::Abs(Run));
        };
        auto Cap = [&](double Run)
        {
            const double Load = 0.85 - 0.15 * Run - 0.22 * Run * Run;
            const double Curl = FMath::Abs(Run) > 0.95 ? 0.24 : 0.;
            const double Crest = FMath::Abs(Run) < 0.06 ? Rise * 0.05 : 0.;
            return Edge(Run) - DepthAxis * (0.11 + Curl) + Up * (Load - Curl - Crest);
        };
        const FVector Back = DepthAxis * 4.95;
        const FVector Lip = Up * 0.23;
        const double Stations[] = {-1., -0.88, -0.44, -0.06, 0., 0.06, 0.63, 0.92, 1.};
        for (int I = 1; I < UE_ARRAY_COUNT(Stations); ++I)
        {
            const double A = Stations[I - 1];
            const double B = Stations[I];
            Grove.Quad(Edge(A) - Lip, Edge(B) - Lip, Edge(B), Edge(A), Ink, Lacquer);
            Grove.Quad(Edge(A), Edge(B), Cap(B), Cap(A), Shade, Powder);
            const FColor Light = B <= 0. ? FColor(148, 154, 188) : Powder;
            Grove.Quad(Cap(A), Cap(B), Cap(B) + Back, Cap(A) + Back, Light, Light);
            Grove.Quad(Edge(B) - Lip, Edge(A) - Lip, Edge(A) + Back - Lip, Edge(B) + Back - Lip, Ink, Ink);
        }
        for (int Side : {-1, 1})
        {
            const FVector A = Edge(Side) - Lip;
            const FVector B = Cap(Side);
            const FVector Start = Side > 0 ? FVector::ZeroVector : Back;
            const FVector End = Back - Start;
            Grove.Quad(A + Start, A + End, B + End, B + Start, Ink, Shade);
        }
        if (bLit)
        {
            const FVector Lantern = Lintel - FrontAxis * 0.85 + DepthAxis * 0.12;
            Facade(Lantern - Up * 0.62, 0.19, 0.62, Ink, Ink);
            Facade(Lantern - Up * 0.55 - DepthAxis * 0.02, 0.32, 0.44, Lacquer, Amber);

            const FVector Flue = Point(1.1, -HalfWidth * 0.55, Ridge);
            Facade(Flue - Up * 2., 0.33, 3.15, Cedar, Ink);
            Facade(Flue + Up * 1.15, 0.58, 0.12, Ink, Ink);
            Facade(Flue + Up * 1.27, 0.48, 0.14, Shade, Powder);
        }
    };

    House({151.5, -16.4, 2.2}, 3.6, 3.1, 3.9, -0.30, false);
    House({151.2, -5.6, 0.25}, 3.05, 2.25, 3.55, -0.09, true);
    House({152.1, 6.8, 0.55}, 3.55, 2.75, 3.15, 0.23, false);
    House({151.9, 16.8, 2.4}, 3.1, 2.3, 3.75, 0.13, true);

    // Windbreaks glimpsed in the gaps. Stagger the branch tips so the
    // powder sits in broken shelves against the dark needles.
    auto Fir = [&](FVector Root, double Height)
    {
        Panel(Root - Up * 2., Across, 0.17, Height + 1.85, Ink, Ink);
        for (int Tier = 0; Tier < 11; ++Tier)
        {
            const double Level = Tier / 11.;
            for (int Side : {-1, 1})
            {
                const double Swing = FMath::Sin(Height + Tier * 2.5 + Side);
                const double Spread = (1. - Level) * (0.17 + 0.045 * Swing);
                const double Lift = 0.19 + 0.86 * Level + 0.025 * Side;
                const FVector Stem = Root + Up * (Height * Lift) - Along * (0.29 - 0.023 * Tier);
                const FVector Tip = Stem + Across * (Side * Spread * Height)
                                    - Up * (Height * (0.069 + 0.024 * Swing));
                const FVector Bend = Tip * 0.69 + Stem * 0.31 + Up * (0.026 * Height);
                const FVector Cut = Up * (0.115 * Height);
                const FVector Snow = Up * ((0.036 + 0.012 * Swing) * Height);
                if (Side < 0)
                {
                    Grove.Quad(Tip - Cut * 0.28, Stem - Cut, Stem, Tip, Ink, Ink);
                    Grove.Quad(Tip, Stem, Stem + Snow * 0.45, Bend + Snow, Shade, FColor(175, 161, 179));
                }
                else
                {
                    Grove.Quad(Stem - Cut, Tip - Cut * 0.28, Tip, Stem, Ink, Ink);
                    Grove.Quad(Stem, Tip, Bend + Snow, Stem + Snow * 0.45, Shade, Powder);
                }
            }
        }
    };
    Fir({153.4, -11.7, 0.}, 13.7);
    Fir({152.3, -9.9, 0.}, 8.6);
    Fir({153.4, -1.3, 0.}, 8.9);
    Fir({153.8, 0.6, 0.}, 6.2);
    Fir({153.2, 11.8, 0.}, 11.7);
    Fir({153.6, 13.1, 0.}, 15.6);

    // Cut banks flank the opening between the houses. Uneven shoulders of
    // drifted snow hide the sills and run out into the existing course mesh.
    auto Bank = [&](double X, double Y, double Width, double Height)
    {
        auto Shoulder = [&](double Offset)
        {
            const double Crest = Height * (1. - Offset * Offset) * (1. - 0.25 * Offset);
            return FVector(X + 0.48 * Offset, Y + Offset * Width, Crest - 0.18);
        };
        const FVector Toe(-2.4, 0., -Height - 0.65);
        const FVector Rim(-0.64, 0., -0.16);
        const FVector Tail(2.3, 0., -Height - 0.65);
        for (int I = -5; I < 5; ++I)
        {
            const FVector A = Shoulder(I * 0.2);
            const FVector B = Shoulder((I + 1) * 0.2);
            Grove.Quad(A + Toe, B + Toe, B + Rim, A + Rim, Shade, FColor(176, 176, 198));
            Grove.Quad(A + Rim, B + Rim, B, A, Powder, Powder);
            Grove.Quad(A, B, B + Tail, A + Tail, Shade, Ink);
        }
    };
    // Leave a 2.4 m opening and taper the outer banks before the inner windows.
    Bank(149.9, -13.3, 6.4, 3.4);
    Bank(149.7, -5.5, 4.3, 0.92);
    Bank(152.4, 3.6, 2.4, 1.05);
    Bank(148.1, -3.9, 2.7, 0.68);
    Bank(148.4, 7.0, 5.8, 1.02);
    Bank(149.1, 14.4, 5.5, 3.2);

    // Concrete distribution poles, paired crossarms, porcelain insulators
    // and a lower telecom bundle. Sag each span between its actual supports.
    const FVector Poles[] = {{149.6, -29., 3.}, {149.2, -10.6, 0.3},
                             {149.3, 1.82, 0.}, {149.1, 12.1, 0.9}, {149.7, 32., 4.}};
    for (const FVector& Pole : Poles)
    {
        Panel(Pole - Up * 4., Across, 0.28, 13., Ink, Ink);
        for (double Band : {1.05, 1.32, 1.59})
        {
            Panel(Pole + Up * Band - Along * 0.04, Across, 0.28, 0.11, Lacquer, FColor(188, 85, 21));
        }
        Panel(Pole + Up * 9., Across, 0.32, 0.14, Shade, Powder);
        for (double Height : {7.55, 8.55})
        {
            Panel(Pole + Up * Height - Along * 0.04, Across, 1.92, 0.13, Ink, Ink);
            for (int Side : {-1, 1})
            {
                Panel(Pole + Across * (0.78 * Side) + Up * (Height + 0.13), Across, 0.13, 0.23, Shade, Powder);
            }
        }
        const FVector Transformer = Pole + Across * 0.36 + Up * 6.28 - Along * 0.12;
        Panel(Transformer, Across, 0.54, 0.98, Ink, Cedar);
        Panel(Transformer + Up * 0.98, Across, 0.66, 0.11, Shade, Powder);
    }
    for (int I = 1; I < UE_ARRAY_COUNT(Poles); ++I)
    {
        for (double Height : {5.55, 7.91, 8.91})
        {
            const bool bTelecom = Height < 6.;
            const FVector Pin = Across * (bTelecom ? 0. : 0.78);
            const FVector Start = Poles[I - 1] + Pin;
            const FVector End = Poles[I] - Pin;
            auto Wire = [&](double Fraction)
            {
                const double Sag = (bTelecom ? 1.05 : 0.62) * 4. * Fraction * (1. - Fraction);
                return Start * (1. - Fraction) + End * Fraction + Up * (Height - Sag);
            };
            const FVector Gauge = Up * (bTelecom ? 0.055 : 0.035);
            for (int Step = 0; Step < 12; ++Step)
            {
                const FVector A = Wire(Step / 12.);
                const FVector B = Wire((Step + 1) / 12.);
                Grove.Quad(A, B, B + Gauge, A + Gauge, Ink, Ink);
            }
        }
    }
}
