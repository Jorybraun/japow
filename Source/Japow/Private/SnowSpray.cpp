#include "SnowCourse.h"
#include "SkiMotion.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace
{
// Compact fragments below this radius travel ballistically. The bow wave
// and expanding mist start above it, so all three can share the puff pool.
constexpr float MinMistRadius = 0.055f;
}

void ASnowCourse::BuildSpray()
{
    if (!SprayMaterial)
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
            Pixels.Append({255, 248, 239, static_cast<uint8>(95 * Alpha)});
        }
    }
    UTexture2D* Cloud = UTexture2D::CreateTransient(Size, Size, PF_B8G8R8A8, NAME_None, Pixels);
    Cloud->UpdateResource();
    auto* Material = UMaterialInstanceDynamic::Create(SprayMaterial, this);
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
    const FVector Gravity = GetActorQuat().UnrotateVector(FVector(0., 0., -9.81));
    const float MistDrag = FMath::Exp(-3.f * Dt);
    const float ChunkDrag = FMath::Exp(-0.9f * Dt);
    for (auto& Puff : Puffs)
    {
        Puff.Age += Dt;
        Puff.Point += Puff.Velocity * Dt;
        if (Puff.Radius >= MinMistRadius)
        {
            Puff.Velocity *= MistDrag;
            Puff.Velocity.Z -= 4.5f * Dt;
        }
        else if (!Puff.Velocity.IsZero())
        {
            Puff.Velocity = Puff.Velocity * ChunkDrag + Gravity * Dt;
            if (Puff.Velocity.Z <= 0.)
            {
                const float Surface = Field->Sample(Puff.Point.X, Puff.Point.Y).surface;
                if (Puff.Point.Z <= Surface)
                {
                    Puff.Point.Z = Surface;
                    Puff.Velocity = FVector::ZeroVector;
                    Puff.Age = FMath::Max(Puff.Age, Puff.Lifetime - 0.10f);
                }
            }
        }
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
        const float Side = Index == 0 ? -1.f : 1.f;
        const FVector Out = FVector(-Forward.Y, Forward.X, 0.) * Side;
        const FVector Boot(Motion.x + Ski.offsetX, Motion.y + Ski.offsetY, Ski.height + Ski.sink);
        const auto Snow = Field->Sample(Boot.X, Boot.Y);
        const float Loft = FMath::Clamp(1.f - 15.f * Snow.water - Snow.compaction, 0.22f, 1.f);
        const float Skid = FMath::Clamp(FMath::Abs(Ski.slip) + Motion.skid, 0.f, 1.f);
        // Positive slip sweeps snow to ski-left. Widen that fan and pinch
        // the opposite one without flipping either through the rider.
        const float Across = Motion.speed * FMath::Sin(Ski.slip);
        const float Fan = 1.f - Side * FMath::Clamp(Across * 0.2f, -0.65f, 0.65f);
        const float TipRise = JapowSim::ContactArm * FMath::Sin(Ski.pitch);
        const float Contact = Ski.sink / (Ski.sink + FMath::Max(0.f, Ski.tipClearance));
        if (Puffs.Num() < 720 && Motion.speed > 2.f)
        {
            // Sample a curved lip from the foremost buried point back to
            // the flanks. The shoulders peel away faster than the nose.
            const float Peel = MistRandom.FRand();
            const float Along = Contact * (1.f - 0.5f * Peel * Peel);
            const float Rise = Along * (TipRise - Ski.tipClearance - Ski.sink);
            const float Wave = FMath::Min(0.52f, Ski.sink * (1.3f + Skid) + 0.15f * Impact);
            const FVector Lip = Boot + Forward * (JapowSim::ContactArm * Along)
                + Out * (0.06f + 0.16f * Peel * Fan) + FVector::UpVector * (Rise + Wave * 0.25f);
            const FVector Curl = Forward * Motion.speed * (1.f - 0.22f * Peel)
                + Out * ((1.4f + Skid * 2.1f) * Fan * (0.5f + Peel))
                + FVector::UpVector * (Wave * (4.f + 4.f * Peel) * Loft);
            Puffs.Add(FPuff{Lip, Curl, 0.f, 0.18f, Wave + 0.07f});
        }
        // Divert a share of the existing wake to the loaded tail strip.
        const float TailShare = Ski.tailLoad / Ski.load * FMath::Clamp(Ski.tailSink / 0.15f, 0.f, 1.f);
        const FVector Tail = Boot - Forward * JapowSim::ContactArm
            + FVector::UpVector * (Ski.tailSink - Ski.sink - TipRise);
        const float Flux = FMath::Min(Ski.sink * Motion.speed, 4.f) + 7.f * Impact + 4.f * Skid;
        const int32 Count = FMath::FloorToInt(Flux * Loft * 32.f * Dt + MistRandom.FRand());
        const float Wetness = FMath::Clamp(Snow.water / 0.04f, 0.f, 1.f);
        const float ChunkShare = FMath::Lerp(0.08f, 0.55f, Wetness);
        for (int32 I = 0; I < Count && Puffs.Num() < 768; ++I)
        {
            const bool bChunk = MistRandom.FRand() < ChunkShare;
            const float Lift = bChunk ? 0.9f + Impact + Skid * 0.6f
                : (1.7f + Impact * 5.2f + Skid * 2.8f) * Loft;
            const FVector Velocity = Forward * Motion.speed * MistRandom.FRandRange(0.49f, 0.91f)
                + Out * MistRandom.FRandRange(0.6f, 4.5f) * Fan
                + FVector::UpVector * Lift * MistRandom.FRandRange(0.6f, 1.35f);
            const FVector Source = MistRandom.FRand() < TailShare
                ? Tail : Boot + Forward * MistRandom.FRandRange(-0.55f, 0.59f * Contact);
            const float Lifetime = bChunk ? 0.77f : Loft * MistRandom.FRandRange(0.40f, 0.77f);
            const float Radius = bChunk ? FMath::Lerp(0.035f, 0.05f, Wetness)
                : MistRandom.FRandRange(MinMistRadius, 0.24f + Impact * 0.15f);
            Puffs.Add(FPuff{Source, Velocity, 0.f, Lifetime, Radius});
        }
    }
}

void ASnowCourse::DrawSpray(const FVector& CameraRight, const FVector& CameraUp, const FVector& CameraLocation)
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
    const FVector Eye = GetActorTransform().InverseTransformPosition(CameraLocation);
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
        const FVector Center = Puff.Point * 100.;
        // Fade flecks that would otherwise expand into a screen-sized
        // curtain as the chase camera flies through the wake.
        const float NearFade = FMath::SmoothStep(230., 480., FVector::Distance(Eye, Center));
        const float Radius = 100.f * Puff.Radius * NearFade * (1.f + Life) * (1.f - Life * Life);
        if (Radius < 1.f)
        {
            continue;
        }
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
