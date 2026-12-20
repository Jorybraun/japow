#include "SnowCourse.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
constexpr int32 TileSize = 5;
constexpr int32 Rows = 400 / TileSize;
constexpr int32 Columns = 30 / TileSize;

FColor SnowColor(const JapowSim::SnowSample& Snow, ESnowView View)
{
    float Fraction = 0;
    switch (View)
    {
    case ESnowView::Depth: Fraction = Snow.depth / 1.6f; break;
    case ESnowView::Density: Fraction = Snow.density / 350.f; break;
    case ESnowView::Water: Fraction = Snow.water / 0.1f; break;
    case ESnowView::Compaction: Fraction = Snow.compaction; break;
    default:
        // A shallow packed groove needs contrast even when it faces the sun.
        return FMath::Lerp(FLinearColor(0.72f, 0.82f, 0.96f), FLinearColor(0.08f, 0.15f, 0.27f),
                           FMath::Min(1.f, 6.f * Snow.compaction)).ToFColor(false);
    }
    return FMath::Lerp(FLinearColor(0.015f, 0.09f, 0.32f), FLinearColor(1.f, 0.22f, 0.05f),
        FMath::Clamp(Fraction, 0.f, 1.f)).ToFColor(false);
}

// Rectangular patch, with the cross-slope dimension contiguous in memory.
void DrawGrid(UProceduralMeshComponent* Mesh, int32 Width, const TArray<FVector>& Points,
              const TArray<FColor>& Colors)
{
    const int32 Height = Points.Num() / Width;
    TArray<FVector> Normals;
    Normals.Reserve(Points.Num());
    for (int32 Index = 0; Index < Points.Num(); ++Index)
    {
        const int32 Row = Index / Width;
        const int32 Col = Index % Width;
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
    Field = MakeUnique<JapowSim::SnowField>(FParse::Param(FCommandLine::Get(), TEXT("Pillows")));
    BuildSpray();
    for (int32 Index = 0; Index < Rows * Columns; ++Index)
    {
        Tiles.Add(MakeMesh());
        UpdateTile(Index);
    }
    MakeSurroundings();
    LightSlope();
}

void ASnowCourse::ResetSnow(bool bWet, float DepthScale)
{
    Field->Reset(bWet, DepthScale);
    Dirty.Reset();
    Detailed.Reset();
    for (int32 Index = 0; Index < Tiles.Num(); ++Index)
    {
        UpdateTile(Index);
    }
}

void ASnowCourse::CycleView()
{
    View = static_cast<ESnowView>((static_cast<int32>(View) + 1) % static_cast<int32>(ESnowView::Count));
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

void ASnowCourse::UpdateTile(int32 Index)
{
    // Only tiles that have been skied need the full 5 cm contact grid.
    const int32 Steps = Detailed.Contains(Index) ? 100 : 25;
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
            const auto Snow = Field->Sample(X, Y);
            Points.Add(FVector(X, Y, Snow.surface) * 100.);
            FColor Color = SnowColor(Snow, View);
            if (Field->HasPillows() && View == ESnowView::Natural && X >= 25 && X <= 46 && FMath::Abs(Y) <= 4)
            {
                // Shade the downhill lip from the undisturbed profile. This
                // keeps the lighting continuous across mesh detail changes.
                const float Fall = Field->Undisturbed(X - 0.1, Y).surface
                                 - Field->Undisturbed(X + 0.1, Y).surface;
                const float Side = Field->Undisturbed(X, Y - 0.1).surface
                                 - Field->Undisturbed(X, Y + 0.1).surface;
                const float Shade = FMath::Clamp(7.f * Fall + 3.5f * Side, 0.f, 0.9f);
                Color = FMath::Lerp(FLinearColor::FromSRGBColor(Color),
                                    FLinearColor(0.025f, 0.065f, 0.14f), Shade).ToFColor(true);
            }
            Colors.Add(Color);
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
    Haze->RegisterComponent();
}
