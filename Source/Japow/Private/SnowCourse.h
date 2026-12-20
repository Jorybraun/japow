#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SnowField.h"
#include "SnowCourse.generated.h"

class UProceduralMeshComponent;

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
    UProceduralMeshComponent* MakeMesh();
    void UpdateTile(int32 Index);
    void MakeSurroundings();
    void LightSlope();
};
