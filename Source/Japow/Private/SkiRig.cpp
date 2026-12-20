#include "SkiRig.h"
#include "SkiMotion.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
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
    auto Garment = [&](const TCHAR* Name)
    {
        const FString Path = FString::Printf(TEXT("/Game/Kit/%s.%s"), Name, Name);
        auto* Shape = LoadObject<UStaticMesh>(nullptr, *Path);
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
    for (auto& Side : Sides)
    {
        Side.Ski = bOtter ? Garment(TEXT("Runner")) : Part(Cube, Ink);
        Side.Shovel = Part(Cube, Red);
        Side.Boot = Part(Cube, White);
        Side.Shin = bOtter ? Garment(TEXT("Bib")) : Part(Sphere, Slate);
        Side.Thigh = bOtter ? Garment(TEXT("Bib")) : Part(Sphere, Ink);
        Side.Arm = bOtter ? Garment(TEXT("Sleeve")) : Part(Sphere, Red);
        Side.Forearm = bOtter ? Garment(TEXT("Sleeve")) : Part(Sphere, Red);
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

// Equal-length links meet on the perpendicular bisector. Project a bend guide
// into that plane each frame so the joint stays on the same side through turns.
FVector BendDirection(const FVector& Axis, const FVector& Guide)
{
    FVector Bend = Guide - Axis * FVector::DotProduct(Guide, Axis);
    if (!Bend.Normalize())
    {
        Bend = FRotationMatrix::MakeFromZ(Axis).GetUnitAxis(EAxis::X);
    }
    return Bend;
}

FVector BendJoint(const FVector& Start, const FVector& End, const FVector& Guide, double Link)
{
    const FVector Span = End - Start;
    const FVector Bend = BendDirection(Span.GetSafeNormal(), Guide);
    // At full extension retain both solved endpoints, even on a deep split track.
    const double Flex = FMath::Sqrt(FMath::Max(0., Link * Link - 0.25 * Span.SizeSquared()));
    return (Start + End) * 0.5 + Bend * Flex;
}

constexpr double GripToTip = 1.14;
constexpr double ArmLink = 0.33;

FVector PoleGrip(const FVector& Joint, const FVector& Aim, const FVector& Tip)
{
    // First try the preferred grip on the pole sphere. If the arm cannot
    // reach, slide along that sphere to its intersection with the arm's reach.
    constexpr double Reach = 2. * ArmLink - 0.015;
    const FVector Grip = Tip + (Aim - Tip).GetSafeNormal() * GripToTip;
    if ((Grip - Joint).SizeSquared() <= Reach * Reach)
    {
        return Grip;
    }

    const FVector Span = Tip - Joint;
    const double Distance = Span.Size();
    const FVector Axis = Span.GetSafeNormal();
    // A late release can leave the fixed tip beyond the combined reach.
    // Keep the tip pinned and the glove within reach of the shoulder.
    const double Along = FMath::Clamp((Distance * Distance + Reach * Reach - GripToTip * GripToTip)
                                      / (2. * FMath::Max(Distance, 0.001)), -Reach, Reach);
    const double Radius = FMath::Sqrt(FMath::Max(0., Reach * Reach - Along * Along));
    return Joint + Axis * Along + BendDirection(Axis, Aim - Joint) * Radius;
}
}

void USkiRig::Pose(const JapowSim::SkiMotion& Motion, float LeftHeight, float RightHeight)
{
    // The root already follows the slope. Convert absolute normal heights to
    // the moving pivot once; boot offsets are already in these slope axes.
    const double Mid = Motion.skis[0].height - LeftHeight;
    const FVector Up = FVector::UpVector;
    const FVector Travel(FMath::Cos(Motion.heading), FMath::Sin(Motion.heading), 0.);
    const FVector Across(-Travel.Y, Travel.X, 0.);
    const FVector Hip = Up * (Motion.hipHeight - Mid)
        - Travel * (0.15 + Motion.hipSetback + 0.11 * FMath::Min(Motion.trim, 0.f)) + Across * (0.41 * FMath::Sin(Motion.lean) + Motion.edgeCatch * 0.22);
    const double LeftLoad = Motion.skis[0].load;
    const double RightLoad = Motion.skis[1].load;
    const double Transfer = (LeftLoad - RightLoad) / FMath::Max(LeftLoad + RightLoad, 1.);

    // The pelvis moves across the skis while the chest looks down the line.
    const FRotator Torso(-19. - 18. * Motion.skid - 12. * Motion.flexion + 6. * Motion.trim, FMath::RadiansToDegrees(Motion.torsoYaw),
                         FMath::RadiansToDegrees(0.30f * Motion.lean + Motion.edgeCatch));
    const FVector Shoulder = Hip + Torso.RotateVector(FVector(0., 0., 0.50));
    const FVector Forward(FMath::Cos(Motion.torsoYaw), FMath::Sin(Motion.torsoYaw), 0.);
    const FVector Right(-Forward.Y, Forward.X, 0.);
    const FVector Head = Shoulder + Torso.RotateVector(FVector(0.025, 0., 0.24));
    const FQuat Facing = FRotator(0., -90., 0.).Quaternion();
    if (Tail)
    {
        Place(Shell, (Hip + Shoulder) * 0.5, FVector::OneVector, (Torso.Quaternion() * Facing).Rotator());
        const FRotator Look(-12., FMath::RadiansToDegrees(Motion.heading * 0.45f), Torso.Roll * 0.45);
        Place(HeadMesh, Head, FVector(1.06), (Look.Quaternion() * Facing).Rotator());
        Segment(Tail, Hip - Travel * 0.58 - Up * 0.20 - Across * (Motion.lean * 0.31), Hip, 1.);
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
        const double Sign = Index == 0 ? -1. : 1.;
        const auto& Ski = Motion.skis[Index];
        const FRotator SkiPose(FMath::RadiansToDegrees(Ski.pitch), FMath::RadiansToDegrees(Ski.yaw),
                               FMath::RadiansToDegrees(Ski.edge));
        const FVector Foot(Ski.offsetX, Ski.offsetY, Index == 0 ? LeftHeight : RightHeight);
        const FVector Base = Foot + SkiPose.RotateVector(Up) * 0.0175;
        const FVector Ankle = Base + SkiPose.RotateVector(Up) * 0.1125;
        Place(Side.Ski, Base - SkiPose.Vector() * 0.12, Tail ? FVector::OneVector : FVector(1.51, 0.11, 0.035),
              Tail ? (SkiPose.Quaternion() * Facing).Rotator() : SkiPose);
        // Rocker bends around each ski's own transverse axis, including on edge.
        const FRotator TipPose = (SkiPose.Quaternion() * FRotator(22., 0., 0.).Quaternion()).Rotator();
        Place(Side.Shovel, Base + SkiPose.Vector() * 0.635 + TipPose.Vector() * 0.12,
              FVector(0.25, 0.125, 0.038), TipPose);
        Place(Side.Boot, Ankle, FVector(0.315, 0.14, 0.19), SkiPose);

        // Raise the loaded hip slightly and fold the unloaded leg underneath.
        const FVector Socket = Hip + Across * (Sign * 0.12) - Up * (Sign * Transfer * 0.035);
        const FVector KneeGuide = SkiPose.RotateVector(FVector(1., Sign * 0.07, 0.32));
        const FVector Knee = BendJoint(Ankle, Socket, KneeGuide, 0.425);
        Segment(Side.Shin, Ankle, Knee, Tail ? 1. : 0.16, 0.14);
        Segment(Side.Thigh, Knee, Socket, Tail ? 1. : 0.215, 0.19);

        const FVector Joint = Shoulder + Torso.RotateVector(FVector(0, Sign * 0.22, -0.05));
        const FVector Out = Right * Sign;
        const FVector Carry = Joint + Forward * 0.32 + Out * (0.22 + 0.38 * FMath::Abs(Motion.edgeCatch)) - Up * (0.17 + Sign * Transfer * 0.06);
        const double Drop = FMath::Clamp(Carry.Z - 0.18, 0.25, 0.90);
        const double Trail = FMath::Sqrt(GripToTip * GripToTip - Drop * Drop - 0.24 * 0.24);
        FVector Tip = Carry - Forward * Trail + Out * 0.24 - Up * Drop;
        FVector Hand = Carry;
        if (Motion.pole.side == Index)
        {
            const FVector Contact(Motion.pole.x - Motion.x, Motion.pole.y - Motion.y, Motion.pole.z - Mid);
            const double Reach = Motion.pole.planted ? 1. : FMath::SmoothStep(0.f, 1.f, Motion.pole.reach);
            // Rotate a rigid pole about the wrist. Interpolating the basket
            // linearly used to lever the glove above the shoulder mid-swing.
            const FVector Aim = Carry + (Forward * 0.12 + Out * 0.05 + Up * 0.06) * Reach;
            const FVector Grip = PoleGrip(Joint, Aim, Contact);
            const FVector ShaftDir = FMath::Lerp(Tip - Carry, Contact - Grip, Reach).GetSafeNormal();
            Hand = FMath::Lerp(Carry, Grip, Reach);
            Tip = Motion.pole.planted ? Contact : Hand + ShaftDir * GripToTip;
        }

        const FVector Elbow = BendJoint(Joint, Hand, Out * 0.65 - Forward * 0.55 - Up, ArmLink);
        Segment(Side.Arm, Elbow, Joint, Tail ? 1. : 0.17, 0.15);
        Segment(Side.Forearm, Hand, Elbow, Tail ? 1. : 0.14, 0.12);
        Place(Side.Glove, Hand, FVector(0.15, 0.12, 0.16));
        const FVector Shaft = (Hand - Tip).GetSafeNormal();
        Segment(Side.Pole, Hand + Shaft * 0.05, Tip, 0.022);
        Place(Side.Basket, Tip + Shaft * 0.085, FVector(0.135, 0.135, 0.022),
              FRotationMatrix::MakeFromZ(Shaft).Rotator());
    }
}
