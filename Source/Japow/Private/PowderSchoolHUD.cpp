#include "SnowGym.h"
#include "SnowCourse.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"

namespace
{
struct FSchoolCue
{
    const TCHAR* Phase;
    const TCHAR* Action;
    const TCHAR* Keys;
    const TCHAR* Retry;
};

constexpr FSchoolCue TurnCues[] = {
    {TEXT("LOAD"), TEXT("Steer right and hold RT"), TEXT("D + Shift   /   Feel the left ski load"),
     TEXT("Load the left ski with right steer and RT alone")},
    {TEXT("FLEX"), TEXT("Add LT and tuck into the turn"), TEXT("Keep D + Shift down and add Ctrl"),
     TEXT("Hold both triggers while still steering right")},
    {TEXT("RELEASE"), TEXT("Let go and stand tall"), TEXT("Release all keys and center both sticks"),
     TEXT("Release both triggers and center the sticks together")},
    {TEXT("POP"), TEXT("Ride the rebound"), TEXT("Stay centered as the skis rise through the powder"),
     TEXT("Stay neutral until the legs extend and skis unload")}
};
constexpr FSchoolCue JumpCues[] = {
    {TEXT("TUCK"), TEXT("Tuck with both triggers"), TEXT("Hold Ctrl   /   Keep both sticks centered"),
     TEXT("Hold both triggers together on the approach")},
    {TEXT("LIP"), TEXT("Release both triggers now"), TEXT("Let go of Ctrl   /   Wait for air"),
     TEXT("Release both triggers at the lip to arm the grab")},
    {TEXT("GRAB"), TEXT("Squeeze RT again in the air"), TEXT("Hold E   /   Right hand to right ski"),
     TEXT("After takeoff squeeze just one trigger and hold it")},
    {TEXT("LAND"), TEXT("Let go and unwind"), TEXT("Release E   /   Center both sticks for landing"),
     TEXT("Let go earlier and straighten the skis before touchdown")}
};
}

