#include "SnowGym.h"
#include "SkiRig.h"
#include "PowderAudio.h"
#include "SnowCourse.h"
#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "LineCheck.h"

namespace
{
struct FDrop
{
    const TCHAR* Name;
    float X, Y;
};

constexpr FDrop Drops[] = {
    {TEXT("Summit Ridge"), 4.f, 0.f},
    {TEXT("North Bowl"), 268.f, -160.f},
    {TEXT("East Pillows"), 348.f, 360.f},
    {TEXT("Birch Glade"), 1428.f, -30.f},
    {TEXT("Village Traverse"), 2888.f, -1080.f}
};

constexpr float PhysicsStep = 1.f / 120.f;
const TCHAR* const Settings[] = {
    TEXT("Snow depth"), TEXT("Planing lift"), TEXT("Sink damping"),
    TEXT("Lateral drag"), TEXT("Turn rebound"), TEXT("Tip dive threshold")
};
constexpr int SettingCount = UE_ARRAY_COUNT(Settings);
const TCHAR* const Views[] = {
    TEXT("Snow"), TEXT("Depth"), TEXT("Density"), TEXT("Liquid water"), TEXT("Compression")
};
}

ASnowGymMode::ASnowGymMode()
{
    DefaultPawnClass = ASnowSkier::StaticClass();
    HUDClass = ASnowGymHUD::StaticClass();
}

void ASnowGymMode::RestartPlayer(AController* Player)
{
    RestartPlayerAtTransform(Player, FTransform::Identity);
}

ASnowSkier::ASnowSkier()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Skier")));
    SkiAudio = CreateDefaultSubobject<UPowderAudio>(TEXT("SkiAudio"));
    SkiAudio->SetupAttachment(RootComponent);
    Rig = CreateDefaultSubobject<USkiRig>(TEXT("Rig"));
    Rig->SetupAttachment(RootComponent);
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Follow"));
    Camera->SetupAttachment(RootComponent);
    Camera->SetAbsolute(true, true, false);
    Camera->bConstrainAspectRatio = false;
}

void ASnowSkier::BeginPlay()
{
    Super::BeginPlay();
    Course = GetWorld()->SpawnActor<ASnowCourse>(FVector::ZeroVector, FRotator(-24, 0, 0));
    Rig->Build(Course->Snow().HasPillows() || Course->IsMountain());
#if !UE_BUILD_SHIPPING
    float TimeScale = 1;
    if (FParse::Value(FCommandLine::Get(), TEXT("SkiSpeed="), TimeScale))
    {
        UGameplayStatics::SetGlobalTimeDilation(this, FMath::Clamp(TimeScale, 0.1f, 1.f));
    }
#endif
    if (Course->IsMountain() && FParse::Param(FCommandLine::Get(), TEXT("EastPillows")))
    {
        DropIndex = 2;
    }
    ReturnToTop();
}

void ASnowSkier::Step(const JapowSim::SkiInput& Input)
{
    Run.Advance(PhysicsStep, Input, Course->Snow());
    const auto& Motion = Run.motion;
    SkiAudio->Advance(Motion, Course->Snow(), PhysicsStep);
    Style.Step(PhysicsStep, Motion, AirInput);
    Course->AdvanceSpray(Motion, PhysicsStep);
    if (Run.enteredTrack)
    {
        UE_LOG(LogTemp, Display, TEXT("JAPOW existing track ahead at %.2f m"), Motion.x);
    }
    if (Run.plantedThisStep)
    {
        Course->MarkTrack(FVector2D(Motion.pole.x, Motion.pole.y));
        UE_LOG(LogTemp, Display, TEXT("JAPOW pole %d at %.2f m, %.1f N"), Motion.pole.side, Motion.x, Motion.pole.support);
    }
    for (int32 Side = 0; Side < 2; ++Side)
    {
        if (Run.stampedThisStep[Side])
        {
            const auto& Ski = Motion.skis[Side];
            Course->MarkTrack(FVector2D(Motion.x + Ski.offsetX, Motion.y + Ski.offsetY));
        }
    }
}

