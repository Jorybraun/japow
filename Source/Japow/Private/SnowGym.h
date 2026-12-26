#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "SnowRun.h"
#include "FilmerFollow.h"
#include "AirStyle.h"
#include "PowderSchool.h"
#include "SnowGym.generated.h"

class ASnowCourse;
class ASnowSkier;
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

private:
    void DrawSchool(const ASnowSkier& Skier);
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
    UPROPERTY()
    TObjectPtr<USkiRig> CoachRig;

    bool bSchoolSelected = false;
    bool bWatching = false;
    bool bSavedWet = false;
    TUniquePtr<JapowSim::SnowField> SavedSnow;
    JapowSim::SnowRun SavedRun;
    JapowSim::AirStyle SavedStyle;
    JapowSim::PowderSchool School;
    JapowSim::SkiInput SchoolInput;
    void BeginLesson(bool bJump, bool bDemo);
    void ExitSchool();
    void SchoolKeys(APlayerController& Player);
    void TickSchool(APlayerController& Player, float DeltaSeconds);
    void PoseCoach();

    JapowSim::SnowRun Run;
    void Step(const JapowSim::SkiInput& Input);
    void UpdatePose();
    void UpdateCamera(float DeltaSeconds, JapowSim::FilmerFollow::Look Look);
    void ReturnToTop();
    void ResetView(const JapowSim::AirStyle& InitialStyle = {});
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
