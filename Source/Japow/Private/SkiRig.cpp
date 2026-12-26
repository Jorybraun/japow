#include "SkiRig.h"
#include "AirStyle.h"
#include "SkiMotion.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Misc/PackageName.h"
#include "Materials/MaterialInstanceDynamic.h"

void USkiRig::Build(bool bOtter)
{
    auto* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    auto* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

    auto Dye = [this, Base](FLinearColor Color)
    {
        auto* Material = UMaterialInstanceDynamic::Create(Base, this);
        Material->SetVectorParameterValue(TEXT("Color"), Color);
        Material->SetScalarParameterValue(TEXT("Roughness"), 0.78f);
        return Material;
    };
    auto* Ink = Dye(FLinearColor(0.019f, 0.028f, 0.042f));
    auto* Slate = Dye(FLinearColor(0.074f, 0.10f, 0.14f));
    auto* Red = Dye(FLinearColor(0.69f, 0.022f, 0.025f));
    auto* White = Dye(FLinearColor(0.88f, 0.85f, 0.76f));
    auto Part = [this](UStaticMesh* Shape, UMaterialInterface* Fabric)
    {
        auto* Mesh = NewObject<UStaticMeshComponent>(GetOwner());
        Mesh->SetupAttachment(this);
        Mesh->SetStaticMesh(Shape);
        Mesh->SetMaterial(0, Fabric);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->RegisterComponent();
        return Mesh;
    };

    const TMap<FName, UMaterialInterface*> Fabric = {
        {TEXT("Ink"), Ink}, {TEXT("Ivory"), White}, {TEXT("Slate"), Slate}, {TEXT("Shell"), Red},
        {TEXT("Night"), Dye(FLinearColor(0.024f,0.021f,0.045f))},
        {TEXT("Wine"), Dye(FLinearColor(0.22f,0.005f,0.014f))},
        {TEXT("Copper"), Dye(FLinearColor(0.98f,0.20f,0.018f))},
        {TEXT("Umber"), Dye(FLinearColor(0.31f,0.095f,0.021f))},
        {TEXT("Ginger"), Dye(FLinearColor(0.6f,0.24f,0.065f))},
        {TEXT("Cream"), Dye(FLinearColor(0.99f,0.79f,0.46f))}
    };
    auto Garment = [&](const TCHAR* Name, bool bOptional = false) -> UStaticMeshComponent*
    {
        const FString Package = FString::Printf(TEXT("/Game/Kit/%s"), Name);
        if (bOptional && !FPackageName::DoesPackageExist(Package))
        {
            return nullptr;
        }
        const FString Path = Package + TEXT(".") + Name;
        auto* Shape = LoadObject<UStaticMesh>(nullptr, *Path);
        if (bOptional && !Shape)
        {
            return nullptr;
        }
        auto* Piece = Part(Shape, Ink);
        for (const FName Slot : Piece->GetMaterialSlotNames())
        {
            if (auto* Match = Fabric.Find(Slot))
            {
                Piece->SetMaterialByName(Slot, *Match);
            }
        }
        return Piece;
    };
    if (bOtter)
    {
        Shell = Garment(TEXT("Anorak"));
        HeadMesh = Garment(TEXT("Otter"));
        Tail = Garment(TEXT("OtterTail"));
    }
    else
    {
        Shell = Part(Sphere, Red);
        Pack = Part(Sphere, Slate);
        Hood = Part(Sphere, Red);
        HeadMesh = Part(Sphere, Ink);
        Strap = Part(Cylinder, White);
    }
    for (int Index = 0; Index < 2; ++Index)
    {
        auto& Side = Sides[Index];
        auto* Boot = bOtter ? Garment(TEXT("Boot"), true) : nullptr;
        auto* Mitten = bOtter ? Garment(Index == 0 ? TEXT("MittenL") : TEXT("MittenR"), true) : nullptr;
        Side.bBootMesh = Boot != nullptr;
        Side.bMittenMesh = Mitten != nullptr;
        Side.Ski = bOtter ? Garment(TEXT("Runner")) : Part(Cube, Ink);
        Side.Shovel = Part(Cube, Red);
        Side.Boot = Boot ? Boot : Part(Cube, White);
        Side.Shin = bOtter ? Garment(TEXT("Bib")) : Part(Sphere, Slate);
        Side.Thigh = bOtter ? Garment(TEXT("Bib")) : Part(Sphere, Ink);
        Side.Arm = bOtter ? Garment(TEXT("Sleeve")) : Part(Sphere, Red);
        Side.Forearm = bOtter ? Garment(TEXT("Sleeve")) : Part(Sphere, Red);
        Side.Glove = Mitten ? Mitten : Part(Sphere, Ink);
        Side.Pole = Part(Cylinder, Ink);
        Side.Basket = Part(Cylinder, Ink);
    }
}

namespace
{
void Place(UStaticMeshComponent* Part, FVector Center, FVector Size, FRotator Rotation = FRotator::ZeroRotator)
{
    Part->SetRelativeTransform(FTransform(Rotation, Center * 100., Size));
}

void Segment(UStaticMeshComponent* Part, FVector From, FVector To, double Diameter, double Overlap = 0.)
{
    const FVector Axis = To - From;
    Place(Part, (From + To) * 0.5, FVector(Diameter, Diameter, Axis.Size() + Overlap),
          FRotationMatrix::MakeFromZ(Axis).Rotator());
}

FVector Local(JapowSim::RigPoint Point)
{
    return FVector(Point.x, Point.y, Point.z);
}
}

