#include "SnowCourse.h"
#include "EastPillows.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
constexpr int32 TileSize = 5;
constexpr int32 Rows = 400 / TileSize;
constexpr int32 Columns = 30 / TileSize;
constexpr int32 MountainTile = 8;

FIntPoint MountainCell(double X, double Y)
{
    return FIntPoint(FMath::FloorToInt(X / MountainTile), FMath::FloorToInt(Y / MountainTile));
}

int32 MountainIndex(FIntPoint Cell)
{
    // Include the overscan cells beyond the ridgeline and both lateral limits.
    constexpr int32 Stride = 2 * JapowSim::HokkaidoMountain::HalfWidth / MountainTile + 64;
    return Cell.X * Stride + Cell.Y;
}

JapowSim::HokkaidoMountain LoadMountain()
{
    JapowSim::HokkaidoMountain World;
    TArray<uint8> Bytes;
    const FString Path = FPaths::ProjectContentDir() / TEXT("Mountain/Hokkaido.bin");
    if (!FFileHelper::LoadFileToArray(Bytes, *Path) ||
        !World.LoadBlenderGrid({Bytes.GetData(), static_cast<std::size_t>(Bytes.Num())}))
    {
        UE_LOG(LogTemp, Error, TEXT("Missing or invalid mountain grid %s"), *Path);
        return World;
    }
    UE_LOG(LogTemp, Display, TEXT("JAPOW loaded Blender mountain, %d samples per side"),
        JapowSim::HokkaidoMountain::BlenderSide);
    return World;
}

// Filter only the rendered height change and packing. Read a two-cell margin
// from the field so adjacent tiles agree even when rebuilt on different frames.
TArray<FVector2f> FilterTracks(const JapowSim::SnowField& Field, int32 Index, int32 Steps)
{
    constexpr int32 Radius = 2;
    const int32 Width = Steps + 1;
    const int32 Stride = Width + 2 * Radius;
    TArray<FVector2f> Edits;
    Edits.Reserve(Stride * Stride);
    for (int32 I = -Radius; I <= Steps + Radius; ++I)
    {
        for (int32 J = -Radius; J <= Steps + Radius; ++J)
        {
            const float X = (Index / Columns + double(I) / Steps) * TileSize;
            const float Y = (Index % Columns + double(J) / Steps) * TileSize - 15;
            const auto Snow = Field.Sample(X, Y);
            Edits.Emplace(Snow.surface - Field.Undisturbed(X, Y).surface, Snow.compaction);
        }
    }

    // Separable binomial kernel, one 5 cm cell standard deviation.
    auto Blur = [](const FVector2f* P, int32 Step)
    {
        return (P[-2 * Step] + P[2 * Step] + (P[-Step] + P[Step]) * 4.f + P[0] * 6.f) / 16.f;
    };
    TArray<FVector2f> Across;
    Across.Reserve(Stride * Width);
    for (int32 Row = 0; Row < Stride; ++Row)
    {
        for (int32 Col = 0; Col < Width; ++Col)
        {
            Across.Add(Blur(&Edits[Row * Stride + Col + Radius], 1));
        }
    }
    Edits.Reset();
    for (int32 I = 0; I < Width * Width; ++I)
    {
        Edits.Add(Blur(&Across[I + Radius * Width], Width));
    }
    return Edits;
}

