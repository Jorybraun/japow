#include "SnowCourse.h"
#include "SnowField.h"
#include "JapanVillage.h"
#include "MountainForest.h"
#include "ProceduralMeshComponent.h"

namespace
{
// A single vertex-coloured mesh for the distant ridges and the birch stand.
// All points are in the same slope-relative metres as the ski contacts.
struct FGrove
{
    TArray<FVector> Points;
    TArray<FColor> Colors;
    TArray<int32> Faces;
    FRandomStream Random{97};

    void Quad(FVector A, FVector B, FVector C, FVector D, FColor Low, FColor High)
    {
        const int32 I = Points.Num();
        Points.Append({A * 100., B * 100., C * 100., D * 100.});
        Colors.Append({Low, Low, High, High});
        Faces.Append({I, I + 1, I + 2, I, I + 2, I + 3});
    }

    void Sky()
    {
        // Cover cross-slope views on hard traverses, including the offset lens and wide FOV.
        constexpr double HalfArc = 160. * UE_DOUBLE_PI / 180.;
        constexpr int SkyStepsPerSide = 16;
        constexpr int RidgeStepsPerSide = 500;
        auto Horizon = [](double Radius, double Angle)
        {
            return FVector(Radius * FMath::Cos(Angle), Radius * FMath::Sin(Angle), 0.);
        };
        for (int I = -SkyStepsPerSide; I < SkyStepsPerSide; ++I)
        {
            const FVector A = Horizon(340., I * HalfArc / SkyStepsPerSide);
            const FVector B = Horizon(340., (I + 1) * HalfArc / SkyStepsPerSide);
            const FVector Low(0., 0., -35.), Glow(0., 0., 60.), High(0., 0., 300.);
            Quad(A + Low, B + Low, B + Glow, A + Glow, FColor(245,121,108), FColor(250,195,158));
            Quad(A + Glow, B + Glow, B + High, A + High, FColor(250,195,158), FColor(47,32,61));
        }
        // The lower limb disappears behind the far ridgeline.
        for (int I = -48; I < 48; ++I)
        {
            auto Rim = [](int Sample, int Side)
            {
                const double Angle = Sample * UE_DOUBLE_PI / 96.;
                return FVector(310., 62. + 21. * FMath::Sin(Angle), 43. + Side * 21. * FMath::Cos(Angle));
            };
            Quad(Rim(I,-1), Rim(I+1,-1), Rim(I+1,1), Rim(I,1),
                 FColor(194,3,4), FColor(255,23,5));
        }
        const FColor Ridge[] = {FColor(111,54,73), FColor(53,33,58), FColor(19,18,33)};
        for (int Layer = 0; Layer < 3; ++Layer)
        {
            const double Radius = 270. - Layer * 58.;
            auto Crest = [Layer](double Distance)
            {
                const float U = static_cast<float>(Distance) * 0.016f + Layer * 23.f;
                return 33.f - Layer * 11.f + 22.f * FMath::PerlinNoise1D(U)
                    + 6.f * FMath::PerlinNoise1D(U * 5.f) + 2.f * FMath::PerlinNoise1D(U * 24.f);
            };
            // Sample by arc length so each layer keeps its own scale of relief.
            FVector A = Horizon(Radius, -HalfArc);
            A.Z = Crest(-HalfArc * Radius);
            for (int I = 1 - RidgeStepsPerSide; I <= RidgeStepsPerSide; ++I)
            {
                const double Angle = I * HalfArc / RidgeStepsPerSide;
                FVector B = Horizon(Radius, Angle);
                B.Z = Crest(Angle * Radius);
                Quad({A.X, A.Y, -10}, {B.X, B.Y, -10}, B, A, FColor(214,145,148), Ridge[Layer]);
                A = B;
            }
        }
    }

    void Limb(FVector A, FVector B, double Base, double Tip, FColor Bark)
    {
        const FVector W = FVector::CrossProduct(B - A, FVector::ForwardVector).GetSafeNormal();
        Quad(A - W * Base, A + W * Base, B + W * Tip, B - W * Tip, Bark, Bark);
    }