void USkiRig::Pose(const JapowSim::SkiMotion& State, float LeftHeight, float RightHeight,
                   const JapowSim::AirStyle& Style)
{
    auto Motion = State;
    // Pose the airborne feet about their shared midpoint. Never feed
    // the trick offsets back into contact or track placement.
    const FRotator Twist(0., FMath::RadiansToDegrees(Style.skiYaw), 0.);
    for (auto& Ski : Motion.skis)
    {
        const FVector Offset = Twist.RotateVector(FVector(Ski.offsetX, Ski.offsetY, 0.));
        Ski.offsetX = Offset.X;
        Ski.offsetY = Offset.Y;
        Ski.yaw += Style.skiYaw;
    }
    Motion.torsoYaw += Style.TorsoYaw();
    Motion.hipHeight -= 0.25f * Style.Retract();
    const auto Body = Timing.solve(Motion, LeftHeight, RightHeight, GetWorld()->GetDeltaSeconds(), Style.grab);
    const FVector Hip = Local(Body.hip);
    const FVector Shoulder = Local(Body.shoulders);
    const FVector Head = Local(Body.head);
    const FRotator Torso(FMath::RadiansToDegrees(Body.pitch), FMath::RadiansToDegrees(Body.yaw),
                         FMath::RadiansToDegrees(Body.roll));
    const FQuat Facing = FRotator(0., -90., 0.).Quaternion();
    if (Tail)
    {
        Place(Shell, (Hip + Shoulder) * 0.5, FVector::OneVector, (Torso.Quaternion() * Facing).Rotator());
        const FRotator Look(FMath::RadiansToDegrees(Body.lookPitch), FMath::RadiansToDegrees(Body.lookYaw),
                            FMath::RadiansToDegrees(Body.lookRoll));
        Place(HeadMesh, Head, FVector(1.06), (Look.Quaternion() * Facing).Rotator());
        Segment(Tail, Local(Body.tail), Hip, 1.);
    }
    else
    {
        Place(Shell, (Hip + Shoulder) * 0.5, FVector(0.38, 0.5, 0.71), Torso);
        Place(Pack, Hip + Torso.RotateVector(FVector(-0.14, 0, 0.28)), FVector(0.21, 0.32, 0.48), Torso);
        Place(Hood, Shoulder, FVector(0.4, 0.44, 0.21), Torso);
        Place(HeadMesh, Head, FVector(0.32, 0.30, 0.33), Torso);
        Place(Strap, Head, FVector(0.328, 0.308, 0.052), Torso);
    }

    for (int Index = 0; Index < 2; ++Index)
    {
        auto& Side = Sides[Index];
        const auto& Joints = Body.sides[Index];
        const auto& Ski = Motion.skis[Index];
        const FRotator SkiPose(FMath::RadiansToDegrees(Ski.pitch), FMath::RadiansToDegrees(Ski.yaw),
                               FMath::RadiansToDegrees(Ski.edge));
        const FVector Ankle = Local(Joints.ankle);
        const FVector Base = Ankle - SkiPose.RotateVector(FVector::UpVector) * 0.1125;
        Place(Side.Ski, Base - SkiPose.Vector() * 0.12, Tail ? FVector::OneVector : FVector(1.51, 0.11, 0.035),
              Tail ? (SkiPose.Quaternion() * Facing).Rotator() : SkiPose);
        // Rocker bends around each ski's own transverse axis, including on edge.
        const FRotator TipPose = (SkiPose.Quaternion() * FRotator(22., 0., 0.).Quaternion()).Rotator();
        Place(Side.Shovel, Base + SkiPose.Vector() * 0.635 + TipPose.Vector() * 0.12,
              FVector(0.25, 0.125, 0.038), TipPose);
        Place(Side.Boot, Ankle, Side.bBootMesh ? FVector::OneVector : FVector(0.315, 0.14, 0.19),
              Side.bBootMesh ? (SkiPose.Quaternion() * Facing).Rotator() : SkiPose);

        const FVector Knee = Local(Joints.knee);
        Segment(Side.Shin, Ankle, Knee, Tail ? 1. : 0.16, 0.14);
        Segment(Side.Thigh, Knee, Local(Joints.socket), Tail ? 1. : 0.215, 0.19);

        const FVector Hand = Local(Joints.hand);
        const FVector Tip = Local(Joints.tip);
        const FVector Elbow = Local(Joints.elbow);
        Segment(Side.Arm, Elbow, Local(Joints.shoulder), Tail ? 1. : 0.17, 0.15);
        Segment(Side.Forearm, Hand, Elbow, Tail ? 1. : 0.14, 0.12);
        const FVector Shaft = (Hand - Tip).GetSafeNormal();
        const FQuat Wrist = FRotationMatrix::MakeFromZX(Shaft, Torso.Vector()).ToQuat();
        Place(Side.Glove, Hand, Side.bMittenMesh ? FVector::OneVector : FVector(0.15, 0.12, 0.16),
              Side.bMittenMesh ? (Wrist * Facing).Rotator() : Wrist.Rotator());
        Segment(Side.Pole, Hand + Shaft * 0.05, Tip, 0.022);
        Place(Side.Basket, Tip + Shaft * 0.085, FVector(0.135, 0.135, 0.022),
              FRotationMatrix::MakeFromZ(Shaft).Rotator());
    }
}
