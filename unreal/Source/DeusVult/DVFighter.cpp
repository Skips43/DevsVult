#include "DVFighter.h"

#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// Where the arms attach on the body (cm, relative to the body's center).
	const FVector WeaponShoulder(0.f, 38.f, 20.f);
	const FVector ShieldRest(0.f, -40.f, 5.f);
	const FVector ShieldRaised(40.f, -12.f, 25.f);
}

ADVFighter::ADVFighter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(35.f, 90.f);

	// We turn the body ourselves (toward where you walk, or toward a locked-on enemy).
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Very high acceleration and braking: the fighter goes exactly as fast as we ask,
	// right away. That makes the controls feel snappy.
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = false;
	Movement->MaxAcceleration = 6000.f;
	Movement->BrakingDecelerationWalking = 6000.f;
	Movement->GroundFriction = 8.f;

	// Basic shapes that ship with every Unreal install.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	CubeMesh = Cube.Object;
	CylinderMesh = Cylinder.Object;
	SphereMesh = Sphere.Object;
	ShapeMaterial = Material.Object;

	// The shapes are 100 cm big. The capsule is 180 cm tall, centered on the actor.
	BodyPivot = CreateDefaultSubobject<USceneComponent>(TEXT("BodyPivot"));
	BodyPivot->SetupAttachment(GetCapsuleComponent());

	Torso = MakePart(TEXT("Torso"), BodyPivot, CylinderMesh, FVector(0.f, 0.f, -25.f), FVector(0.6f, 0.6f, 1.3f));
	Head = MakePart(TEXT("Head"), BodyPivot, SphereMesh, FVector(0.f, 0.f, 62.f), FVector(0.38f));

	WeaponArm = CreateDefaultSubobject<USceneComponent>(TEXT("WeaponArm"));
	WeaponArm->SetupAttachment(BodyPivot);
	WeaponArm->SetRelativeLocation(WeaponShoulder);
	// A long thin box pointing forward from the right shoulder.
	Weapon = MakePart(TEXT("Weapon"), WeaponArm, CubeMesh, FVector(55.f, 0.f, 0.f), FVector(1.0f, 0.06f, 0.12f));
	WeaponTip = MakePart(TEXT("WeaponTip"), WeaponArm, CubeMesh, FVector(10.f, 0.f, 0.f), FVector(0.06f, 0.35f, 0.08f));

	ShieldArm = CreateDefaultSubobject<USceneComponent>(TEXT("ShieldArm"));
	ShieldArm->SetupAttachment(BodyPivot);
	ShieldArm->SetRelativeLocation(ShieldRest);
	Shield = MakePart(TEXT("Shield"), ShieldArm, CubeMesh, FVector::ZeroVector, FVector(0.08f, 0.6f, 0.8f));
}

UStaticMeshComponent* ADVFighter::MakePart(FName Name, USceneComponent* Parent, UStaticMesh* PartMesh, const FVector& Location, const FVector& Scale)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Part->SetupAttachment(Parent);
	Part->SetStaticMesh(PartMesh);
	Part->SetRelativeLocation(Location);
	Part->SetRelativeScale3D(Scale);
	// Only the capsule collides. The shapes are just for looks.
	Part->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Part->SetGenerateOverlapEvents(false);
	Part->SetCanEverAffectNavigation(false);
	return Part;
}

void ADVFighter::BeginPlay()
{
	Super::BeginPlay();

	BodyMaterial = Paint(Torso, BodyColor);
	Head->SetMaterial(0, BodyMaterial);
	UMaterialInstanceDynamic* Steel = Paint(Weapon, WeaponColor);
	WeaponTip->SetMaterial(0, Steel);
	Paint(Shield, ShieldColor);
}

UMaterialInstanceDynamic* ADVFighter::Paint(UStaticMeshComponent* Part, const FLinearColor& Color)
{
	UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(ShapeMaterial, this);
	if (Mat)
	{
		Mat->SetVectorParameterValue(TEXT("Color"), Color);
		Part->SetMaterial(0, Mat);
	}
	return Mat;
}

FVector ADVFighter::GetFacing() const
{
	FVector Forward = GetActorForwardVector();
	Forward.Z = 0.f;
	return Forward.GetSafeNormal();
}

void ADVFighter::FaceDirection(const FVector& Dir, float Weight)
{
	if (Dir.SizeSquared2D() < 0.0001f)
	{
		return;
	}
	const float TargetYaw = Dir.Rotation().Yaw;
	FRotator Rotation = GetActorRotation();
	Rotation.Yaw += FMath::FindDeltaAngleDegrees(Rotation.Yaw, TargetYaw) * FMath::Clamp(Weight, 0.f, 1.f);
	Rotation.Pitch = 0.f;
	Rotation.Roll = 0.f;
	SetActorRotation(Rotation);
}

void ADVFighter::MoveFlat(const FVector& Velocity)
{
	const FVector Flat(Velocity.X, Velocity.Y, 0.f);
	const float Speed = Flat.Size();
	if (Speed > 1.f)
	{
		GetCharacterMovement()->MaxWalkSpeed = Speed;
		AddMovementInput(Flat / Speed, 1.f);
	}
	// No input: the high braking stops us almost instantly.
}

void ADVFighter::ApplyPose(const FDVPose& Pose)
{
	BodyPivot->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -Pose.BodyDrop), FRotator(Pose.BodyPitch, 0.f, 0.f));
	WeaponArm->SetRelativeLocationAndRotation(
		WeaponShoulder + FVector(Pose.WeaponForward, 0.f, 0.f),
		FRotator(Pose.WeaponPitch, Pose.WeaponYaw, 0.f));
	const float Raise = FMath::Clamp(Pose.ShieldRaise, 0.f, 1.f);
	ShieldArm->SetRelativeLocationAndRotation(
		FMath::Lerp(ShieldRest, ShieldRaised, Raise),
		FRotator(0.f, FMath::Lerp(0.f, 25.f, Raise), 0.f));
}

void ADVFighter::SetTint(const FLinearColor* Tint)
{
	if (BodyMaterial)
	{
		const FLinearColor Color = Tint ? FMath::Lerp(BodyColor, *Tint, 0.75f) : BodyColor;
		BodyMaterial->SetVectorParameterValue(TEXT("Color"), Color);
	}
}