FColor SnowColor(const JapowSim::SnowSample& Snow, ESnowView View,
                 const JapowSim::SnowField& Field, float X, float Y)
{
    float Fraction = 0;
    switch (View)
    {
    case ESnowView::Depth: Fraction = Snow.depth / 1.6f; break;
    case ESnowView::Density: Fraction = Snow.density / 350.f; break;
    case ESnowView::Water: Fraction = Snow.water / 0.1f; break;
    case ESnowView::Compaction: Fraction = Snow.compaction; break;
    default:
    {
        // Cool the downhill face. Use the same metre-wide baseline on both
        // mesh resolutions so adding tracks never moves the crest shading.
        const float Fall = Field.Undisturbed(X - 0.5f, Y).surface - Field.Undisturbed(X + 0.5f, Y).surface;
        if (Field.HasPillows() || Field.Mountain())
        {
            const float Across = Field.Undisturbed(X, Y - 0.5f).surface - Field.Undisturbed(X, Y + 0.5f).surface;
            // Light the approaching ramp, then cut to crimson on steep lee
            // faces. A common slope baseline keeps the bands fixed across LODs.
            const float Lee = Fall - Across * 0.65f;
            const float Light = FMath::SmoothStep(-0.11f, 0.04f, -Lee);
            const float Shadow = FMath::SmoothStep(0.12f, 0.25f, Lee);
            FLinearColor SnowLight = FMath::Lerp(FLinearColor(0.34f, 0.35f, 0.42f),
                FLinearColor(0.87f, 0.84f, 0.80f), Light);
            SnowLight = FMath::Lerp(SnowLight, FLinearColor(0.115f, 0.025f, 0.042f), Shadow);
            if (Field.Mountain() && Field.Mountain()->HasEastPillows() && JapowSim::OverlapsEastPillows(X, Y))
            {
                // Keep the scooped landing bright below the dark stair face.
                const float Pocket = FMath::SmoothStep(0.54f, 1.2f, Fall);
                SnowLight = FMath::Lerp(SnowLight, FLinearColor(0.014f, 0.006f, 0.015f), Pocket);
            }
            // Even the 2 m grid resolves these wind streaks. Wet cover has
            // a more uniform finish, leaving bright dry spray in relief.
            const float Drift = FMath::PerlinNoise2D(FVector2D(X * 0.21, Y * 0.08));
            const float Wet = FMath::Clamp(Snow.water / 0.04f, 0.f, 1.f);
            SnowLight *= FMath::Lerp(0.94f + Drift * 0.16f, 0.81f + Drift * 0.04f, Wet);
            return FMath::Lerp(SnowLight, FLinearColor(0.028f, 0.013f, 0.024f),
                FMath::SmoothStep(0.f, 0.085f, Snow.compaction)).ToFColor(false);
        }
        const float Shade = FMath::SmoothStep(0.f, 0.20f, Fall);
        const FLinearColor Powder = FMath::Lerp(FLinearColor(0.72f, 0.82f, 0.96f),
                                                FLinearColor(0.22f, 0.36f, 0.58f), Shade);
        // A shallow rut needs contrast before the snow is fully packed.
        const float Groove = FMath::SmoothStep(0.f, 0.105f, Snow.compaction);
        return FMath::Lerp(Powder, FLinearColor(0.025f, 0.065f, 0.14f), Groove).ToFColor(false);
    }
    }
    return FMath::Lerp(FLinearColor(0.015f, 0.09f, 0.32f), FLinearColor(1.f, 0.22f, 0.05f),
        FMath::Clamp(Fraction, 0.f, 1.f)).ToFColor(false);
}

// Rectangular patch, with the cross-slope dimension contiguous in memory.
void DrawGrid(UProceduralMeshComponent* Mesh, int32 Width, const TArray<FVector>& Points,
              const TArray<FColor>& Colors, const JapowSim::SnowField* Mountain = nullptr)
{
    const int32 Height = Points.Num() / Width;
    TArray<FVector> Normals;
    Normals.Reserve(Points.Num());
    for (int32 Index = 0; Index < Points.Num(); ++Index)
    {
        const int32 Row = Index / Width;
        const int32 Col = Index % Width;
        if (Mountain && (Row <= 1 || Col <= 1 || Row >= Height - 2 || Col >= Width - 2))
        {
            // Use the same slope on both sides of every tile boundary.
            // The vertical skirt must never enter a surface normal.
            const float X = Points[Index].X * 0.01;
            const float Y = Points[Index].Y * 0.01;
            const float Dx = Mountain->Sample(X + 0.1f, Y).surface - Mountain->Sample(X - 0.1f, Y).surface;
            const float Dy = Mountain->Sample(X, Y + 0.1f).surface - Mountain->Sample(X, Y - 0.1f).surface;
            Normals.Add(FVector(-Dx, -Dy, 0.2).GetSafeNormal());
            continue;
        }
        const FVector Along = Points[Index + (Row < Height - 1 ? Width : 0)]
                            - Points[Index - (Row > 0 ? Width : 0)];
        const FVector Across = Points[Index + (Col < Width - 1 ? 1 : 0)]
                             - Points[Index - (Col > 0 ? 1 : 0)];
        Normals.Add(FVector::CrossProduct(Along, Across).GetSafeNormal());
    }

    const auto* Section = Mesh->GetProcMeshSection(0);
    if (Section && Section->ProcVertexBuffer.Num() == Points.Num())
    {
        Mesh->UpdateMeshSection(0, Points, Normals, {}, Colors, {});
        return;
    }

    TArray<int32> Indices;
    Indices.Reserve((Height - 1) * (Width - 1) * 6);
    for (int32 Row = 0; Row < Height - 1; ++Row)
    {
        for (int32 Col = 0; Col < Width - 1; ++Col)
        {
            const int32 I = Row * Width + Col;
            Indices.Append({I, I + 1, I + Width, I + Width, I + 1, I + Width + 1});
        }
    }
    Mesh->CreateMeshSection(0, Points, Indices, Normals, {}, Colors, {}, false);
}
}