    // Find exposed cross-slope cuts in the Blender grid. The snow lip
    // projects beyond the edge while the upper face remains rideable.
    void Cornice(const JapowSim::SnowField& Field, int X, int StartY)
    {
        for (int Sign : {-1, 1})
        {
            const int Y = Sign > 0 ? StartY : StartY + 8;
            const double Z = Field.Undisturbed(X, Y).surface;
            if (Z - Field.Undisturbed(X, Y + Sign * 8).surface < 4.)
            {
                continue;
            }
            const FColor Basalt(27, 17, 32), Shade(111, 96, 134), Snow(247, 229, 214);
            auto Edge = [&](double Along, double Across)
            {
                const double Side = Y + Sign * Across;
                return FVector(Along, Side, Field.Undisturbed(Along, Side).surface + 0.05);
            };
            for (int I = 0; I < 8; ++I)
            {
                const double A = X + I + (Sign < 0 ? 1 : 0);
                const double B = A + Sign;
                const FVector Lip(0., Sign * 0.65, -0.07);
                const FVector CrestA = Edge(A, 0.), CrestB = Edge(B, 0.);
                Quad(Edge(A, 6.), Edge(B, 6.), Edge(B, 0.45), Edge(A, 0.45), Basalt, FColor(63, 43, 67));
                Quad(Edge(A, 0.45), Edge(B, 0.45), CrestB + Lip, CrestA + Lip, Basalt, Shade);
                Quad(CrestA + Lip, CrestB + Lip, CrestB, CrestA, Shade, Snow);
            }
        }
    }

    void Spruce(FVector Root, double Height)
    {
        const FVector Up(-0.407, 0., 0.914);
        const FColor Ink(18, 12, 27), Fir(34, 32, 49), Snow(231, 215, 214);
        Limb(Root, Root + Up * Height, Height * 0.016, 0.02, Ink);
        for (int Tier = 0; Tier < 7; ++Tier)
        {
            const double Rise = 0.22 + 0.12 * Tier;
            const FVector Apex = Root + Up * (Height * Rise);
            for (int Sign : {-1, 1})
            {
                const double Span = Height * (0.18 - Tier * 0.021) * Random.FRandRange(0.8f, 1.2f);
                const FVector End = Apex + FVector(0., Sign * Span, 0.) - Up * (Span * 0.52);
                Limb(Apex, End, Span * 0.34, Span * 0.09, Fir);
                const FVector Cap = Up * (Span * 0.18) - FVector(0.05, 0., 0.);
                Limb(Apex + Cap, End + Cap, Span * 0.22, Span * 0.13, Snow);
            }
        }
    }

    void Birch(FVector Root, double Height)
    {
        const FColor Ink(11,8,17);
        const FColor Snow(230,208,196);
        const FVector Vertical(-0.407, Random.FRandRange(-0.17f,0.17f), 0.914);
        FVector Start = Root;
        const double Radius = Height * 0.013;
        for (int I = 0; I < 9; ++I)
        {
            const double Width = Radius * (1. - I / 10.);
            const FVector End = Start + Vertical * (Height / 9.) +
                FVector(0., Random.FRandRange(-0.12f,0.12f), 0.);
            Limb(Start, End, Width, Width * 0.92, Ink);
            const FVector Frost(-0.04, Width * 0.19, 0.);
            Limb(Start + Frost, FMath::Lerp(Start, End, 0.91) + Frost, Width * 0.57, Width * 0.61, Snow);
            if (I >= 2)
            {
                for (int Sign : {-1,1})
                {
                    const double Span = Height * Random.FRandRange(0.07f,0.21f) * (1. - I / 12.);
                    const FVector Elbow = End + FVector(-0.1, Sign * Span, Span * 0.48);
                    const FVector Bud = Elbow + FVector(-0.2, Sign * Span * 0.7, Span * 0.95);
                    Limb(End, Elbow, Width * 0.47, Width * 0.22, Ink);
                    Limb(Elbow, Bud, Width * 0.24, 0.008, Ink);
                    Limb(Elbow, Elbow + Vertical * Span, Width * 0.15, 0.006, Ink);
                    const FVector Cap(-0.035,0., Width * 0.52);
                    Limb(End + Cap, Elbow + Cap, Width * 0.52, Width * 0.44, Snow);
                }
            }
            Start = End;
        }
    }
};
}