void ASnowSkier::UpdatePose()
{
    const auto& Motion = Run.motion;
    Course->StreamMountain(FVector2D(Motion.x, Motion.y));
    const float Mid = Course->Sample(FVector2D(Motion.x, Motion.y)).surface;
    const FVector Pivot(Motion.x, Motion.y, Mid);
    SetActorLocationAndRotation(Course->WorldPoint(Pivot), Course->GetActorRotation());
    Rig->Pose(Motion, Motion.skis[0].height - Mid, Motion.skis[1].height - Mid, Style);
}

void ASnowSkier::UpdateCamera(float DeltaSeconds, JapowSim::FilmerFollow::Look Look)
{
    const auto Shot = Filmer.Update(Run.motion, Course->Snow(), DeltaSeconds, Look);
    const FVector Eye = Course->WorldPoint(FVector(Shot.eye.x, Shot.eye.y, Shot.eye.z));
    const FVector Target = Course->WorldPoint(FVector(Shot.target.x, Shot.target.y, Shot.target.z));
    FRotator View = (Target - Eye).Rotation();
    View.Roll = Shot.rollDegrees;
    Camera->SetWorldLocationAndRotation(Eye, View);
    Camera->SetFieldOfView(Shot.fovDegrees);
    Course->DrawSpray(Camera->GetRightVector(), Camera->GetUpVector(), Eye);
}

JapowSim::SkiInput ASnowSkier::Controls(APlayerController& Player) const
{
    auto Axis = [&Player](FKey Analog, FKey Negative, FKey Positive)
    {
        const float Value = Player.GetInputAnalogKeyState(Analog);
        const float Stick = FMath::Sign(Value) * FMath::Max(0.f, FMath::Abs(Value) - 0.12f) / 0.88f;
        return FMath::Clamp(Stick + Player.IsInputKeyDown(Positive) - Player.IsInputKeyDown(Negative), -1.f, 1.f);
    };
    JapowSim::SkiInput Input;
    Input.steer = Axis(EKeys::Gamepad_LeftX, EKeys::A, EKeys::D);
    Input.aft = -Axis(EKeys::Gamepad_LeftY, EKeys::S, EKeys::W);
    const float Left = Player.GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis);
    const float Right = Player.GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis);
    const bool FullFlex = Player.IsInputKeyDown(EKeys::LeftControl) || Player.IsInputKeyDown(EKeys::RightControl);
    Input.SetTriggers(Left, Right, Player.IsInputKeyDown(EKeys::LeftShift), FullFlex);
    Input.brake = Player.IsInputKeyDown(EKeys::SpaceBar) ? 1.f : 0.f;
    const float Sweep = Player.GetInputAnalogKeyState(EKeys::Gamepad_RightX);
    const float Pressure = -Player.GetInputAnalogKeyState(EKeys::Gamepad_RightY);
    Input.sweep = FMath::Sign(Sweep) * FMath::Clamp((FMath::Abs(Sweep) - 0.12f) / 0.88f, 0.f, 1.f);
    Input.pressure = FMath::Sign(Pressure) * FMath::Clamp((FMath::Abs(Pressure) - 0.12f) / 0.88f, 0.f, 1.f);
    return Input;
}

float& ASnowSkier::Parameter(int Index)
{
    switch (Index)
    {
    case 1: return Run.motion.planingLift;
    case 2: return Run.motion.sinkDamping;
    case 3: return Run.motion.lateralDrag;
    case 4: return Run.motion.turnRebound;
    case 5: return Run.motion.tipDiveThreshold;
    default: return DepthScale;
    }
}

FString ASnowSkier::SettingsText()
{
    FString Values = bWet ? TEXT("Heavy Wet") : TEXT("Champagne");
    for (int I = 0; I < SettingCount; ++I)
    {
        Values += FString::Printf(TEXT("\n%s %.2f"), Settings[I], Parameter(I));
    }
    return Values;
}

