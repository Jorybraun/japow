#include "SnowGym.h"
#include "SkiRig.h"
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

namespace
{
constexpr float PhysicsStep = 1.f / 120.f;
constexpr float Spacing = 0.04f;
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
    Rig->Build();
#if !UE_BUILD_SHIPPING
    float TimeScale = 1;
    if (FParse::Value(FCommandLine::Get(), TEXT("SkiSpeed="), TimeScale))
    {
        UGameplayStatics::SetGlobalTimeDilation(this, FMath::Clamp(TimeScale, 0.1f, 1.f));
    }
#endif
    ReturnToTop();
}

FVector2D ASnowSkier::Foot(int Side) const
{
    const float Yaw = Motion.heading + Motion.slip;
    const FVector2D Right(-FMath::Sin(Yaw), FMath::Cos(Yaw));
    return FVector2D(Motion.x, Motion.y) + Right * (Side == 0 ? -0.2 : 0.2);
}

JapowSim::SkiContact ASnowSkier::Contact(int Side) const
{
    const auto Center = Foot(Side);
    const float Yaw = Motion.heading + Motion.slip;
    const FVector2D Offset = FVector2D(FMath::Cos(Yaw), FMath::Sin(Yaw)) * 0.72;
    const auto Tip = Course->Sample(Center + Offset);
    const auto Boot = Course->Sample(Center);
    const auto Tail = Course->Sample(Center - Offset);
    // Approximate distributed support with the boot weighted twice as heavily as either end.
    auto Mean = [](float A, float B, float C) { return (A + 2 * B + C) * 0.25f; };
    return {Mean(Tip.surface, Boot.surface, Tail.surface), Mean(Tip.depth, Boot.depth, Tail.depth),
            Mean(Tip.density, Boot.density, Tail.density), Mean(Tip.water, Boot.water, Tail.water),
            Mean(Tip.compaction, Boot.compaction, Tail.compaction)};
}

void ASnowSkier::Step(const JapowSim::SkiInput& Input)
{
    const FVector2D Previous[] = {Foot(0), Foot(1)};
    const auto Left = Contact(0);
    const auto Right = Contact(1);
    Motion.Step(PhysicsStep, Input, Left, Right);

    // Sink is measured from the snow before the cut. Subtracting it from the
    // resulting rut would lower the ski twice and can push it through the bed.
    for (int Side = 0; Side < 2; ++Side)
    {
        const auto Snow = Course->Sample(Foot(Side));
        const float Sink = Side == 0 ? Motion.leftSink : Motion.rightSink;
        SkiHeight[Side] = Snow.surface - FMath::Min(Sink, Snow.depth);
    }

    // Check ahead of both shovels before either ski edits the field.
    const FVector2D Ahead(FMath::Cos(Motion.heading), FMath::Sin(Motion.heading));
    const bool bTracked = Course->Sample(Foot(0) + Ahead * 0.75).compaction > 0.02f ||
                          Course->Sample(Foot(1) + Ahead * 0.75).compaction > 0.02f;
    if (bTracked && !bWasTracked)
    {
        ++Crossings;
        UE_LOG(LogTemp, Display, TEXT("JAPOW existing track ahead at %.2f m"), Motion.x);
    }
    bWasTracked = bTracked;

    for (int Side = 0; Side < 2; ++Side)
    {
        const FVector2D Travel = Foot(Side) - Previous[Side];
        const float Distance = Travel.Size();
        if (Distance < UE_SMALL_NUMBER)
        {
            continue;
        }
        // Carry the fraction across fixed steps, including when speed is below one stamp per tick.
        float& Next = DistanceToStamp[Side];
        while (Next <= Distance)
        {
            Course->Stamp(Previous[Side] + Travel * (Next / Distance), Motion.heading + Motion.slip,
                          Side == 0 ? Motion.leftSink : Motion.rightSink);
            Next += Spacing;
        }
        Next -= Distance;
    }
    if (Motion.x >= 398.f)
    {
        bMoving = false;
    }
}

void ASnowSkier::UpdatePose(float DeltaSeconds)
{
    const float Mid = Course->Sample(FVector2D(Motion.x, Motion.y)).surface;
    const FVector Pivot(Motion.x, Motion.y, Mid);
    SetActorLocationAndRotation(Course->WorldPoint(Pivot), Course->GetActorRotation());
    Rig->Pose(Motion, SkiHeight[0] - Mid, SkiHeight[1] - Mid);

    FollowYaw = FMath::FInterpTo(FollowYaw, Motion.heading * 0.46f, DeltaSeconds, 4.f);
    const FVector Aim(FMath::Cos(FollowYaw), FMath::Sin(FollowYaw), 0);
    const FVector Desired = Course->WorldPoint(Pivot - Aim * 5.6 + FVector(0, 0, 2.7));
    const FVector Eye = DeltaSeconds > 0 ? FMath::VInterpTo(Camera->GetComponentLocation(), Desired,
                                                          DeltaSeconds, 12.f) : Desired;
    const FVector Target = Course->WorldPoint(Pivot + Aim * 1.5 + FVector(0, 0, 0.94));
    Camera->SetWorldLocationAndRotation(Eye, (Target - Eye).Rotation());
    Camera->SetFieldOfView(68.f + FMath::Min(Motion.speed * 0.45f, 10.f));
}

