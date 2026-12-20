#include "SkiRig.h"
#include "SkiMotion.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

void USkiRig::Build()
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

    Shell = Part(Sphere, Red);
    Pack = Part(Sphere, Slate);
    Hood = Part(Sphere, Red);
    Helmet = Part(Sphere, Ink);
    Strap = Part(Cylinder, White);
    for (auto& Side : Sides)
    {
        Side.Ski = Part(Cube, Ink);
        Side.Shovel = Part(Cube, Red);
        Side.Boot = Part(Cube, White);
        Side.Shin = Part(Sphere, Slate);
        Side.Thigh = Part(Sphere, Ink);
        Side.Arm = Part(Sphere, Red);
        Side.Forearm = Part(Sphere, Red);
        Side.Glove = Part(Sphere, Ink);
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
}

void USkiRig::Pose(const JapowSim::SkiMotion& Motion, float LeftHeight, float RightHeight)
{
    const float Bank = Motion.bank;
    const float Heading = FMath::RadiansToDegrees(Motion.heading + Motion.slip);
    const FRotator SkiPose(FMath::RadiansToDegrees(Motion.pitch), Heading, FMath::RadiansToDegrees(Bank));
    const FRotator Torso(-10, Heading * 0.25f, FMath::RadiansToDegrees(Bank) * 0.35f);
    const FVector Forward = FRotator(0, Heading, 0).Vector();
    const FVector Right(-Forward.Y, Forward.X, 0);
    const FVector Hip(-0.17 - 0.7 * Motion.pitch, 0.46 * Bank,
        0.74 + 0.5 * (LeftHeight + RightHeight) - 0.19 * FMath::Abs(Bank));
    const FVector Shoulder = Hip + Torso.RotateVector(FVector(0.12, 0, 0.48));
    Place(Shell, (Hip + Shoulder) * 0.5, FVector(0.38, 0.5, 0.71), Torso);
    Place(Pack, Hip + Torso.RotateVector(FVector(-0.14, 0, 0.28)), FVector(0.21, 0.32, 0.48), Torso);
    Place(Hood, Shoulder, FVector(0.4, 0.44, 0.21), Torso);
    const FVector Head = Shoulder + FVector(0.065, 0, 0.2);
    Place(Helmet, Head, FVector(0.32, 0.30, 0.33), Torso);
    Place(Strap, Head, FVector(0.328, 0.308, 0.052), Torso);

    for (int Index = 0; Index < 2; ++Index)
    {
        auto& Side = Sides[Index];
        const double Sign = Index == 0 ? -1. : 1.;
        const FVector Foot = Right * (Sign * 0.20) + FVector(0, 0, Index == 0 ? LeftHeight : RightHeight);
        const FVector Ankle = Foot + FVector(0, 0, 0.10);
        const FVector Knee = Ankle + Forward * (0.17 + 0.1 * FMath::Abs(Bank)) + FVector(0, 0.24 * Bank, 0.34);
        Place(Side.Ski, Foot - SkiPose.Vector() * 0.12, FVector(1.51, 0.11, 0.035), SkiPose);
        FRotator TipPose = SkiPose;
        TipPose.Pitch += 22;
        Place(Side.Shovel, Foot + SkiPose.Vector() * 0.635 + TipPose.Vector() * 0.12,
              FVector(0.25, 0.125, 0.038), TipPose);
        Place(Side.Boot, Ankle, FVector(0.315, 0.14, 0.19), SkiPose);
        Segment(Side.Shin, Ankle, Knee, 0.16, 0.14);
        Segment(Side.Thigh, Knee, Hip + Right * (0.12 * Sign), 0.215, 0.19);

        const FVector Joint = Shoulder + Torso.RotateVector(FVector(0, Sign * 0.22, -0.05));
        const FVector Elbow = Joint + FVector(-0.07, 0.21 * Sign, -0.22);
        const FVector Hand = Elbow + FVector(0.30, 0.12 * Sign, -0.09 - Sign * Bank * 0.22);
        const FVector Basket = Hand + FVector(-0.88, 0.2 * Sign, -0.76);
        Segment(Side.Arm, Joint, Elbow, 0.17, 0.15);
        Segment(Side.Forearm, Elbow, Hand, 0.14, 0.12);
        Place(Side.Glove, Hand, FVector(0.15, 0.12, 0.16));
        Segment(Side.Pole, Hand, Basket, 0.019);
        Place(Side.Basket, Basket, FVector(0.1, 0.1, 0.018));
    }
}