void ASnowSkier::ReturnToTop()
{
    const FDrop& Drop = Drops[DropIndex];
    Run.Begin(Course->Snow(), Drop.X, Drop.Y);
    ResetView();
}

void ASnowSkier::ResetView(const JapowSim::AirStyle& InitialStyle)
{
    Course->ClearSpray();
    Style = InitialStyle;
    AirInput = {};
    SkiAudio->UpdatePlayback(false);
    Accumulator = 0;
    UpdatePose();
    UpdateCamera(0.f, {});
}

void ASnowSkier::HandleKeys(APlayerController& Player)
{
    if (SavedSnow)
    {
        SchoolKeys(Player);
        return;
    }
    auto Pressed = [&Player](FKey Key, FKey Pad)
    {
        return Player.WasInputKeyJustPressed(Key) || Player.WasInputKeyJustPressed(Pad);
    };
#if !UE_BUILD_SHIPPING
    if (Pressed(EKeys::F5, EKeys::Gamepad_Special_Left))
    {
        bDebug = !bDebug;
        bSchoolSelected = false;
    }
#endif
    if (!bDebug && !Run.moving && Course->IsMountain())
    {
        const int32 Change = Pressed(EKeys::Right, EKeys::Gamepad_DPad_Right)
                           - Pressed(EKeys::Left, EKeys::Gamepad_DPad_Left);
        if (Change != 0)
        {
            constexpr int32 SchoolSlot = UE_ARRAY_COUNT(Drops);
            const int32 Slot = bSchoolSelected ? SchoolSlot : DropIndex;
            const int32 Next = (Slot + Change + SchoolSlot + 1) % (SchoolSlot + 1);
            bSchoolSelected = Next == SchoolSlot;
            if (!bSchoolSelected)
            {
                DropIndex = Next;
                ReturnToTop();
            }
        }
        if (bSchoolSelected)
        {
            if (Pressed(EKeys::Enter, EKeys::Gamepad_FaceButton_Bottom) ||
                Player.WasInputKeyJustPressed(EKeys::LeftMouseButton))
            {
                BeginLesson(false, true);
            }
            return;
        }
    }
    if (Pressed(EKeys::R, EKeys::Gamepad_FaceButton_Top))
    {
        ReturnToTop();
    }
    if (!bDebug && (Course->Snow().HasPillows() || Course->IsMountain()) && Pressed(EKeys::F, EKeys::Gamepad_FaceButton_Right))
    {
        Course->ResetSnow(bWet, DepthScale);
        ReturnToTop();
    }
    if (Pressed(EKeys::P, EKeys::Gamepad_FaceButton_Left))
    {
        bWet = !bWet;
        Course->ResetSnow(bWet, DepthScale);
        ReturnToTop();
    }
    if (Pressed(EKeys::Enter, EKeys::Gamepad_FaceButton_Bottom) ||
        (!Run.moving && Player.WasInputKeyJustPressed(EKeys::LeftMouseButton)))
    {
        const bool bRetry = Run.AtEnd();
        if (bRetry)
        {
            ReturnToTop();
        }
        Run.ToggleMovement(Course->Snow());
    }
    if (!bDebug)
    {
        return;
    }
    if (Pressed(EKeys::H, EKeys::Gamepad_RightShoulder))
    {
        Course->CycleView();
    }
    if (Pressed(EKeys::C, EKeys::Gamepad_LeftShoulder))
    {
        FPlatformApplicationMisc::ClipboardCopy(*SettingsText());
    }
    const float PreviousDepth = DepthScale;
    if (Pressed(EKeys::BackSpace, EKeys::Gamepad_FaceButton_Right))
    {
        for (int I = 0; I < SettingCount; ++I)
        {
            Parameter(I) = 1.f;
        }
    }
    const int Change = Pressed(EKeys::Down, EKeys::Gamepad_DPad_Down) -
                       Pressed(EKeys::Up, EKeys::Gamepad_DPad_Up);
    Selected = (Selected + Change + SettingCount) % SettingCount;
    const int Adjust = Pressed(EKeys::Right, EKeys::Gamepad_DPad_Right) -
                       Pressed(EKeys::Left, EKeys::Gamepad_DPad_Left);
    if (Adjust != 0)
    {
        float& Value = Parameter(Selected);
        // Step in displayed tenths so returning to 1.0 restores the exact default.
        const int Tenths = FMath::RoundToInt(Value * 10.f);
        Value = FMath::Clamp(Tenths + Adjust, 5, 15) / 10.f;
    }
    if (DepthScale != PreviousDepth)
    {
        Course->ResetSnow(bWet, DepthScale);
        ReturnToTop();
    }
}

