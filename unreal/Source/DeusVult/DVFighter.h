// What the knight and the enemies have in common: a simple body made of basic shapes
// (placeholder art until we bring in real models and animations from Fab), plus
// helpers for turning and moving.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "DVFighter.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

/** How the shape-body is posed this frame. Angles in degrees, distances in cm. */
struct FDVPose
{
	float WeaponYaw = 25.f;    // weapon arm: + swings to the right, - to the left
	float WeaponPitch = -20.f; // + raises the weapon, - lowers it
	float WeaponForward = 0.f; // pushes the weapon forward (thrusts)
	float ShieldRaise = 0.f;   // 0 = shield at the side, 1 = shield in front of the body
	float BodyPitch = 0.f;     // + leans/falls backwards, - forwards
	float BodyDrop = 0.f;      // crouch (lowers the whole body)
};

UCLASS(Abstract)
class DEUSVULT_API ADVFighter : public ACharacter
{
	GENERATED_BODY()

public:
	ADVFighter();

	/** The flat direction the body is facing. */
	FVector GetFacing() const;

protected:
	virtual void BeginPlay() override;

	/** Smoothly turn toward Dir. Weight 0..1 (1 = snap instantly). */
	void FaceDirection(const FVector& Dir, float Weight);

	/** Walk with this velocity (cm/s, only X and Y are used). */
	void MoveFlat(const FVector& Velocity);

	void ApplyPose(const FDVPose& Pose);

	/** Color the body to show what the fighter is doing. nullptr = normal colors. */
	void SetTint(const FLinearColor* Tint);

	// ---- The body parts ----
	UPROPERTY(VisibleAnywhere, Category = "Body")
	TObjectPtr<USceneComponent> BodyPivot;

	UPROPERTY(VisibleAnywhere, Category = "Body")
	TObjectPtr<UStaticMeshComponent> Torso;

	UPROPERTY(VisibleAnywhere, Category = "Body")
	TObjectPtr<UStaticMeshComponent> Head;

	UPROPERTY(VisibleAnywhere, Category = "Body")
	TObjectPtr<USceneComponent> WeaponArm;

	UPROPERTY(VisibleAnywhere, Category = "Body")
	TObjectPtr<UStaticMeshComponent> Weapon;

	/** Sword crossguard or axe head. */
	UPROPERTY(VisibleAnywhere, Category = "Body")
	TObjectPtr<UStaticMeshComponent> WeaponTip;

	UPROPERTY(VisibleAnywhere, Category = "Body")
	TObjectPtr<USceneComponent> ShieldArm;

	UPROPERTY(VisibleAnywhere, Category = "Body")
	TObjectPtr<UStaticMeshComponent> Shield;

	UPROPERTY(EditAnywhere, Category = "Body")
	FLinearColor BodyColor = FLinearColor(0.55f, 0.57f, 0.6f);

	UPROPERTY(EditAnywhere, Category = "Body")
	FLinearColor WeaponColor = FLinearColor(0.8f, 0.8f, 0.85f);

	UPROPERTY(EditAnywhere, Category = "Body")
	FLinearColor ShieldColor = FLinearColor(0.85f, 0.85f, 0.8f);

	// Engine shapes, usable by subclasses to change the look.
	UPROPERTY()
	TObjectPtr<UStaticMesh> CubeMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CylinderMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> SphereMesh;

private:
	UStaticMeshComponent* MakePart(FName Name, USceneComponent* Parent, UStaticMesh* PartMesh, const FVector& Location, const FVector& Scale);
	UMaterialInstanceDynamic* Paint(UStaticMeshComponent* Part, const FLinearColor& Color);

	UPROPERTY()
	TObjectPtr<UMaterialInterface> ShapeMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BodyMaterial;
};
