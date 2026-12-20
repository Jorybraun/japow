#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "SnowRun.h"
#include "FilmerFollow.h"
#include "AirStyle.h"
#include "SnowGym.generated.h"

class ASnowCourse;
class USkiRig;
class UCameraComponent;

UCLASS()
class ASnowGymMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ASnowGymMode();
    void RestartPlayer(AController* Player) override;
};

UCLASS()
class ASnowGymHUD : public AHUD
{
    GENERATED_BODY()

public:
    void DrawHUD() override;
};

UCLASS()
class ASnowSkier : public APawn
{
    GENERATED_BODY()

public:
    ASnowSkier();
    void BeginPlay() override;
    void Tick(float DeltaSeconds) override;

private:
    friend class ASnowGymHUD;

    UPROPERTY()
    TObjectPtr<USkiRig> Rig;
    UPROPERTY()
    TObjectPtr<UCameraComponent> Camera;
    UPROPERTY()
    TObjectPtr<ASnowCourse> Course;

    JapowSim::SnowRun Run;
    void Step(const JapowSim::SkiInput& Input);
    void UpdatePose(float DeltaSeconds);
    void ReturnToTop();
    void ResetView();
    void HandleKeys(APlayerController& Player);
    JapowSim::SkiInput Controls(APlayerController& Player) const;
    void WriteState() const;
    float& Parameter(int Index);
    FString SettingsText();

    bool bDebug = false;
    bool bWet = false;
    int32 DropIndex = 0;
    int Selected = 0;
    float DepthScale = 1.f;
    float Accumulator = 0.f;
    float StateTimer = 0.f;
    JapowSim::FilmerFollow Filmer;
    JapowSim::AirStyle Style;
    JapowSim::AirStyleInput AirInput;
    UPROPERTY()
    TObjectPtr<class UPowderAudio> SkiAudio;
};