void ASnowSkier::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* Player = Cast<APlayerController>(Controller);
    if (!Player || !Course)
    {
        return;
    }
#if !UE_BUILD_SHIPPING
    static FLineCheck Check;
    Check.Tick(*Player, Run);
#endif
    HandleKeys(*Player);
    if (SavedSnow)
    {
        TickSchool(*Player, DeltaSeconds);
    }
    else if (Run.moving)
    {
        const auto Input = Controls(*Player);
        AirInput.shifty = Input.sweep;
        AirInput.leftGrab = Player->IsInputKeyDown(EKeys::Q) ? 1.f :
            Player->GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis);
        AirInput.rightGrab = Player->IsInputKeyDown(EKeys::E) ? 1.f :
            Player->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis);
        AirInput.cancel = Input.brake > 0.f;
        Accumulator += FMath::Min(DeltaSeconds, 0.125f);
        while (Accumulator >= PhysicsStep && Run.moving)
        {
            Step(Input);
            Accumulator -= PhysicsStep;
        }
        Course->FlushTracks();
        UpdatePose();
    }
    const bool LookLeft = !bDebug && (Player->IsInputKeyDown(EKeys::Gamepad_LeftShoulder) || Player->IsInputKeyDown(EKeys::J));
    const bool LookRight = !bDebug && (Player->IsInputKeyDown(EKeys::Gamepad_RightShoulder) || Player->IsInputKeyDown(EKeys::L));
    UpdateCamera(DeltaSeconds, {LookLeft, LookRight});
    SkiAudio->UpdatePlayback(Run.moving);
#if !UE_BUILD_SHIPPING
    StateTimer -= DeltaSeconds;
    if (StateTimer <= 0)
    {
        StateTimer = 0.1f;
        WriteState();
    }
#endif
}