JapowSim::SkiInput ASnowSkier::Controls(APlayerController& Player) const
{
    auto Axis = [&Player](FKey Analog, FKey Negative, FKey Positive)
    {
        const float Value = Player.GetInputAnalogKeyState(Analog);
        const float Stick = FMath::Sign(Value) * FMath::Max(0.f, FMath::Abs(Value) - 0.12f) / 0.88f;
        return FMath::Clamp(Stick + Player.IsInputKeyDown(Positive) - Player.IsInputKeyDown(Negative), -1.f, 1.f);
    };
    const float Steer = Axis(EKeys::Gamepad_LeftX, EKeys::A, EKeys::D);
    const float Aft = -Axis(EKeys::Gamepad_LeftY, EKeys::S, EKeys::W);
    const float Trigger = Player.GetInputAnalogKeyState(Steer < 0 ? EKeys::Gamepad_LeftTriggerAxis :
                                                                  EKeys::Gamepad_RightTriggerAxis);
    const float Brake = FMath::Max(FMath::Abs(Player.GetInputAnalogKeyState(EKeys::Gamepad_RightX)),
                                  -Player.GetInputAnalogKeyState(EKeys::Gamepad_RightY));
    return {Steer, Aft, Player.IsInputKeyDown(EKeys::LeftShift) ? 1.f : Trigger,
            Player.IsInputKeyDown(EKeys::SpaceBar) ? 1.f : FMath::Clamp((Brake - 0.12f) / 0.88f, 0.f, 1.f)};
}

float& ASnowSkier::Parameter(int Index)
{
    switch (Index)
    {
    case 1: return Motion.planingLift;
    case 2: return Motion.sinkDamping;
    case 3: return Motion.lateralDrag;
    case 4: return Motion.turnRebound;
    case 5: return Motion.tipDiveThreshold;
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
    float Values[SettingCount];
    for (int I = 0; I < SettingCount; ++I)
    {
        Values[I] = Parameter(I);
    }
    Motion = JapowSim::SkiMotion{};
    for (int I = 0; I < SettingCount; ++I)
    {
        Parameter(I) = Values[I];
    }
    FollowYaw = 0;
    DistanceToStamp[0] = DistanceToStamp[1] = 0;
    SkiHeight[0] = Course->Sample(Foot(0)).surface;
    SkiHeight[1] = Course->Sample(Foot(1)).surface;
    Accumulator = 0;
    bWasTracked = false;
    bMoving = false;
    Crossings = 0;
    UpdatePose(0);
}

void ASnowSkier::HandleKeys(APlayerController& Player)
{
    auto Pressed = [&Player](FKey Key, FKey Pad)
    {
        return Player.WasInputKeyJustPressed(Key) || Player.WasInputKeyJustPressed(Pad);
    };
#if !UE_BUILD_SHIPPING
    if (Pressed(EKeys::F5, EKeys::Gamepad_Special_Left))
    {
        bDebug = !bDebug;
    }
#endif
    if (Pressed(EKeys::R, EKeys::Gamepad_FaceButton_Top))
    {
        ReturnToTop();
    }
    if (Pressed(EKeys::P, EKeys::Gamepad_FaceButton_Left))
    {
        bWet = !bWet;
        Course->ResetSnow(bWet, DepthScale);
        ReturnToTop();
    }
    if (Pressed(EKeys::Enter, EKeys::Gamepad_FaceButton_Bottom) && Motion.x < 398.f)
    {
        bMoving = !bMoving;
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
    HandleKeys(*Player);
    if (bMoving)
    {
        const auto Input = Controls(*Player);
        Accumulator += FMath::Min(DeltaSeconds, 0.125f);
        while (Accumulator >= PhysicsStep && bMoving)
        {
            Step(Input);
            Accumulator -= PhysicsStep;
        }
        Course->FlushTracks();
        UpdatePose(DeltaSeconds);
    }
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
    const auto Snow = Course->Sample(FVector2D(Motion.x, Motion.y));
    const FString State = FString::Printf(
        TEXT("{\"mode\":\"ski\",\"trick\":null,\"trickId\":null,\"x\":%.3f,\"y\":%.3f,")
        TEXT("\"speed\":%.3f,\"heading\":%.3f,\"depth\":%.3f,\"pitch\":%.3f,")
        TEXT("\"leftSink\":%.3f,\"rightSink\":%.3f,\"density\":%.2f,\"water\":%.3f,")
        TEXT("\"moving\":%s,\"wet\":%s,\"trackEncounters\":%d}"),
        Motion.x, Motion.y, Motion.speed, Motion.heading, Snow.depth, Motion.pitch,
        Motion.leftSink, Motion.rightSink, Snow.density, Snow.water,
        bMoving ? TEXT("true") : TEXT("false"), bWet ? TEXT("true") : TEXT("false"), Crossings);
    FFileHelper::SaveStringToFile(State, *(FPaths::ProjectSavedDir() / TEXT("SkiState.json")),
                                  FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

void ASnowGymHUD::DrawHUD()
{
    Super::DrawHUD();
    ASnowSkier* Skier = Cast<ASnowSkier>(GetOwningPawn());
    if (!Skier || !Skier->bDebug || !Skier->Course)
    {
        return;
    }
    auto* Course = Skier->Course.Get();
    const auto& Motion = Skier->Motion;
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
