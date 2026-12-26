#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SnowField.h"
#include "SnowCourse.generated.h"

class UProceduralMeshComponent;
namespace JapowSim { struct SkiMotion; }

enum class ESnowView : uint8 { Natural, Depth, Density, Water, Compaction, Count };

// Coordinates in the field are metres along and across the hill, then height normal to it.
UCLASS()
class ASnowCourse : public AActor
{
    GENERATED_BODY()

public:
    ASnowCourse();
    void BeginPlay() override;
    void ResetSnow(bool bWet, float DepthScale);
    void CycleView();
    JapowSim::SnowField& Snow() { return *Field; }
    void MarkTrack(const FVector2D& Position);
    void FlushTracks();
    void StreamMountain(const FVector2D& Position);
    bool IsMountain() const { return Field && Field->Mountain(); }
    void AdvanceSpray(const JapowSim::SkiMotion& Motion, float Dt);
    void DrawSpray(const FVector& CameraRight, const FVector& CameraUp, const FVector& CameraLocation);
    void ClearSpray();
    FVector WorldPoint(const FVector& Point) const;
    JapowSim::SnowSample Sample(const FVector2D& Position) const;
    ESnowView View = ESnowView::Natural;

private:
    TUniquePtr<JapowSim::SnowField> Field;
    UPROPERTY()
    TObjectPtr<UMaterialInterface> SnowMaterial;
    UPROPERTY()
    TArray<TObjectPtr<UProceduralMeshComponent>> Tiles;
    TSet<int32> Dirty;
    TSet<int32> Detailed;
    struct FPuff
    {
        FVector Point;
        FVector Velocity;
        float Age;
        float Lifetime;
        float Radius;
    };
    UPROPERTY()
    TObjectPtr<UProceduralMeshComponent> Plume;
    TArray<FPuff> Puffs;
    UPROPERTY()
    TObjectPtr<UMaterialInterface> SprayMaterial;
    FRandomStream MistRandom{1977};
    void BuildGrove();
    void UpdateCornice(UProceduralMeshComponent* Mesh, int X, int Y, bool bTracked);
    void UpdateGlade(const FVector2D& Position, bool bImmediate);
    void UpdateMountainTile(FIntPoint Cell, UProceduralMeshComponent* Mesh, int32 Steps);
    TMap<FIntPoint, int32> MountainTiles;
    TMap<FIntPoint, int32> Resolutions;
    TSet<FIntPoint> ChangedCells;
    TSet<FIntPoint> PendingDetail;
    FIntPoint Centre = FIntPoint(-1000, -1000);
    UPROPERTY()
    TArray<TObjectPtr<UProceduralMeshComponent>> Stands;
    TArray<FIntVector> StandKeys; // mountain cell X/Y and mesh LOD
    UPROPERTY()
    TObjectPtr<UProceduralMeshComponent> Skyline;
    void BuildSpray();
    UProceduralMeshComponent* MakeMesh();
    void UpdateTile(int32 Index);
    void MakeSurroundings();
    void LightSlope();
};
