#include "SnowCourse.h"
#include "SkiMotion.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

void ASnowCourse::BuildSpray()
{
    auto* Base = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent.Widget3DPassThrough_Translucent"));
    if (!Base)
    {
        return;
    }
    // Generate a soft alpha mask once. All the airborne snow shares a single mesh.
    constexpr int32 Size = 64;
    TArray64<uint8> Pixels;
    Pixels.Reserve(Size * Size * 4);
    for (int32 Y = 0; Y < Size; ++Y)
    {
        for (int32 X = 0; X < Size; ++X)
        {
            const float U = (X + 0.5f) * 2.f / Size - 1.f;
            const float V = (Y + 0.5f) * 2.f / Size - 1.f;
            const float Alpha = FMath::Square(FMath::Max(0.f, 1.f - U * U - V * V));
            Pixels.Append({255, 248, 239, static_cast<uint8>(160 * Alpha)});
        }
    }
    UTexture2D* Cloud = UTexture2D::CreateTransient(Size, Size, PF_B8G8R8A8, NAME_None, Pixels);
    Cloud->UpdateResource();
    auto* Material = UMaterialInstanceDynamic::Create(Base, this);
    Material->SetTextureParameterValue(TEXT("SlateUI"), Cloud);
    Plume = MakeMesh();
    Plume->SetCastShadow(false);
    Plume->SetMaterial(0, Material);
}

void ASnowCourse::ClearSpray()
{
    MistRandom.Reset();
    Puffs.Reset();
    if (Plume)
    {
        Plume->ClearAllMeshSections();
    }
}

void ASnowCourse::AdvanceSpray(const JapowSim::SkiMotion& Motion, float Dt)
{
    if (!Plume)
    {
        return;
    }
    for (auto& Puff : Puffs)
    {
        Puff.Age += Dt;
        Puff.Point += Puff.Velocity * Dt;
        Puff.Velocity *= FMath::Exp(-3.f * Dt);
        Puff.Velocity.Z -= 4.5f * Dt;
    }
    Puffs.RemoveAllSwap([](const FPuff& Puff) { return Puff.Age >= Puff.Lifetime; });
    // Visual response only. A loaded, buried ski sheds a wake. Faster
    // penetration on landing drives a taller fan, with less mist in wet snow.
    for (int32 Index = 0; Index < 2; ++Index)
    {
        const auto& Ski = Motion.skis[Index];
        if (Ski.load <= 0.f || Ski.sink <= 0.f || Motion.speed < 1.f)
        {
            continue;
        }
        const float Closing = Index == 0 ? Motion.leftSinkRate : Motion.rightSinkRate;
        const float Impact = FMath::Clamp(Closing / 3.f, 0.f, 1.f);
        const FVector Forward(FMath::Cos(Ski.yaw), FMath::Sin(Ski.yaw), 0.);
        const FVector Out = FVector(-Forward.Y, Forward.X, 0.) * (Index == 0 ? -1. : 1.);
        const FVector Boot(Motion.x + Ski.offsetX, Motion.y + Ski.offsetY, Ski.height + Ski.sink);
        const auto Snow = Field->Sample(Boot.X, Boot.Y);
        const float Loft = FMath::Clamp(1.f - 15.f * Snow.water - Snow.compaction, 0.22f, 1.f);
        const float Flux = FMath::Min(Ski.sink * Motion.speed, 4.f) + 6.f * Impact;
        const int32 Count = FMath::FloorToInt(Flux * Loft * 60.f * Dt + MistRandom.FRand());
        for (int32 I = 0; I < Count && Puffs.Num() < 768; ++I)
        {
            const float Lift = (1.4f + Impact * 4.f + FMath::Abs(Ski.slip) * 4.f) * Loft;
            const FVector Velocity = Forward * Motion.speed * MistRandom.FRandRange(0.15f, 0.46f)
                + Out * MistRandom.FRandRange(0.3f, 2.1f)
                + FVector::UpVector * Lift * MistRandom.FRandRange(0.45f, 1.3f);
            Puffs.Add(FPuff{Boot - Forward * MistRandom.FRandRange(0.f, 0.45f), Velocity, 0.f,
                static_cast<float>(Loft * MistRandom.FRandRange(0.65f, 1.15f)),
                static_cast<float>(MistRandom.FRandRange(0.05f, 0.26f))});
        }
    }
}

void ASnowCourse::DrawSpray(const FVector& CameraRight, const FVector& CameraUp)
{
    if (!Plume)
    {
        return;
    }
    if (Puffs.IsEmpty() || View != ESnowView::Natural)
    {
        Plume->SetVisibility(false);
        return;
    }
    Plume->SetVisibility(true);
    const FVector Right = GetActorQuat().UnrotateVector(CameraRight);
    const FVector Up = GetActorQuat().UnrotateVector(CameraUp);
    TArray<FVector> Points;
    TArray<int32> Indices;
    TArray<FVector2D> UVs;
    TArray<FColor> Colors;
    Points.Reserve(Puffs.Num() * 4);
    Indices.Reserve(Puffs.Num() * 6);
    UVs.Reserve(Puffs.Num() * 4);
    Colors.Reserve(Puffs.Num() * 4);
    for (const auto& Puff : Puffs)
    {
        const float Life = Puff.Age / Puff.Lifetime;
        const float Radius = 100.f * Puff.Radius * (1.f + 2.f * Life) * (1.f - Life * Life);
        const FVector Center = Puff.Point * 100.;
        const int32 I = Points.Num();
        Points.Append({Center - (Right + Up) * Radius, Center + (Right - Up) * Radius,
                       Center + (Right + Up) * Radius, Center + (Up - Right) * Radius});
        UVs.Append({FVector2D(0, 1), FVector2D(1, 1), FVector2D(1, 0), FVector2D(0, 0)});
        Indices.Append({I, I + 1, I + 2, I, I + 2, I + 3});
        const FColor Tint(255, 255, 255, static_cast<uint8>(255 * (1.f - Life)));
        Colors.Append({Tint, Tint, Tint, Tint});
    }
    Plume->CreateMeshSection(0, Points, Indices, {}, UVs, Colors, {}, false);
}
