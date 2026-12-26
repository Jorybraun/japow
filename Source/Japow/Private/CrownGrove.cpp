#include "SnowCourse.h"
#include "SnowField.h"
#include "JapanVillage.h"
#include "MountainForest.h"
#include "MountainDrops.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"

namespace
{
// A single vertex-coloured mesh for the distant ridges and village.
// All points are in the same slope-relative metres as the ski contacts.
struct FGrove
{
    TArray<FVector> Points;
    TArray<FColor> Colors;
    TArray<int32> Faces;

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
        constexpr double HalfArc = UE_DOUBLE_PI;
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
            const FVector Low(0., 0., -160.), Glow(0., 0., 60.), High(0., 0., 300.);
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
                Quad({A.X, A.Y, -110}, {B.X, B.Y, -110}, B, A, FColor(214,145,148), Ridge[Layer]);
                A = B;
            }
        }
    }

    // Use the same lip as the contact solver. Only the underside projects
    // outside the heightfield. Split across tiles so tracks can cut the rim.
    void PillowFaces(const JapowSim::SnowField& Field, int X, int Y)
    {
        struct FSection
        {
            FVector Crest, Nose, Curl, Recess, Joint, Foot;
        };
        for (const auto& Cap : JapowSim::EastPillows)
        {
            if (Cap.x + 3.4f < X || Cap.x > X + 8)
            {
                continue;
            }
            auto Section = [&](float Side)
            {
                const float Rim = JapowSim::EastPillowRim(Cap, Side);
                const float Foot = JapowSim::EastPillowFoot(Cap, Side);
                const FVector Top(Rim, Side, Field.Undisturbed(Rim, Side).surface);
                const FVector Base(Foot, Side, Field.Undisturbed(Foot, Side).surface);
                const float Width = FMath::SmoothStep(1.7f, 3.6f, float(Top.Z - Base.Z));
                const float Fracture = FMath::PerlinNoise1D(Side * 1.3f + Cap.x);
                const float Drift = 0.42f + 0.13f * FMath::Sin(Side * 1.8f + Cap.x);
                const FVector Out(Width, 0., 0.);
                return FSection{
                    Top - FVector(0.03, 0., 0.04),
                    FMath::Lerp(Top, Base, 0.065) + Out * Drift,
                    FMath::Lerp(Top, Base, 0.16 + 0.05 * Fracture) + Out * (Drift * 0.87f),
                    FMath::Lerp(Top, Base, 0.22 + 0.05 * Fracture) + Out * 0.11,
                    FMath::Lerp(Top, Base, 0.64 + 0.09 * Fracture) + Out * (0.28 + 0.14 * Fracture),
                    Base - FVector(0., 0., 0.20)};
            };
            FSection A = Section(Y);
            for (int I = 1; I <= 32; ++I)
            {
                const float Side = Y + 0.25f * I;
                const float Rim = JapowSim::EastPillowRim(Cap, Side - 0.125f);
                const FSection B = Section(Side);
                if (Rim >= X && Rim < X + 8 && A.Crest.Z - A.Foot.Z > 2.0 && B.Crest.Z - B.Foot.Z > 2.0)
                {
                    const FColor Ink(21, 14, 28), Shade(110, 104, 137), Snow(252, 238, 226);
                    const FColor Rock = (I % 5 == 0) ? FColor(37, 24, 37) : FColor(66, 43, 57);
                    Quad(A.Crest, B.Crest, B.Nose, A.Nose, Snow, FColor(220, 206, 211));
                    Quad(A.Nose, B.Nose, B.Curl, A.Curl, FColor(220, 206, 211), Shade);
                    Quad(A.Curl, B.Curl, B.Recess, A.Recess, Shade, Ink);
                    Quad(A.Recess, B.Recess, B.Joint, A.Joint, Ink, Rock);
                    Quad(A.Joint, B.Joint, B.Foot, A.Foot, Rock, Ink);
                }
                A = B;
            }
        }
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
};

const MountainForest::FLibrary& TreeLibrary()
{
    static const auto Library = []
    {
        const FString Path = FPaths::ProjectContentDir() / TEXT("Mountain/WinterCanopy.bin");
        TArray<uint8> Bytes;
        if (FFileHelper::LoadFileToArray(Bytes, *Path))
        {
            auto Result = MountainForest::Decode({Bytes.GetData(), static_cast<size_t>(Bytes.Num())});
            if (!Result[0].Vertices.empty())
            {
                UE_LOG(LogTemp, Display, TEXT("JAPOW loaded Blender canopy, 6 trees x 3 LODs"));
                return Result;
            }
        }
        UE_LOG(LogTemp, Error, TEXT("Missing or invalid tree meshes %s"), *Path);
        return MountainForest::FLibrary{};
    }();
    return Library;
}

struct FStandMesh
{
    TArray<FVector> Points;
    TArray<FColor> Colors;
    TArray<int32> Faces;

