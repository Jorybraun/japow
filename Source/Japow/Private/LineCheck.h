#pragma once

#if !UE_BUILD_SHIPPING
#include "InputKeyEventArgs.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

// Offscreen regression only. Replay input events at a fixed 30 Hz render
// cadence, leaving physics, camera, HUD and the normal input mapping intact.
class FLineCheck
{
    int32 Frame = -45;
    int32 FinishFrame = 0;
    int32 StillFrame = -1;
    int32 Drop = 0;
    bool bPillows = false;
    bool bSchool = false;
    bool bClear = false;
    bool bCapture = false;
    bool bEnabled = false;

public:
    FLineCheck()
    {
        const TCHAR* Args = FCommandLine::Get();
        FString Route;
        if (FParse::Param(Args, TEXT("RenderOffscreen")) && FParse::Value(Args, TEXT("LineCheck="), Route))
        {
            bEnabled = Route == TEXT("Clear") || Route == TEXT("Touch");
            bClear = Route == TEXT("Clear");
            bCapture = FParse::Param(Args, TEXT("LineFrames"));
            FParse::Value(Args, TEXT("LineStill="), StillFrame);
            if (FParse::Param(Args, TEXT("Mountain")))
            {
                FParse::Value(Args, TEXT("LineDrop="), Drop);
                bPillows = Route == TEXT("Pillows");
                bSchool = Route == TEXT("School");
                if (bSchool || bPillows)
                {
                    bEnabled = true;
                    Drop = bPillows ? 2 : 0;
                }
            }
        }
    }

    void Tick(APlayerController& Player, const JapowSim::SnowRun& Run)
    {
        if (!bEnabled)
        {
            return;
        }
        const int32 T = Frame++;
        if (Run.AtEnd() && !FinishFrame)
        {
            FinishFrame = T;
        }
        if ((FinishFrame && T > FinishFrame + 65) || T > (bPillows ? 1150 : 720))
        {
            FPlatformMisc::RequestExit(false);
            return;
        }
        auto Press = [&](FKey Key, int32 Start, int32 Duration = 1)
        {
            if (T == Start || T == Start + Duration)
            {
                Player.InputKey(FInputKeyEventArgs::CreateSimulated(
                    Key, T == Start ? IE_Pressed : IE_Released, T == Start ? 1.f : 0.f));
            }
        };
        auto Axis = [&](FKey Key, float Value)
        {
            Player.InputKey(FInputKeyEventArgs::CreateSimulated(Key, IE_Axis, Value, 1));
        };
        for (int32 I = 0; I < FMath::Clamp(Drop, 0, 4); ++I)
        {
            Press(EKeys::Gamepad_DPad_Right, -18 + I * 3);
        }
        Press(EKeys::Gamepad_FaceButton_Bottom, 0);
        if (FinishFrame)
        {
            Press(EKeys::Gamepad_FaceButton_Bottom, FinishFrame + 30);
        }
        if (bSchool)
        {
            Press(EKeys::Gamepad_DPad_Left, -15);
            Press(EKeys::Gamepad_FaceButton_Left, 275);
            Press(EKeys::Gamepad_FaceButton_Top, 580);
            Press(EKeys::Gamepad_FaceButton_Bottom, 590);
            Press(EKeys::Gamepad_FaceButton_Right, 680);
        }
        else if (bPillows)
        {
            // Coast over the lips. Look across the cliff and recenter
            // with a staggered bumper release partway down the staircase.
            Press(EKeys::Gamepad_RightShoulder, 106, 32);
            Press(EKeys::Gamepad_LeftShoulder, 155, 3);
            Press(EKeys::Gamepad_RightShoulder, 155, 5);
        }
        else
        {
            const float Flex = T >= 0 && T < (bClear ? 117 : 139) ? 1.f : 0.f;
            Axis(EKeys::Gamepad_LeftTriggerAxis, T >= 308 && T < 346 ? 1.f : Flex);
            Axis(EKeys::Gamepad_RightTriggerAxis, Flex);
            const bool Left = (T >= 162 && T < 191) || (T >= 308 && T < 346);
            Axis(EKeys::Gamepad_LeftX, Left ? -1.f : T >= 197 && T < 242 ? 1.f : 0.f);
            Axis(EKeys::Gamepad_RightY, T >= 251 && T < 291 ? -1.f : T >= 300 && T < 328 ? 1.f : 0.f);
            Axis(EKeys::Gamepad_RightX, T >= 320 && T < 346 ? 1.f : 0.f);
        }
        if (T < -20)
        {
            return;
        }
        const auto& M = Run.motion;
        UE_LOG(LogTemp, Display, TEXT("LineCheck %d %d %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %d %d %d %d %d"),
            T, Run.moving, M.x, M.y, M.speed, M.heading, M.flexion, M.hipSetback, M.edgeCatch,
            M.skis[0].load, M.skis[1].load, M.skis[0].tailLoad, M.skis[1].tailLoad,
            M.skis[0].sink, M.skis[1].sink, Run.plants, M.pole.planted, Run.touchedFirst, Run.touchedMiddle, Run.touchedLast);
        if (bCapture || (bSchool && T % 40 == 0) || (StillFrame >= 0 && T == StillFrame))
        {
            const FString File = FPaths::ProjectSavedDir() / FString::Printf(TEXT("Line%04d.png"), T + 20);
            FScreenshotRequest::RequestScreenshot(File, false, false);
        }
    }
};
#endif
