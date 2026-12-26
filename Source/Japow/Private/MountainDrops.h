#pragma once

#include "CoreMinimal.h"

namespace JapowMountain
{
struct FDrop
{
    const TCHAR* Name;
    float X, Y;
};

inline constexpr FDrop Drops[] = {
    {TEXT("Summit Ridge"), 4.f, 0.f},
    {TEXT("North Bowl"), 268.f, -160.f},
    {TEXT("East Pillows"), 345.f, 360.f},
    {TEXT("Birch Glade"), 1428.f, -30.f},
    {TEXT("Village Traverse"), 2888.f, -1080.f}
};
}