    template<class Surface>
    void Plant(const MountainForest::FTree& Tree, int Level, Surface Ground)
    {
        const auto& Model = TreeLibrary()[Tree.Variant * 3 + Level];
        const int32 Base = Points.Num();
        const double Z = Ground(Tree.X, Tree.Y);
        const double Scale = Tree.Scale * .001;
        const double C = Scale * FMath::Cos(Tree.Yaw);
        const double S = Scale * FMath::Sin(Tree.Yaw);
        for (const auto& V : Model.Vertices)
        {
            const double X = C * V.X - S * V.Y;
            const double Y = S * V.X + C * V.Y;
            const double Up = Scale * V.Z;
            // Fit the drift to fresh snow. Keep the trunk world vertical
            // by undoing the course's -24 degree pitch after yaw.
            const FVector Point = V.Well
                ? FVector(Tree.X + X, Tree.Y + Y, Ground(Tree.X + X, Tree.Y + Y) + Up)
                : FVector(Tree.X + .913545 * X - .406737 * Up, Tree.Y + Y,
                          Z + .406737 * X + .913545 * Up);
            Points.Add(Point * 100.);
            Colors.Emplace(V.R, V.G, V.B);
        }
        // Blender uses counter-clockwise outward faces. DrawGrid and the
        // course material use clockwise winding in slope coordinates.
        for (size_t I = 0; I < Model.Indices.size(); I += 3)
        {
            Faces.Add(Base + Model.Indices[I]);
            Faces.Add(Base + Model.Indices[I + 2]);
            Faces.Add(Base + Model.Indices[I + 1]);
        }
    }

    void Upload(UProceduralMeshComponent* Mesh) const
    {
        if (Points.IsEmpty())
        {
            Mesh->ClearAllMeshSections();
            return;
        }
        Mesh->CreateMeshSection(0, Points, Faces, {}, {}, Colors, {}, false);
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
        if (Field->Mountain()->HasEastPillows() && JapowSim::OverlapsEastPillows(X, Y, 8.f))
        {
            Rock.PillowFaces(*Field, X, Y);
        }
        else
        {
            Rock.Cornice(*Field, X, Y);
        }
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
        Stands.SetNum(MountainForest::Rows * MountainForest::Columns);
        StandKeys.Init(FIntVector(-1, -1, -1), Stands.Num());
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
    auto Bank = [this](double X, double Y)
    {
        const float Edge = Field->Sample(X, Y < 0. ? -15.f : 15.f).surface;
        const double Relief = FMath::PerlinNoise2D(FVector2D(X * 0.044, Y * 0.097));
        return Edge - 0.25 + (FMath::Abs(Y) - 14.8) * (0.34 + Relief * 0.63);
    };
    // Static stands on the short Three Crowns banks. Split by row groups
    // so the camera can cull trees behind it independently of the sky.
    std::mt19937 Sites(97);
    for (int Row = 0; Row < 45; Row += 5)
    {
        FStandMesh Trees;
        for (int Site = Row * 10; Site < (Row + 5) * 10; ++Site)
        {
            std::minstd_rand Shape(Sites());
            auto Unit = [&]() { return std::generate_canonical<double, 24>(Shape); };
            if (Unit() >= .8)
            {
                continue;
            }
            const double X = 4. * (Site / 10) + .5 + 3. * Unit();
            const double Distance = 17. + 4. * ((Site / 2) % 5) + 3. * Unit();
            const double Y = Site % 2 ? Distance : -Distance;
            const bool bSpruce = Unit() < .35;
            const int Variant = (bSpruce ? 3 : 0) + int(Shape() % 3);
            // All LODs fit a 5 m radius at unit scale. Keep the entire
            // crown clear of the skiable strip, including at maximum yaw.
            const double Scale = FMath::Min(.67 + .58 * Unit(), (Distance - 15.) / 5.);
            Trees.Plant({X, Y, Scale, Unit() * UE_DOUBLE_PI * 2., Variant}, Distance < 25. ? 1 : 2, Bank);
        }
        auto* Stand = MakeMesh();
        Stand->SetCastShadow(false);
        Trees.Upload(Stand);
    }
    auto* Mesh = MakeMesh();
    Mesh->SetCastShadow(false);
    Mesh->CreateMeshSection(0, Grove.Points, Grove.Faces, {}, {}, Grove.Colors, {}, false);
}

void ASnowCourse::UpdateGlade(const FVector2D& Position, bool bImmediate)
{
    // Re-evaluate against the current centre each frame, so a turn or
    // retry can never upload an old stand into a recycled slot.
    int Budget = 4;
    const FIntPoint Origin(FMath::FloorToInt(Position.X / 16.), FMath::FloorToInt(Position.Y / 16.));
    auto Ground = [this](double X, double Y) { return Field->Undisturbed(X, Y).surface; };
    for (int I = Origin.X - MountainForest::Behind; I <= Origin.X + MountainForest::Ahead; ++I)
    {
        for (int J = Origin.Y - MountainForest::Across; J <= Origin.Y + MountainForest::Across; ++J)
        {
            const int Slot = MountainForest::Slot(I, J);
            const int Lod = MountainForest::Level(I, J, Position.X, Position.Y);
            const FIntVector Key(I, J, Lod);
            if (StandKeys[Slot] == Key)
            {
                continue;
            }
            if (!bImmediate && Budget <= 0)
            {
                return;
            }
            Budget -= Lod == 0 ? 4 : Lod == 1 ? 2 : 1;
            StandKeys[Slot] = Key;
            FStandMesh Trees;
            MountainForest::Stand(*Field->Mountain(), I, J, JapowMountain::Drops,
                [&](const MountainForest::FTree& Tree)
                {
                    Trees.Plant(Tree, Lod, Ground);
                });
            if (!Stands[Slot])
            {
                if (Trees.Points.IsEmpty())
                {
                    continue;
                }
                Stands[Slot] = MakeMesh();
                Stands[Slot]->SetCastShadow(false);
            }
            Trees.Upload(Stands[Slot]);
        }
    }
}