ASnowCourse::ASnowCourse()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Slope")));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(
        TEXT("/Engine/EngineDebugMaterials/VertexColorMaterial.VertexColorMaterial"));
    SnowMaterial = Material.Object;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Spray(
        TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent.Widget3DPassThrough_Translucent"));
    SprayMaterial = Spray.Object;
}

UProceduralMeshComponent* ASnowCourse::MakeMesh()
{
    auto* Mesh = NewObject<UProceduralMeshComponent>(this);
    Mesh->SetupAttachment(RootComponent);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetMaterial(0, SnowMaterial);
    Mesh->RegisterComponent();
    return Mesh;
}

void ASnowCourse::BeginPlay()
{
    Super::BeginPlay();
    if (FParse::Param(FCommandLine::Get(), TEXT("Mountain")))
    {
        Field = MakeUnique<JapowSim::SnowField>(LoadMountain());
        BuildSpray();
        BuildGrove();
        LightSlope();
        return;
    }
    Field = MakeUnique<JapowSim::SnowField>(!FParse::Param(FCommandLine::Get(), TEXT("SnowGym")));
    if (Field->HasPillows())
    {
        BuildSpray();
    }
    for (int32 Index = 0; Index < Rows * Columns; ++Index)
    {
        Tiles.Add(MakeMesh());
        UpdateTile(Index);
    }
    MakeSurroundings();
    if (Field->HasPillows())
    {
        BuildGrove();
    }
    LightSlope();
}

void ASnowCourse::ResetSnow(bool bWet, float DepthScale)
{
    Field->Reset(bWet, DepthScale);
    Dirty.Reset();
    Detailed.Reset();
    if (IsMountain())
    {
        Resolutions.Reset();
        ChangedCells.Reset();
        return;
    }
    for (int32 Index = 0; Index < Tiles.Num(); ++Index)
    {
        UpdateTile(Index);
    }
}

void ASnowCourse::CycleView()
{
    View = static_cast<ESnowView>((static_cast<int32>(View) + 1) % static_cast<int32>(ESnowView::Count));
    if (IsMountain())
    {
        Resolutions.Reset();
        StreamMountain(FVector2D(Centre.X * MountainTile, Centre.Y * MountainTile));
        return;
    }
    for (int32 Index = 0; Index < Tiles.Num(); ++Index)
    {
        UpdateTile(Index);
    }
}

FVector ASnowCourse::WorldPoint(const FVector& Point) const
{
    return GetActorTransform().TransformPosition(Point * 100.0);
}

JapowSim::SnowSample ASnowCourse::Sample(const FVector2D& Position) const
{
    return Field->Sample(Position.X, Position.Y);
}

void ASnowCourse::MarkTrack(const FVector2D& Position)
{
    // Include neighbouring tiles when a berm straddles a seam.
    for (double X : {Position.X - 0.5, Position.X + 0.5})
    {
        for (double Y : {Position.Y - 0.5, Position.Y + 0.5})
        {
            if (IsMountain())
            {
                const FIntPoint Cell = MountainCell(X, Y);
                Detailed.Add(MountainIndex(Cell));
                ChangedCells.Add(Cell);
                continue;
            }
            const int32 Row = FMath::Clamp(FMath::FloorToInt(X / TileSize), 0, Rows - 1);
            const int32 Col = FMath::Clamp(FMath::FloorToInt((Y + 15) / TileSize), 0, Columns - 1);
            Dirty.Add(Row * Columns + Col);
        }
    }
}

void ASnowCourse::FlushTracks()
{
    for (int32 Index : Dirty)
    {
        Detailed.Add(Index);
        UpdateTile(Index);
    }
    Dirty.Reset();
}