void ASnowSkier::WriteState() const
{
    const auto& Motion = Run.motion;
    const auto Snow = Course->Sample(FVector2D(Motion.x, Motion.y));
    auto SkiState = [](const JapowSim::SkiBlade& Ski)
    {
        return FString::Printf(
            TEXT("{\"yaw\":%.5f,\"edge\":%.5f,\"slip\":%.5f,\"load\":%.2f,\"grip\":%.2f,")
            TEXT("\"tipClearance\":%.5f,\"bootSink\":%.5f,\"tailSink\":%.5f,\"drag\":%.2f}"),
            Ski.yaw, Ski.edge, Ski.slip, Ski.load, Ski.grip, Ski.tipClearance, Ski.sink, Ski.tailSink, Ski.drag);
    };
    const bool bSafety = Style.airborne && FMath::Max(Style.grab[0], Style.grab[1]) > 0.75f;
    const bool bShifty = Style.airborne && FMath::Abs(Style.skiYaw) > 0.4f;
    const TCHAR* Trick = bSafety ? TEXT("\"Safety\"") : bShifty ? TEXT("\"Shifty\"") : TEXT("null");
    const TCHAR* TrickId = bSafety ? TEXT("\"safety\"") : bShifty ? TEXT("\"shifty\"") : TEXT("null");
    const FString State = FString::Printf(
        TEXT("{\"mode\":\"ski\",\"trick\":%s,\"trickId\":%s,\"x\":%.3f,\"y\":%.3f,")
        TEXT("\"speed\":%.3f,\"heading\":%.3f,\"depth\":%.3f,\"pitch\":%.3f,")
        TEXT("\"leftSink\":%.3f,\"rightSink\":%.3f,\"density\":%.2f,\"water\":%.3f,")
        TEXT("\"moving\":%s,\"wet\":%s,\"trackEncounters\":%d,\"flexion\":%.4f,")
        TEXT("\"left\":%s,\"right\":%s,\"hipHeight\":%.4f,\"poleSide\":%d,\"poleForce\":%.2f,\"plants\":%d}"),
        Trick, TrickId, Motion.x, Motion.y, Motion.speed, Motion.heading, Snow.depth, Motion.pitch,
        Motion.leftSink, Motion.rightSink, Snow.density, Snow.water,
        Run.moving ? TEXT("true") : TEXT("false"), bWet ? TEXT("true") : TEXT("false"), Run.crossings, Motion.flexion,
        *SkiState(Motion.skis[0]), *SkiState(Motion.skis[1]), Motion.hipHeight,
        Motion.pole.side, Motion.pole.support, Run.plants);
    FFileHelper::SaveStringToFile(State, *(FPaths::ProjectSavedDir() / TEXT("SkiState.json")),
                                  FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

void ASnowGymHUD::DrawHUD()
{
    Super::DrawHUD();
    ASnowSkier* Skier = Cast<ASnowSkier>(GetOwningPawn());
    if (!Skier || !Skier->Course || !Canvas)
    {
        return;
    }
    const auto& Line = Skier->Run;
    if (Skier->SavedSnow)
    {
        DrawSchool(*Skier);
        return;
    }
    if (!Line.moving && !Skier->bDebug)
    {
        const bool bCrowns = Skier->Course->Snow().HasPillows();
        const bool bAtEnd = Line.AtEnd();
        const bool bStart = Line.motion.x <= Drops[Skier->DropIndex].X;
        FString Title = bCrowns ? TEXT("Three Crowns") : TEXT("Snow Gym");
        FString Cue = bCrowns ? TEXT("Tuck with both triggers or Ctrl") : TEXT("Steer with the left stick or A / D");
        FString Detail = bCrowns ? TEXT("Release on impact to fly farther") : TEXT("Pull back to float, Space to brake");
        if (Skier->Course->IsMountain())
        {
            Title = Drops[Skier->DropIndex].Name;
            Cue = TEXT("D-pad left / right    Choose drop");
            Detail = TEXT("LB / RB or J / L   Look around    Both reset");
        }
        if (bAtEnd)
        {
            Title = TEXT("Run complete");
            if (Line.touchedFirst && Line.touchedLast)
            {
                Title = Line.touchedMiddle ? TEXT("All three linked") : TEXT("Middle cleared");
            }
            Cue = Skier->Course->IsMountain() ? TEXT("Return to the ridge") :
                Line.touchedMiddle ? TEXT("Try releasing at first contact") : TEXT("Stay tucked for a lower line");
            Detail = bCrowns ? TEXT("Fresh snow    B / Circle / F") : TEXT("Switch snow    X / Square / P");
        }
        FString Action = bAtEnd ? TEXT("Ride again") : bStart ? TEXT("Drop in") : TEXT("Resume");
        if (Skier->bSchoolSelected)
        {
            Title = TEXT("Powder School");
            Cue = TEXT("Follow the coach on Summit Ridge");
            Detail = TEXT("Powder turn   /   Jump + safety grab");
            Action = TEXT("Watch coach");
        }
        const float Unit = FMath::Min(Canvas->SizeX / 1280.f, Canvas->SizeY / 720.f);
        const float Left = Canvas->SizeX - 462.f * Unit;
        const float Top = Canvas->SizeY - 277.f * Unit;
        const FLinearColor Vermilion(0.8f,0.024f,0.009f);
        DrawRect(FLinearColor(0.009f,0.006f,0.018f,0.90f), Left, Top, 405 * Unit, 232 * Unit);
        DrawRect(Vermilion, Left, Top, 7 * Unit, 232 * Unit);
        auto Row = [&](const FString& Message, float Offset, float Size, FLinearColor Color)
        {
            UFont* Font = GEngine->GetMediumFont();
            float Width, Height;
            GetTextSize(Message, Width, Height, Font);
            const float Scale = Unit * FMath::Min(Size, 346.f / FMath::Max(1.f, Width));
            DrawText(Message, Color, Left + 28 * Unit, Top + Unit * Offset, Font, Scale);
        };
        Row(TEXT("J A P O W"), 14, 1.1f, FLinearColor(1.f,0.26f,0.13f));
        Row(Title, 39, 2.55f, FLinearColor::White);
        Row(Cue, 93, 1.34f, FLinearColor::White);
        Row(Detail, 121, 1.34f, FLinearColor(0.80f,0.74f,0.82f));
        DrawRect(Vermilion, Left + 19 * Unit, Top + 164 * Unit, 366 * Unit, 47 * Unit);
        Row(Action + TEXT("     A / Cross / Enter / click"), 175, 1.4f, FLinearColor::White);
    }
    if (!Skier->bDebug)
    {
        return;
    }
    auto* Course = Skier->Course.Get();
    const auto& Motion = Skier->Run.motion;
    const auto Snow = Course->Sample(FVector2D(Motion.x, Motion.y));
    const FLinearColor Accent(1.f, 0.42f, 0.25f);
    const float Scale = FMath::Clamp(Canvas->SizeY / 820.f, 0.75f, 1.5f);
    auto Label = [this, Scale](const FString& Text, float X, float Y, FLinearColor Color = FLinearColor::White)
    {
        DrawText(Text, Color, X * Scale, Y * Scale, GEngine->GetMediumFont(), Scale);
    };
    DrawRect(FLinearColor(0.01f, 0.02f, 0.04f, 0.84f), 22 * Scale, 22 * Scale, 350 * Scale, 383 * Scale);
    Label(Skier->bWet ? TEXT("HEAVY WET") : TEXT("CHAMPAGNE"), 40, 38, Accent);
    Label(Views[static_cast<int>(Course->View)], 240, 38);
    Label(FString::Printf(TEXT("%.1f m/s    %.2f m deep    %.0f kg/m3    %.1f%% water"),
          Motion.speed, Snow.depth, Snow.density, 100.f * Snow.water), 40, 68);
    Label(FString::Printf(TEXT("Sink  L %.1f cm    R %.1f cm    Pitch %+.1f deg"),
          100.f * Motion.leftSink, 100.f * Motion.rightSink, FMath::RadiansToDegrees(Motion.pitch)), 40, 90);
    for (int I = 0; I < SettingCount; ++I)
    {
        const float Y = 125 + 28 * I;
        const FLinearColor Color = I == Skier->Selected ? Accent : FLinearColor::White;
        const float Value = Skier->Parameter(I);
        Label(Settings[I], 40, Y, Color);
        DrawRect(FLinearColor::Gray, 193 * Scale, (Y + 6) * Scale, 95 * Scale, 3 * Scale);
        DrawRect(Color, (190 + 95 * (Value - 0.5f)) * Scale, (Y + 2) * Scale, 6 * Scale, 11 * Scale);
        Label(FString::Printf(TEXT("%.1fx"), Value), 307, Y, Color);
    }
    Label(TEXT("Arrows / D-pad   Tune       H / RB   Heatmap"), 40, 302);
    Label(TEXT("P / X   Fresh preset       C / LB   Copy values"), 40, 324);
    Label(TEXT("Backspace / B   Reset tuning"), 40, 346);
    Label(TEXT("R / Y   Return       Enter / A   Start or pause"), 40, 368);
}
