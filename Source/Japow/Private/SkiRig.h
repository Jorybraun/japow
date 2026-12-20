#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "SkiRig.generated.h"

namespace JapowSim { struct SkiMotion; }

// Lightweight articulated stand-in for measuring stance, clearance and turn timing.
UCLASS()
class USkiRig : public USceneComponent
{
    GENERATED_BODY()

public:
    void Build();
    void Pose(const JapowSim::SkiMotion& Motion, float LeftHeight, float RightHeight);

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
    };
    FLegSide Sides[2]{};
    UStaticMeshComponent* Shell = nullptr;
    UStaticMeshComponent* Pack = nullptr;
    UStaticMeshComponent* Hood = nullptr;
    UStaticMeshComponent* Helmet = nullptr;
    UStaticMeshComponent* Strap = nullptr;
};