void ASnowCourse::UpdateCornice(UProceduralMeshComponent* Mesh, int X, int Y, bool bTracked)
{
    // Section zero is the contact surface. Break away the decorative lip
    // on first passage and expose the entire grid in diagnostic views.
    FGrove Rock;
    if (!bTracked && View == ESnowView::Natural)
    {
        Rock.Cornice(*Field, X, Y);
    }
    if (!Rock.Points.IsEmpty())
    {
        Mesh->SetMaterial(1, SnowMaterial);
        Mesh->CreateMeshSection(1, Rock.Points, Rock.Faces, {}, {}, Rock.Colors, {}, false);
    }
    else if (Mesh->GetNumSections() > 1)
    {
        Mesh->ClearMeshSection(1);
    }
}

void ASnowCourse::BuildGrove()
{
    FGrove Grove;
    Grove.Sky();
    if (IsMountain())
    {
        Skyline = MakeMesh();
        Skyline->SetCastShadow(false);
        Skyline->CreateMeshSection(0, Grove.Points, Grove.Faces, {}, {}, Grove.Colors, {}, false);
        Glade = MakeMesh();
        Glade->SetCastShadow(false);
        FGrove Village;
        BuildJapanVillage(Village);
        const float X = Field->Length() - 2.f;
        for (float Y : {-1080.f, -176.f, -56.f, 0.f, 392.f})
        {
            auto* Street = MakeMesh();
            Street->SetRelativeLocation(FVector(X - 142.f, Y, Field->Sample(X, Y).surface) * 100.);
            Street->CreateMeshSection(0, Village.Points, Village.Faces, {}, {}, Village.Colors, {}, false);
        }
        return;
    }
    BuildJapanVillage(Grove);
    MountainForest::Append(Grove, [this](double X, double Y)
    {
        const float Edge = Field->Sample(X, Y < 0. ? -15.f : 15.f).surface;
        const double Relief = FMath::PerlinNoise2D(FVector2D(X * 0.044, Y * 0.097));
        return Edge - 0.25 + (FMath::Abs(Y) - 14.8) * (0.34 + Relief * 0.63);
    });
    auto* Mesh = MakeMesh();
    Mesh->SetCastShadow(false);
    Mesh->CreateMeshSection(0, Grove.Points, Grove.Faces, {}, {}, Grove.Colors, {}, false);
}

void ASnowCourse::UpdateGlade(const FVector2D& Position)
{
    // Seed each stand in mountain coordinates so traversing a cell twice
    // places the same trunks, independent of snow edits or approach direction.
    FGrove Trees;
    const FIntPoint Origin(FMath::FloorToInt(Position.X / 16.), FMath::FloorToInt(Position.Y / 16.));
    for (int32 I = Origin.X - 3; I <= Origin.X + 6; ++I)
    {
        for (int32 J = Origin.Y - 5; J <= Origin.Y + 5; ++J)
        {
            Trees.Random.Initialize(HashCombineFast(GetTypeHash(I), GetTypeHash(J)));
            const auto Site = Field->Mountain()->At(I * 16.f, J * 16.f);
            const bool bRidge = Site.biome == JapowSim::HokkaidoBiome::VolcanicRidge;
            const int32 Count = bRidge ? Trees.Random.RandRange(0, 1) : Trees.Random.RandRange(1, 4);
            for (int32 K = 0; K < Count; ++K)
            {
                const float X = I * 16.f + Trees.Random.FRandRange(1.f, 15.f);
                const float Y = J * 16.f + Trees.Random.FRandRange(1.f, 15.f);
                if (X < 0.f || X > Field->Length() - 25.f || FMath::Abs(Y) > Field->HalfWidth()
                    || FMath::Abs(Y - 5.f * FMath::Sin(X / 28.f)) < 5.f)
                {
                    continue;
                }
                const float Ground = Field->Undisturbed(X, Y).surface;
                const FVector Root(X, Y, Ground - 0.6f);
                const float Height = Trees.Random.FRandRange(6.f, 15.f);
                if (Site.biome == JapowSim::HokkaidoBiome::EzoSpruce && K % 3 != 2)
                {
                    Trees.Spruce(Root, Height);
                }
                else
                {
                    Trees.Birch(Root, Height);
                }
            }
        }
    }
    Glade->CreateMeshSection(0, Trees.Points, Trees.Faces, {}, {}, Trees.Colors, {}, false);
}