void ASnowGymHUD::DrawSchool(const ASnowSkier& Skier)
{
    const auto& Lesson = Skier.School;
    const auto& Line = Skier.Run;
    const auto& M = Line.motion;
    const float Unit = FMath::Min(Canvas->SizeX / 1280.f, Canvas->SizeY / 720.f);
    const FLinearColor Ink(0.008f, 0.006f, 0.016f, 0.92f);
    const FLinearColor Red(0.90f, 0.026f, 0.012f);
    const FLinearColor Coral(1.f, 0.24f, 0.14f);
    const FLinearColor Gray(0.57f, 0.55f, 0.63f);
    const FLinearColor White = FLinearColor::White;

    // Project both ends of each chevron onto the actual slope. Keep them
    // attached to fixed samples of the reference line as the skier moves.
    if (auto* PC = Cast<APlayerController>(Skier.GetController()))
    {
        auto ProjectSnow = [&](float X, float Y, FVector2D& Screen)
        {
            const float Height = Skier.Course->Snow().Undisturbed(X, Y).surface;
            return PC->ProjectWorldLocationToScreen(
                Skier.Course->WorldPoint(FVector(X, Y, Height + 0.06f)), Screen, true);
        };
        FVector2D Previous = FVector2D::ZeroVector;
        bool bConnected = false;
        for (int I = 9; I < static_cast<int>(Lesson.ghost.size()); I += 9)
        {
            if (I < Lesson.tick + 14 || I > Lesson.tick + 156) continue;
            const auto& Point = Lesson.ghost[I].motion;
            FVector2D Tip;
            if (!ProjectSnow(Point.x, Point.y, Tip))
            {
                bConnected = false;
                continue;
            }
            if (bConnected) DrawLine(Previous.X, Previous.Y, Tip.X, Tip.Y, Red, 1.5f * Unit);
            Previous = Tip;
            bConnected = true;
            if (I % 18 != 0) continue;
            const float X = FMath::Cos(Point.heading);
            const float Y = FMath::Sin(Point.heading);
            for (float Side : {-0.35f, 0.35f})
            {
                FVector2D Wing;
                if (ProjectSnow(Point.x - 0.48f * X - Side * Y, Point.y - 0.48f * Y + Side * X, Wing))
                {
                    DrawLine(Wing.X, Wing.Y, Tip.X, Tip.Y, White, 7.f * Unit);
                    DrawLine(Wing.X, Wing.Y, Tip.X, Tip.Y, Red, 4.f * Unit);
                }
            }
        }
    }

    auto Label = [this, Unit](const FString& Text, float X, float Y, float Width, float Size, FLinearColor Color)
    {
        UFont* Font = GEngine->GetMediumFont();
        float W, H;
        GetTextSize(Text, W, H, Font);
        DrawText(Text, Color, X, Y, Font, Unit * FMath::Min(Size, Width / FMath::Max(1.f, W)));
    };
    const auto* Cues = Lesson.jump ? JumpCues : TurnCues;
    const int Phase = Lesson.Phase(Lesson.tick);
    const bool bDone = Lesson.Done();
    const int Miss = Lesson.Miss();
    FString Action = Cues[Phase].Action;
    FString Detail = Cues[Phase].Keys;
    if (bDone)
    {
        Action = Skier.bWatching ? TEXT("Your turn") : Miss >= 0 ? TEXT("Try again") :
                 Lesson.jump ? TEXT("Safety landed") : TEXT("Turn linked");
        Detail = TEXT("A / Enter   Ski the line");
        if (!Skier.bWatching && Miss >= 0)
            Detail = Miss == 4 ? TEXT("Stay within 2.5 m of the arrows") : Cues[Miss].Retry;
    }
    else if (!Line.moving)
    {
        Detail = Lesson.tick ? TEXT("A / Enter   Resume") : TEXT("Match the red marks, then A / Enter to ski");
    }
    DrawRect(Ink, 32 * Unit, 28 * Unit, 438 * Unit, 165 * Unit);
    DrawRect(Red, 32 * Unit, 28 * Unit, 5 * Unit, 165 * Unit);
    const FString Mode = Skier.bWatching ? TEXT("COACH") : TEXT("YOU");
    Label(FString::Printf(TEXT("POWDER SCHOOL    /    %s    /    %s"),
        Lesson.jump ? TEXT("SAFETY GRAB") : TEXT("POWDER TURN"), *Mode),
        54 * Unit, 41 * Unit, 397, 1.1f, Coral);
    Label(Action, 54 * Unit, 66 * Unit, 397, 1.85f, White);
    Label(Detail, 54 * Unit, 103 * Unit, 397, 1.22f, White);
    for (int I = 0; I < 4; ++I)
    {
        const float X = (54 + I * 100) * Unit;
        const bool bSettled = bDone || I < Phase;
        const auto Color = bSettled ? (Lesson.passed[I] ? White : Coral) : I == Phase ? Coral : Gray;
        const TCHAR* Mark = bSettled ? (Lesson.passed[I] ? TEXT(" +") : TEXT(" x")) : TEXT("");
        DrawRect(Color, X, 139 * Unit, 93 * Unit, 3 * Unit);
        Label(FString(Cues[I].Phase) + Mark, X, 148 * Unit, 93, 1.1f, Color);
    }

    const float Right = Canvas->SizeX - 422 * Unit;
    const float Top = Canvas->SizeY - 208 * Unit;
    DrawRect(Ink, Right, Top, 390 * Unit, 178 * Unit);
    Label(TEXT("TARGET"), Right + 20 * Unit, Top + 12 * Unit, 88, 1.1f, Coral);
    Label(Mode, Right + 112 * Unit, Top + 12 * Unit, 70, 1.1f, White);
    FString Reading;
    if (bDone) Reading = FString::Printf(TEXT("Line error  %.1f m"), Lesson.error);
    else if (Lesson.jump && Phase >= 2)
        Reading = FString::Printf(TEXT("Grab  %.0f%%"), 100.f * FMath::Max(Skier.Style.grab[0], Skier.Style.grab[1]));
    else if (!Lesson.jump && Phase == 0)
        Reading = FString::Printf(TEXT("Left ski  %.0f N"), M.skis[0].load);
    else if (!Lesson.jump && Phase >= 2)
        Reading = FString::Printf(TEXT("Rise  %.0f cm"), Lesson.extension * 100.f);
    else Reading = FString::Printf(TEXT("Flex  %.0f%%"), M.flexion * 100.f);
    Label(Reading, Right + 208 * Unit, Top + 12 * Unit, 164, 1.1f, White);

    const auto Aim = Lesson.Target(Lesson.tick);
    const auto& Input = Skier.bWatching ? Aim : Skier.SchoolInput;
    const float Mid = Top + 88 * Unit;
    auto Stick = [&](float Offset, const TCHAR* Name, float X, float Y, float TX, float TY)
    {
        const float Center = Right + Offset * Unit;
        DrawRect(FLinearColor(0.066f, 0.058f, 0.08f), Center - 42 * Unit, Mid - 42 * Unit, 84 * Unit, 84 * Unit);
        DrawRect(Gray, Center - 34 * Unit, Mid, 68 * Unit, Unit);
        DrawRect(Gray, Center, Mid - 34 * Unit, Unit, 68 * Unit);
        DrawRect(Coral, Center + (TX * 32 - 9) * Unit, Mid + (TY * 32 - 9) * Unit, 18 * Unit, 18 * Unit);
        DrawRect(White, Center + (X * 32 - 5) * Unit, Mid + (Y * 32 - 5) * Unit, 10 * Unit, 10 * Unit);
        Label(Name, Center - 38 * Unit, Top + 141 * Unit, 80, 1.f, White);
    };
    Stick(136, TEXT("LEFT STICK"), Input.steer, Input.aft, Aim.steer, Aim.aft);
    Stick(254, TEXT("RIGHT STICK"), Input.sweep, Input.pressure, Aim.sweep, Aim.pressure);
    auto Trigger = [&](float Offset, const TCHAR* Name, float Value, float Target)
    {
        const float X = Right + Offset * Unit;
        DrawRect(Gray, X - 10 * Unit, Mid - 42 * Unit, 20 * Unit, 84 * Unit);
        DrawRect(White, X - 10 * Unit, Mid + (42 - 84 * Value) * Unit, 20 * Unit, 84 * Value * Unit);
        DrawRect(Coral, X - 18 * Unit, Mid + (40 - 84 * Target) * Unit, 36 * Unit, 4 * Unit);
        Label(FString::Printf(TEXT("%s %.0f%%"), Name, Value * 100.f), X - 30 * Unit, Top + 141 * Unit, 66, 1.f, White);
    };
    // Shift/Ctrl and Q/E light the equivalent trigger without changing input.
    float Left = Skier.bWatching ? Aim.flex : FMath::Max(Input.flex, Skier.AirInput.leftGrab);
    float RightValue = Skier.bWatching ? Aim.edge : FMath::Max(Input.flex, Skier.AirInput.rightGrab);
    if (Input.steer < 0.f) Left = FMath::Max(Left, Input.edge);
    else RightValue = FMath::Max(RightValue, Input.edge);
    Trigger(44, TEXT("LT"), Left, Aim.flex);
    Trigger(346, TEXT("RT"), RightValue, Aim.edge);

    const float Bottom = Canvas->SizeY - 100 * Unit;
    DrawRect(Ink, 32 * Unit, Bottom, 470 * Unit, 70 * Unit);
    Label(TEXT("A / Enter    Start or pause       Y / R    Retry"), 50 * Unit, Bottom + 10 * Unit, 434, 1.18f, White);
    Label(TEXT("X / P   Lesson     Up / V   Watch     B / Backspace   Exit"), 50 * Unit, Bottom + 37 * Unit, 434, 1.12f, White);
}