void ASnowCourse::StreamMountain(const FVector2D& Position)
{
    if (!IsMountain())
    {
        return;
    }
    const FIntPoint Next = MountainCell(Position.X, Position.Y);
    const bool bImmediate = Resolutions.IsEmpty() || FMath::Abs(Centre.X - Next.X) > 1 ||
                            FMath::Abs(Centre.Y - Next.Y) > 1;
    Skyline->SetRelativeLocation(FVector(Position.X, Position.Y, Field->Undisturbed(Position.X, Position.Y).surface) * 100.);
    if (Centre != Next || Resolutions.IsEmpty())
    {
        // Recycle only the cells that fell out of the window. A returning
        // tile reads its old tracks directly from the persistent snowfield.
        constexpr int32 Radius = 15;
        const bool bEastPillows = Field->Mountain()->HasEastPillows();
        TArray<int32> Free;
        for (auto It = MountainTiles.CreateIterator(); It; ++It)
        {
            const FIntPoint D = It.Key() - Next;
            if (FMath::Max(FMath::Abs(D.X), FMath::Abs(D.Y)) > Radius)
            {
                Free.Add(It.Value());
                Resolutions.Remove(It.Key());
                PendingDetail.Remove(It.Key());
                It.RemoveCurrent();
            }
        }
        for (int32 I = -Radius; I <= Radius; ++I)
        {
            for (int32 J = -Radius; J <= Radius; ++J)
            {
                const FIntPoint Cell = Next + FIntPoint(I, J);
                const int32 Ring = FMath::Max(FMath::Abs(I), FMath::Abs(J));
                // An 11 cm groove at y=0.25 falls between all samples at
                // 50 cm spacing. Preserve the near grid on every edited cell,
                // including when it streams back into the outermost ring.
                const bool bDetailed = Ring <= 1 || Detailed.Contains(MountainIndex(Cell));
                int32 Steps = bDetailed ? 80 : Ring <= 4 ? 16 : Ring <= 8 ? 8 : 4;
                // Keep the round rims and the narrow gaps visible from the
                // approach. Both strides are multiples of the 10 cm near grid.
                if (!bDetailed && bEastPillows &&
                    JapowSim::OverlapsEastPillows(Cell.X * MountainTile, Cell.Y * MountainTile, MountainTile))
                {
                    Steps = Ring <= 4 ? 40 : 20;
                }
                const bool bNew = !MountainTiles.Contains(Cell);
                if (bNew)
                {
                    MountainTiles.Add(Cell, Free.IsEmpty() ? Tiles.Add(MakeMesh()) : Free.Pop());
                }
                if (Steps != Resolutions.FindRef(Cell))
                {
                    Resolutions.Add(Cell, Steps);
                    if (bImmediate || bNew || Ring <= 1)
                    {
                        ChangedCells.Add(Cell);
                    }
                    else
                    {
                        // A previous mesh already covers the cell. Refine
                        // or simplify it over the following frames.
                        PendingDetail.Add(Cell);
                    }
                }
            }
        }
        Centre = Next;
    }
    UpdateGlade(FVector2D(Next.X + .5, Next.Y + .5) * MountainTile, bImmediate);
    int32 Budget = 8;
    for (auto It = PendingDetail.CreateIterator(); It && (bImmediate || Budget > 0); ++It)
    {
        ChangedCells.Add(*It);
        Budget -= Resolutions.FindChecked(*It) >= 40 ? 4 : 1;
        It.RemoveCurrent();
    }
    for (FIntPoint Cell : ChangedCells)
    {
        PendingDetail.Remove(Cell);
        if (const int32* Index = MountainTiles.Find(Cell))
        {
            UpdateMountainTile(Cell, Tiles[*Index], Resolutions.FindChecked(Cell));
        }
    }
    ChangedCells.Reset();
}

void ASnowCourse::UpdateMountainTile(FIntPoint Cell, UProceduralMeshComponent* Mesh, int32 Steps)
{
    // A narrow vertical skirt hides the gaps between different grid spacings.
    const int32 Width = Steps + 3;
    TArray<FVector> Points;
    TArray<FColor> Colors;
    Points.Reserve(Width * Width);
    Colors.Reserve(Width * Width);
    for (int32 I = -1; I <= Steps + 1; ++I)
    {
        const float X = Cell.X * MountainTile + MountainTile * FMath::Clamp(I, 0, Steps) / float(Steps);
        for (int32 J = -1; J <= Steps + 1; ++J)
        {
            const float Y = Cell.Y * MountainTile + MountainTile * FMath::Clamp(J, 0, Steps) / float(Steps);
            const auto Snow = Field->Sample(X, Y);
            const bool bSkirt = I < 0 || I > Steps || J < 0 || J > Steps;
            Points.Add(FVector(X, Y, Snow.surface - (bSkirt ? 0.65 : 0.)) * 100.);
            Colors.Add(SnowColor(Snow, View, *Field, X, Y));
        }
    }
    DrawGrid(Mesh, Width, Points, Colors, Field.Get());
    UpdateCornice(Mesh, Cell.X * MountainTile, Cell.Y * MountainTile, Detailed.Contains(MountainIndex(Cell)));
}

