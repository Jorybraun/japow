#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "SkiRigPose.h"
#include "SkiRig.generated.h"

namespace JapowSim { struct SkiMotion; struct AirStyle; }

// Articulate the Blender pieces from the solved hip, boots, grips and pole tips.
UCLASS()
class USkiRig : public USceneComponent
{
    GENERATED_BODY()

public:
    void Build(bool bOtter);
    void Pose(const JapowSim::SkiMotion& Motion, float LeftHeight, float RightHeight,
              const JapowSim::AirStyle& Style);

private:
    struct FLegSide
    {
        UStaticMeshComponent* Ski;
        UStaticMeshComponent* Shovel;
        UStaticMeshComponent* Boot;
        UStaticMeshComponent* Shin;
        UStaticMeshComponent* Thigh;
        UStaticMeshComponent* Arm;
        UStaticMeshComponent* Forearm;
        UStaticMeshComponent* Glove;
        UStaticMeshComponent* Pole;
        UStaticMeshComponent* Basket;
        bool bBootMesh = false;
        bool bMittenMesh = false;
    };
    JapowSim::SkiRigTiming Timing;
    FLegSide Sides[2]{};
    UStaticMeshComponent* Shell = nullptr;
    UStaticMeshComponent* Pack = nullptr;
    UStaticMeshComponent* Hood = nullptr;
    UStaticMeshComponent* Tail = nullptr;
    UStaticMeshComponent* HeadMesh = nullptr;
    UStaticMeshComponent* Strap = nullptr;
};
