// The player's knight.
//
// The knight is always in exactly one "state" (see EKnightState): free to move,
// attacking, rolling, blocking, staggered or dead. Each frame (Tick) we look at the
// state and the keys being pressed, and decide what happens next. This is called a
// "state machine" and it's how most action games handle combat.
#pragma once

#include "CoreMinimal.h"
#include "DVFighter.h"
#include "DVCombatRules.h"
#include "DVKnight.generated.h"

class ADVEnemy;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class USpringArmComponent;
struct FInputActionValue;

UENUM()
enum class EKnightState : uint8
{
	Free,      // walking, running or standing
	Attacking, // swinging the sword
	Rolling,
	Blocking,  // holding the guard up
	Staggered, // knocked off balance after your guard broke
	Dead,
};

UCLASS()
class DEUSVULT_API ADVKnight : public ADVFighter
{
	GENERATED_BODY()

public:
	ADVKnight();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	/** Called by an enemy when its blow reaches us. Returns what happened so the enemy can react. */
	DV::EDefenseResult ReceiveAttack(float Damage);

	/** Back to full health at this spot (used by "press R to restart"). */
	void Revive(const FVector& Location);

	// ---- Read by the HUD ----
	bool IsDead() const { return State == EKnightState::Dead; }
	float GetHealth() const { return Health; }
	float GetStamina() const { return Stamina; }
	ADVEnemy* GetLockTarget() const { return LockTarget.Get(); }
	FString GetMessage() const { return MessageTimer > 0.f ? Message : FString(); }

	/** Turning speed of the camera with the mouse. */
	UPROPERTY(EditAnywhere, Category = "Controls")
	float MouseSensitivity = 0.2f;

protected:
	virtual void BeginPlay() override;

private:
	// ---- Each frame ----
	void ChooseNextAction(const FVector& MoveDir, bool bRoll, bool bLight, bool bHeavy);
	void Strike();
	void WarnEnemies(DV::EAttackKind Kind);
	void LoseHealth(float Amount);
	void SpendStamina(float Amount);
	void RegenStamina(float DeltaSeconds);
	FVector CameraRelativeInput() const;
	void ToggleLockOn();
	void DropDeadLockTarget();
	void FollowLockTarget(float DeltaSeconds);
	void UpdateCameraShake(float DeltaSeconds);
	void UpdatePose(float DeltaSeconds);
	void ShowMessage(const FString& Text);
	void SetState(EKnightState NewState, float Timer = 0.f);

	// ---- Controls ----
	void CreateControls();
	void OnMove(const FInputActionValue& Value);
	void OnMoveStop();
	void OnLook(const FInputActionValue& Value);
	void OnSprintStart() { bSprintHeld = true; }
	void OnSprintStop() { bSprintHeld = false; }
	void OnBlockStart() { bBlockHeld = true; }
	void OnBlockStop() { bBlockHeld = false; }
	void OnRoll() { bRollPressed = true; }
	void OnLightAttack() { bLightPressed = true; }
	void OnHeavyAttack() { bHeavyPressed = true; }
	void OnLockOn() { bLockOnPressed = true; }
	void OnRestart() { bRestartPressed = true; }

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> Controls;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> SprintAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> RollAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LightAttackAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> HeavyAttackAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> BlockAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LockOnAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> RestartAction;


	// ---- Combat state ----
	EKnightState State = EKnightState::Free;
	/** Counts up in Attacking/Rolling/Blocking, down in Staggered. */
	float StateTimer = 0.f;
	DV::EAttackKind AttackKind = DV::EAttackKind::Light;
	/** Stops one swing from hitting twice. */
	bool bHitDone = false;
	FVector RollDir = FVector::ForwardVector;

	float Health = DV::Tuning::PlayerMaxHealth;
	float Stamina = DV::Tuning::PlayerMaxStamina;
	/** Seconds since we last spent stamina (regen waits a moment). */
	float SinceStaminaUsed = 10.f;

	TWeakObjectPtr<ADVEnemy> LockTarget;

	// ---- Feedback ----
	FString Message;
	float MessageTimer = 0.f;
	float Shake = 0.f;
	float HitReactTimer = 0.f;
	float HurtFlash = 0.f; // body flashes red when you lose health
	float ShieldRaise = 0.f;

	// ---- Input, filled by the On... functions and read in Tick ----
	FVector2D MoveInput = FVector2D::ZeroVector;
	bool bSprintHeld = false;
	bool bBlockHeld = false;
	bool bRollPressed = false;
	bool bLightPressed = false;
	bool bHeavyPressed = false;
	bool bLockOnPressed = false;
	bool bRestartPressed = false;
};