void ASnowCourse::UpdateTile(int32 Index)
{
    // Only tiles that have been skied need the full 5 cm contact grid.
    const bool bDetailed = Detailed.Contains(Index);
    const int32 Steps = bDetailed ? 100 : 25;
    TArray<FVector2f> Tracks;
    if (bDetailed && View == ESnowView::Natural)
    {
        Tracks = FilterTracks(*Field, Index, Steps);
    }
    TArray<FVector> Points;
    TArray<FColor> Colors;
    Points.Reserve((Steps + 1) * (Steps + 1));
    Colors.Reserve((Steps + 1) * (Steps + 1));
    for (int32 I = 0; I <= Steps; ++I)
    {
        for (int32 J = 0; J <= Steps; ++J)
        {
            const double X = (Index / Columns + double(I) / Steps) * TileSize;
            const double Y = (Index % Columns + double(J) / Steps) * TileSize - 15;
            auto Snow = Tracks.IsEmpty() ? Field->Sample(X, Y) : Field->Undisturbed(X, Y);
            if (!Tracks.IsEmpty())
            {
                const FVector2f& Edit = Tracks[I * (Steps + 1) + J];
                Snow.surface += Edit.X;
                Snow.compaction = Edit.Y;
            }
            Points.Add(FVector(X, Y, Snow.surface) * 100.);
            Colors.Add(SnowColor(Snow, View, *Field, X, Y));
        }
    }
    DrawGrid(Tiles[Index], Steps + 1, Points, Colors);
}

void ASnowCourse::MakeSurroundings()
{
    // Banks framing the test strip. Continue past the runout so the camera sees a valley.
    for (int Side : {-1, 1})
    {
        TArray<FVector> Points;
        TArray<FColor> Colors;
        for (int Row = -10; Row <= 230; ++Row)
        {
            const float X = Row * 2.f;
            for (int Col = 0; Col <= 35; ++Col)
            {
                const float Offset = (Side > 0 ? Col : 35 - Col) * 2.f;
                const float Y = Side * (14.8f + Offset);
                const float Edge = Field->Sample(FMath::Clamp(X, 0.f, 400.f), Side * 15.f).surface;
                const float Relief = FMath::PerlinNoise2D(FVector2D(X * 0.044, Y * 0.097));
                const float Height = Edge - 0.25f + Offset * (0.34f + Relief * 0.63f);
                Points.Add(FVector(X, Y, Height) * 100.);
                Colors.Add(Relief > 0.32f && Offset > 5 ? FColor(65, 78, 98) : FColor(195, 215, 244));
            }
        }
        DrawGrid(MakeMesh(), 36, Points, Colors);
    }

    TArray<FVector> Points;
    TArray<FColor> Colors;
    for (int Row = 0; Row < 50; ++Row)
    {
        const float X = 400.f + Row * 10.f;
        for (int Col = -100; Col <= 100; ++Col)
        {
            const float Y = Col * 10.f;
            const float Relief = FMath::PerlinNoise2D(FVector2D(X / 92.f, Y / 85.f));
            const float Height = -1.f + Row * (4.8f + 3.1f * Relief);
            Points.Add(FVector(X, Y, Height) * 100.);
            Colors.Add(FColor(142, 165, 195));
        }
    }
    DrawGrid(MakeMesh(), 201, Points, Colors);
}

void ASnowCourse::LightSlope()
{
    auto AddLight = [this](FRotator Direction, FLinearColor Color, float Intensity, bool bShadows)
    {
        auto* Light = NewObject<UDirectionalLightComponent>(this);
        Light->SetWorldRotation(Direction);
        Light->SetLightColor(Color);
        Light->SetIntensity(Intensity);
        Light->SetCastShadows(bShadows);
        Light->SetForwardShadingPriority(bShadows ? 1 : 0);
        Light->RegisterComponent();
    };
    AddLight(FRotator(-39, 68, 0), FLinearColor(1, 0.87f, 0.73f), 3.5f, true);
    AddLight(FRotator(-65, -100, 0), FLinearColor(0.53f, 0.72f, 1), 0.85f, false);
    auto* Haze = NewObject<UExponentialHeightFogComponent>(this);
    Haze->SetFogInscatteringColor(FLinearColor(0.67f, 0.78f, 0.93f));
    Haze->SetFogDensity(0.036f);
    Haze->SetFogHeightFalloff(0.06f);
    if (Field->HasPillows() || IsMountain())
    {
        Haze->SetFogInscatteringColor(FLinearColor(0.54f, 0.33f, 0.39f));
        Haze->SetFogDensity(0.012f);
        Haze->SetFogHeightFalloff(0.015f);
    }
    Haze->RegisterComponent();
}
