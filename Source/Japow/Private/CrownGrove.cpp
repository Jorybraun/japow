#include "SnowCourse.h"
#include "SnowField.h"
#include "JapanVillage.h"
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
        Quad({340,-720,-35}, {340,720,-35}, {340,720,60}, {340,-720,60},
             FColor(245,121,108), FColor(250,195,158));
        Quad({340,-720,60}, {340,720,60}, {340,720,300}, {340,-720,300},
             FColor(250,195,158), FColor(47,32,61));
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
            const float X = 270.f - Layer * 58.f;
            auto Crest = [Layer](float Y)
            {
                const float U = Y * 0.016f + Layer * 23.f;
                return 33.f - Layer * 11.f + 22.f * FMath::PerlinNoise1D(U)
                    + 6.f * FMath::PerlinNoise1D(U * 5.f) + 2.f * FMath::PerlinNoise1D(U * 24.f);
            };
            for (float Y = -500.f; Y < 500.f; Y += 1.f)
            {
                Quad({X,Y,-10}, {X,Y+1,-10}, {X,Y+1,Crest(Y+1)}, {X,Y,Crest(Y)},
                     FColor(214,145,148), Ridge[Layer]);
            }
        }
    }

    void Limb(FVector A, FVector B, double Base, double Tip, FColor Bark)
    {
        const FVector W = FVector::CrossProduct(B - A, FVector::ForwardVector).GetSafeNormal();
        Quad(A - W * Base, A + W * Base, B + W * Tip, B - W * Tip, Bark, Bark);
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
        auto* Street = MakeMesh();
        const float X = Field->Length() - 2.f;
        Street->SetRelativeLocation(FVector(X - 142.f, 0., Field->Sample(X, 0.f).surface) * 100.);
        Street->CreateMeshSection(0, Village.Points, Village.Faces, {}, {}, Village.Colors, {}, false);
        return;
    }
    BuildJapanVillage(Grove);
    for (int Side : {-1, 1})
    {
        for (int I = 0; I < 225; ++I)
        {
            const float X = Grove.Random.FRandRange(0.f, 180.f);
            const float Y = Side * Grove.Random.FRandRange(15.5f, 36.f);
            const float Ground = Field->Sample(X, Side * 15.f).surface + (FMath::Abs(Y) - 15.f) * 0.24f;
            Grove.Birch(FVector(X,Y,Ground - 1.5f), Grove.Random.FRandRange(7.f,20.f));
        }
    }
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
                Trees.Birch(FVector(X, Y, Ground - 0.6f), Trees.Random.FRandRange(6.f, 15.f));
            }
        }
    }
    Glade->CreateMeshSection(0, Trees.Points, Trees.Faces, {}, {}, Trees.Colors, {}, false);
}
