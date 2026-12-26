#include "SnowGym.h"
#include "SkiRig.h"
#include "SnowCourse.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

void ASnowSkier::BeginLesson(bool bJump, bool bDemo)
{
    if (!SavedSnow)
    {
        // Keep the course actor, streamed meshes and lights. Park the original
        // field (including tracks) and skier tuning until free skiing resumes.
        SavedRun = Run;
        SavedStyle = Style;
        bSavedWet = bWet;
        SavedSnow = MakeUnique<JapowSim::SnowField>(MoveTemp(Course->Snow()));
        Course->Snow() = JapowSim::SnowField(*SavedSnow->Mountain());
        bWet = false;
    }
    Course->ResetSnow(false, 1.f);
    JapowSim::AirStyle Approach;
    if (!School.Prepare(bJump, Course->Snow(), Run, Approach))
    {
        UE_LOG(LogTemp, Warning, TEXT("Powder School could not locate a sustained takeoff on this mountain"));
        ExitSchool();
        return;
    }
    bWatching = bDemo;
    if (bDemo) Run.ToggleMovement(Course->Snow());
    SchoolInput = {};
    ResetView(Approach);
    if (!CoachRig)
    {
        CoachRig = NewObject<USkiRig>(this);
        CoachRig->SetupAttachment(RootComponent);
        CoachRig->SetAbsolute(true, true, false);
        CoachRig->RegisterComponent();
        CoachRig->Build(true);
        // Build creates private dynamic materials for this rig. Desaturate
        // only the ghost and keep the player's crimson kit intact.
        for (USceneComponent* Part : CoachRig->GetAttachChildren())
        {
            if (auto* Mesh = Cast<UStaticMeshComponent>(Part))
            {
                Mesh->SetCastShadow(false);
                for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
                {
                    if (auto* Dye = Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(Slot)))
                    {
                        Dye->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.36f, 0.53f, 0.68f));
                    }
                }
            }
        }
    }
    PoseCoach();
    CoachRig->SetVisibility(true, true);
}

void ASnowSkier::PoseCoach()
{
    const auto& Frame = School.ghost[School.tick + School.Lead];
    const auto& M = Frame.motion;
    const float Surface = Course->Snow().Undisturbed(M.x, M.y).surface;
    CoachRig->SetWorldLocationAndRotation(Course->WorldPoint(FVector(M.x, M.y, Surface)),
                                          Course->GetActorRotation());
    CoachRig->Pose(M, M.skis[0].height - Surface, M.skis[1].height - Surface, Frame.style);
}

void ASnowSkier::ExitSchool()
{
    if (CoachRig) CoachRig->SetVisibility(false, true);
    // Invalidate the practice mesh cache before restoring the edited field.
    bWet = bSavedWet;
    Course->ResetSnow(bWet, DepthScale);
    Course->Snow() = MoveTemp(*SavedSnow);
    SavedSnow.Reset();
    Run = SavedRun;
    School = {};
    bSchoolSelected = false;
    bWatching = false;
    ResetView(SavedStyle);
}

void ASnowSkier::SchoolKeys(APlayerController& Player)
{
    auto Pressed = [&Player](FKey Key, FKey Pad)
    {
        return Player.WasInputKeyJustPressed(Key) || Player.WasInputKeyJustPressed(Pad);
    };
    if (Pressed(EKeys::BackSpace, EKeys::Gamepad_FaceButton_Right))
    {
        ExitSchool();
    }
    else if (Pressed(EKeys::P, EKeys::Gamepad_FaceButton_Left))
    {
        BeginLesson(!School.jump, true);
    }
    else if (Pressed(EKeys::V, EKeys::Gamepad_DPad_Up))
    {
        BeginLesson(School.jump, true);
    }
    else if (Pressed(EKeys::R, EKeys::Gamepad_FaceButton_Top))
    {
        BeginLesson(School.jump, false);
    }
    else if (Pressed(EKeys::Enter, EKeys::Gamepad_FaceButton_Bottom) ||
             (!Run.moving && Player.WasInputKeyJustPressed(EKeys::LeftMouseButton)))
    {
        if (School.Done()) BeginLesson(School.jump, false);
        if (SavedSnow) Run.ToggleMovement(Course->Snow());
    }
}

void ASnowSkier::TickSchool(APlayerController& Player, float DeltaSeconds)
{
    SchoolInput = Controls(Player);
    AirInput.shifty = SchoolInput.sweep;
    AirInput.leftGrab = Player.IsInputKeyDown(EKeys::Q) ? 1.f :
        Player.GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis);
    AirInput.rightGrab = Player.IsInputKeyDown(EKeys::E) ? 1.f :
        Player.GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis);
    AirInput.cancel = SchoolInput.brake > 0.f;
    if (!Run.moving) return;

    // Slow the lesson clock, never the solver or the rest of the world.
    Accumulator += FMath::Min(DeltaSeconds, 0.125f) * School.Rate();
    while (Accumulator >= School.StepSeconds && Run.moving)
    {
        if (bWatching)
        {
            SchoolInput = School.Target(School.tick);
            AirInput = {0.f, SchoolInput.flex, SchoolInput.edge};
        }
        Step(SchoolInput);
        School.Observe(SchoolInput, AirInput, Run.motion, Style);
        Accumulator -= School.StepSeconds;
        if (School.Done()) Run.moving = false;
    }
    Course->FlushTracks();
    UpdatePose();
    PoseCoach();
}
