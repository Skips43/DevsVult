#include "DVKnight.h"

#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "DVEnemy.h"
#include "DVGameMode.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

using namespace DV;
using namespace DV::Tuning;

ADVKnight::ADVKnight()
{
	BodyColor = FLinearColor(0.55f, 0.57f, 0.62f); // steel mail
	ShieldColor = FLinearColor(0.9f, 0.88f, 0.82f);

	// A camera on a "selfie stick" behind the knight. The mouse turns the stick.
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 420.f;
	CameraBoom->TargetOffset = FVector(0.f, 0.f, 70.f);
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
}

void ADVKnight::BeginPlay()
{
	Super::BeginPlay();
	Health = PlayerMaxHealth;
	Stamina = PlayerMaxStamina;
}

// ======================= Controls =======================

void ADVKnight::CreateControls()
{
	if (Controls)
	{
		return;
	}
	// Normally these are assets made in the editor. Making them in code means the
	// project works right after building, with nothing to set up by hand.
	auto NewAction = [this](const TCHAR* Name, EInputActionValueType Type)
	{
		UInputAction* Action = NewObject<UInputAction>(this, FName(Name));
		Action->ValueType = Type;
		return Action;
	};
	MoveAction = NewAction(TEXT("IA_Move"), EInputActionValueType::Axis2D);
	LookAction = NewAction(TEXT("IA_Look"), EInputActionValueType::Axis2D);
	SprintAction = NewAction(TEXT("IA_Sprint"), EInputActionValueType::Boolean);
	RollAction = NewAction(TEXT("IA_Roll"), EInputActionValueType::Boolean);
	LightAttackAction = NewAction(TEXT("IA_LightAttack"), EInputActionValueType::Boolean);
	HeavyAttackAction = NewAction(TEXT("IA_HeavyAttack"), EInputActionValueType::Boolean);
	BlockAction = NewAction(TEXT("IA_Block"), EInputActionValueType::Boolean);
	LockOnAction = NewAction(TEXT("IA_LockOn"), EInputActionValueType::Boolean);
	RestartAction = NewAction(TEXT("IA_Restart"), EInputActionValueType::Boolean);

	Controls = NewObject<UInputMappingContext>(this, TEXT("IMC_DeusVult"));

	// WASD becomes one 2D direction: X = right/left, Y = forward/back.
	// (Add the modifiers right after each MapKey: the next MapKey may move the list in memory.)
	{
		FEnhancedActionKeyMapping& W = Controls->MapKey(MoveAction, EKeys::W);
		W.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Controls)); // X -> Y
	}
	{
		FEnhancedActionKeyMapping& S = Controls->MapKey(MoveAction, EKeys::S);
		S.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Controls));
		S.Modifiers.Add(NewObject<UInputModifierNegate>(Controls));
	}
	{
		FEnhancedActionKeyMapping& A = Controls->MapKey(MoveAction, EKeys::A);
		A.Modifiers.Add(NewObject<UInputModifierNegate>(Controls));
	}
	Controls->MapKey(MoveAction, EKeys::D);
	Controls->MapKey(LookAction, EKeys::Mouse2D);
	Controls->MapKey(SprintAction, EKeys::LeftShift);
	Controls->MapKey(RollAction, EKeys::SpaceBar);
	Controls->MapKey(LightAttackAction, EKeys::LeftMouseButton);
	Controls->MapKey(HeavyAttackAction, EKeys::F);
	Controls->MapKey(BlockAction, EKeys::RightMouseButton);
	Controls->MapKey(LockOnAction, EKeys::Tab);
	Controls->MapKey(RestartAction, EKeys::R);
}

void ADVKnight::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	CreateControls();

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		// Mouse goes to the game (hidden), and the camera can't flip over.
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
		if (PC->PlayerCameraManager)
		{
			PC->PlayerCameraManager->ViewPitchMin = -60.f;
			PC->PlayerCameraManager->ViewPitchMax = 30.f;
		}
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Subsystem->ClearAllMappings();
			Subsystem->AddMappingContext(Controls, 0);
		}
	}

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input)
	{
		UE_LOG(LogTemp, Error, TEXT("Deus Vult: Enhanced Input is not enabled, controls won't work. Check Config/DefaultInput.ini."));
		return;
	}
	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ADVKnight::OnMove);
	Input->BindAction(MoveAction, ETriggerEvent::Completed, this, &ADVKnight::OnMoveStop);
	Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &ADVKnight::OnLook);
	Input->BindAction(SprintAction, ETriggerEvent::Started, this, &ADVKnight::OnSprintStart);
	Input->BindAction(SprintAction, ETriggerEvent::Completed, this, &ADVKnight::OnSprintStop);
	Input->BindAction(BlockAction, ETriggerEvent::Started, this, &ADVKnight::OnBlockStart);
	Input->BindAction(BlockAction, ETriggerEvent::Completed, this, &ADVKnight::OnBlockStop);
	Input->BindAction(RollAction, ETriggerEvent::Started, this, &ADVKnight::OnRoll);
	Input->BindAction(LightAttackAction, ETriggerEvent::Started, this, &ADVKnight::OnLightAttack);
	Input->BindAction(HeavyAttackAction, ETriggerEvent::Started, this, &ADVKnight::OnHeavyAttack);
	Input->BindAction(LockOnAction, ETriggerEvent::Started, this, &ADVKnight::OnLockOn);
	Input->BindAction(RestartAction, ETriggerEvent::Started, this, &ADVKnight::OnRestart);
}

void ADVKnight::OnMove(const FInputActionValue& Value)
{
	MoveInput = Value.Get<FVector2D>();
}

void ADVKnight::OnMoveStop()
{
	MoveInput = FVector2D::ZeroVector;
}

void ADVKnight::OnLook(const FInputActionValue& Value)
{
	// While locked on, the camera follows the enemy instead of the mouse.
	if (LockTarget.IsValid() || !Controller)
	{
		return;
	}
	const FVector2D Delta = Value.Get<FVector2D>();
	FRotator Rotation = Controller->GetControlRotation();
	Rotation.Yaw += Delta.X * MouseSensitivity;
	Rotation.Pitch = FMath::ClampAngle(Rotation.Pitch + Delta.Y * MouseSensitivity, -60.0, 30.0);
	Controller->SetControlRotation(Rotation);
}

// ======================= The heart of the knight =======================

void ADVKnight::Tick(float Dt)
{
	Super::Tick(Dt);

	// "Just pressed" buttons count once, then reset.
	auto Take = [](bool& bFlag) { const bool bValue = bFlag; bFlag = false; return bValue; };
	const bool bRoll = Take(bRollPressed);
	const bool bLight = Take(bLightPressed);
	const bool bHeavy = Take(bHeavyPressed);
	const bool bLockOn = Take(bLockOnPressed);
	const bool bRestart = Take(bRestartPressed);

	MessageTimer -= Dt;
	HitReactTimer -= Dt;
	HurtFlash -= Dt;

	if (State == EKnightState::Dead)
	{
		if (bRestart)
		{
			if (ADVGameMode* GameMode = GetWorld()->GetAuthGameMode<ADVGameMode>())
			{
				GameMode->RestartFight();
			}
		}
		UpdatePose(Dt);
		return;
	}

	if (bLockOn)
	{
		ToggleLockOn();
	}
	DropDeadLockTarget();

	const FVector MoveDir = CameraRelativeInput();
	FVector Horizontal = FVector::ZeroVector;

	// ---- The state machine ----
	switch (State)
	{
	case EKnightState::Free:
	{
		const bool bSprinting = bSprintHeld && !LockTarget.IsValid();
		Horizontal = MoveDir * (bSprinting ? SprintSpeed : WalkSpeed);
		if (MoveDir.Size() > 0.1f && !LockTarget.IsValid())
		{
			FaceDirection(MoveDir, Dt * 12.f);
		}
		ChooseNextAction(MoveDir, bRoll, bLight, bHeavy);
		break;
	}
	case EKnightState::Attacking:
	{
		const FAttackStats Stats = GetAttackStats(AttackKind);
		StateTimer += Dt;
		if (!bHitDone && StateTimer >= Stats.Windup)
		{
			Strike();
			bHitDone = true;
		}
		// A tiny step forward makes swings feel weighty.
		if (StateTimer < Stats.Windup)
		{
			Horizontal = GetFacing() * 150.f;
		}
		if (StateTimer >= Stats.Windup + Stats.Recovery)
		{
			SetState(EKnightState::Free);
		}
		break;
	}
	case EKnightState::Rolling:
	{
		StateTimer += Dt;
		// Fast at the start, slowing down at the end.
		const float T = FMath::Min(StateTimer / RollTime, 1.f);
		Horizontal = RollDir * RollSpeed * (1.f - T * 0.6f);
		if (StateTimer >= RollTime)
		{
			SetState(EKnightState::Free);
		}
		break;
	}
	case EKnightState::Blocking:
		Horizontal = MoveDir * WalkSpeed * 0.4f;
		if (bBlockHeld)
		{
			StateTimer += Dt;
		}
		else
		{
			SetState(EKnightState::Free);
		}
		break;
	case EKnightState::Staggered:
		StateTimer -= Dt;
		if (StateTimer <= 0.f)
		{
			SetState(EKnightState::Free);
		}
		break;
	case EKnightState::Dead:
		break;
	}

	if (LockTarget.IsValid())
	{
		FollowLockTarget(Dt);
	}
	RegenStamina(Dt);
	MoveFlat(Horizontal);
	UpdateCameraShake(Dt);
	UpdatePose(Dt);
}

void ADVKnight::SetState(EKnightState NewState, float Timer)
{
	State = NewState;
	StateTimer = Timer;
}

/** Decide what to do next when free: roll, attack, block or keep walking. */
void ADVKnight::ChooseNextAction(const FVector& MoveDir, bool bRoll, bool bLight, bool bHeavy)
{
	if (bRoll && Stamina >= RollStamina)
	{
		SpendStamina(RollStamina);
		// Roll where you're steering, or backwards if no key is held.
		RollDir = (MoveDir.Size() > 0.1f ? MoveDir : -GetFacing()).GetSafeNormal();
		if (!LockTarget.IsValid() && MoveDir.Size() > 0.1f)
		{
			FaceDirection(RollDir, 1.f);
		}
		SetState(EKnightState::Rolling);
		return;
	}
	struct FAttackPress { bool bPressed; EAttackKind Kind; };
	const FAttackPress Attacks[] = { { bLight, EAttackKind::Light }, { bHeavy, EAttackKind::Heavy } };
	for (const FAttackPress& Attack : Attacks)
	{
		const float Cost = GetAttackStats(Attack.Kind).StaminaCost;
		if (Attack.bPressed && Stamina >= Cost)
		{
			SpendStamina(Cost);
			WarnEnemies(Attack.Kind);
			AttackKind = Attack.Kind;
			bHitDone = false;
			SetState(EKnightState::Attacking);
			return;
		}
	}
	if (bBlockHeld)
	{
		SetState(EKnightState::Blocking);
	}
}

/** The moment the blade lands: hit every enemy in front of us within reach. */
void ADVKnight::Strike()
{
	const FAttackStats Stats = GetAttackStats(AttackKind);
	const FVector MyPos = GetActorLocation();
	const FVector Forward = GetFacing();
	for (TActorIterator<ADVEnemy> It(GetWorld()); It; ++It)
	{
		ADVEnemy* Enemy = *It;
		FVector ToEnemy = Enemy->GetActorLocation() - MyPos;
		ToEnemy.Z = 0.f;
		const bool bInReach = ToEnemy.Size() <= Stats.Reach;
		const bool bInFront = FVector::DotProduct(ToEnemy.GetSafeNormal(), Forward) > 0.4f;
		if (!bInReach || !bInFront)
		{
			continue;
		}
		switch (Enemy->ReceiveAttack(AttackKind))
		{
		case EHitOutcome::Blocked:
			ShowMessage(TEXT("Enemy blocked. Try a heavy (F)!"));
			break;
		case EHitOutcome::GuardBroken:
			ShowMessage(TEXT("Guard break!"));
			Shake = 0.12f;
			break;
		case EHitOutcome::Hit:
			Shake = 0.08f;
			break;
		case EHitOutcome::Killed:
			ShowMessage(TEXT("Enemy slain"));
			Shake = 0.15f;
			break;
		case EHitOutcome::Ignored:
			break;
		}
	}
}

/** Let nearby enemies know we started an attack, so they can try to block it. */
void ADVKnight::WarnEnemies(EAttackKind Kind)
{
	const FVector MyPos = GetActorLocation();
	for (TActorIterator<ADVEnemy> It(GetWorld()); It; ++It)
	{
		if (FVector::Dist(It->GetActorLocation(), MyPos) < 400.f)
		{
			It->NoticeIncomingAttack(Kind);
		}
	}
}

EDefenseResult ADVKnight::ReceiveAttack(float Damage)
{
	FPlayerDefense Defense;
	Defense.bDead = IsDead();
	Defense.bRolling = State == EKnightState::Rolling;
	Defense.RollTimer = StateTimer;
	Defense.bBlocking = State == EKnightState::Blocking;
	Defense.BlockTimer = StateTimer;
	Defense.Stamina = Stamina;

	const EDefenseResult Result = ResolvePlayerDefense(Defense);
	switch (Result)
	{
	case EDefenseResult::Dodged:
		if (!IsDead())
		{
			ShowMessage(TEXT("Dodged!"));
		}
		break;
	case EDefenseResult::Parried:
		ShowMessage(TEXT("PARRY!"));
		Shake = 0.15f;
		break;
	case EDefenseResult::Blocked:
		SpendStamina(BlockStaminaCost);
		ShowMessage(TEXT("Blocked"));
		HitReactTimer = 0.25f;
		break;
	case EDefenseResult::GuardBroken:
		ShowMessage(TEXT("Guard broken!"));
		LoseHealth(Damage);
		if (!IsDead())
		{
			SetState(EKnightState::Staggered, PlayerStaggerTime);
		}
		break;
	case EDefenseResult::Hit:
		LoseHealth(Damage);
		if (!IsDead())
		{
			HitReactTimer = 0.3f;
		}
		break;
	}
	return Result;
}

void ADVKnight::Revive(const FVector& Location)
{
	SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
	Health = PlayerMaxHealth;
	Stamina = PlayerMaxStamina;
	LockTarget.Reset();
	MessageTimer = 0.f;
	SetState(EKnightState::Free);
}

void ADVKnight::LoseHealth(float Amount)
{
	Health = FMath::Max(Health - Amount, 0.f);
	Shake = 0.2f;
	HurtFlash = 0.15f;
	if (Health <= 0.f)
	{
		SetState(EKnightState::Dead);
		LockTarget.Reset();
		ShowMessage(TEXT("You died. Press R to try again"));
	}
}

void ADVKnight::SpendStamina(float Amount)
{
	Stamina = FMath::Max(Stamina - Amount, 0.f);
	SinceStaminaUsed = 0.f;
}

void ADVKnight::RegenStamina(float Dt)
{
	SinceStaminaUsed += Dt;
	if (SinceStaminaUsed > StaminaRegenDelay && State != EKnightState::Blocking)
	{
		Stamina = FMath::Min(Stamina + StaminaRegenPerSec * Dt, PlayerMaxStamina);
	}
}

/** Turn WASD into a direction on the ground, relative to where the camera looks. */
FVector ADVKnight::CameraRelativeInput() const
{
	if (!Controller)
	{
		return FVector::ZeroVector;
	}
	const FRotator Yaw(0.f, Controller->GetControlRotation().Yaw, 0.f);
	const FRotationMatrix Matrix(Yaw);
	const FVector Dir = Matrix.GetUnitAxis(EAxis::X) * MoveInput.Y + Matrix.GetUnitAxis(EAxis::Y) * MoveInput.X;
	return Dir.GetClampedToMaxSize(1.f);
}

// ======================= Lock-on (like For Honor) =======================

void ADVKnight::ToggleLockOn()
{
	if (LockTarget.IsValid())
	{
		LockTarget.Reset();
		return;
	}
	ADVEnemy* Best = nullptr;
	float BestDistance = LockOnRange;
	for (TActorIterator<ADVEnemy> It(GetWorld()); It; ++It)
	{
		const float Distance = FVector::Dist(It->GetActorLocation(), GetActorLocation());
		if (!It->IsDead() && Distance < BestDistance)
		{
			Best = *It;
			BestDistance = Distance;
		}
	}
	LockTarget = Best;
}

void ADVKnight::DropDeadLockTarget()
{
	if (LockTarget.IsValid() && LockTarget->IsDead())
	{
		LockTarget.Reset();
	}
}

void ADVKnight::FollowLockTarget(float Dt)
{
	FVector ToTarget = LockTarget->GetActorLocation() - GetActorLocation();
	ToTarget.Z = 0.f;
	if (ToTarget.SizeSquared() < 1.f)
	{
		return;
	}
	const FVector Dir = ToTarget.GetSafeNormal();
	if (State != EKnightState::Rolling)
	{
		FaceDirection(Dir, Dt * 15.f);
	}
	if (Controller)
	{
		FRotator Rotation = Controller->GetControlRotation();
		Rotation.Yaw += FMath::FindDeltaAngleDegrees(Rotation.Yaw, Dir.Rotation().Yaw) * FMath::Min(Dt * 8.f, 1.f);
		Rotation.Pitch = FMath::Lerp(FRotator::NormalizeAxis(Rotation.Pitch), -17.0, FMath::Min(Dt * 4.0, 1.0));
		Controller->SetControlRotation(Rotation);
	}
}

// ======================= Feedback =======================

void ADVKnight::UpdateCameraShake(float Dt)
{
	Shake = FMath::Max(Shake - Dt, 0.f);
	const float Strength = Shake * 60.f;
	CameraBoom->SocketOffset = FVector(0.f, FMath::FRandRange(-0.5f, 0.5f) * Strength, FMath::FRandRange(-0.5f, 0.5f) * Strength);
}

void ADVKnight::ShowMessage(const FString& Text)
{
	Message = Text;
	MessageTimer = IsDead() ? 1.0e6f : 1.2f;
}

/** Move the shape-body's sword, shield and torso to match what the knight is doing. */
void ADVKnight::UpdatePose(float Dt)
{
	FDVPose Pose;
	ShieldRaise = FMath::FInterpTo(ShieldRaise, State == EKnightState::Blocking ? 1.f : 0.f, Dt, 25.f);
	Pose.ShieldRaise = ShieldRaise;

	switch (State)
	{
	case EKnightState::Attacking:
	{
		const FAttackStats Stats = GetAttackStats(AttackKind);
		const float Windup = FMath::Clamp(StateTimer / Stats.Windup, 0.f, 1.f);
		const float Swing = FMath::Clamp((StateTimer - Stats.Windup) / 0.1f, 0.f, 1.f);
		if (AttackKind == EAttackKind::Light)
		{
			// Draw back to the right, then slash across to the left.
			Pose.WeaponPitch = 0.f;
			Pose.WeaponYaw = StateTimer < Stats.Windup ? FMath::Lerp(25.f, 85.f, Windup) : FMath::Lerp(85.f, -75.f, Swing);
		}
		else
		{
			// Pull back, then thrust straight ahead.
			Pose.WeaponPitch = 0.f;
			Pose.WeaponYaw = 0.f;
			Pose.WeaponForward = StateTimer < Stats.Windup ? FMath::Lerp(0.f, -35.f, Windup) : FMath::Lerp(-35.f, 45.f, Swing);
		}
		break;
	}
	case EKnightState::Rolling:
	{
		const float T = FMath::Clamp(StateTimer / RollTime, 0.f, 1.f);
		Pose.BodyPitch = -360.f * T;
		Pose.BodyDrop = 35.f * FMath::Sin(PI * T);
		break;
	}
	case EKnightState::Staggered:
		Pose.BodyPitch = 15.f;
		break;
	case EKnightState::Dead:
		Pose.BodyPitch = 90.f;
		Pose.BodyDrop = 55.f;
		break;
	default:
		if (HitReactTimer > 0.f)
		{
			Pose.BodyPitch = 10.f;
		}
		break;
	}
	ApplyPose(Pose);

	static const FLinearColor HurtRed(1.f, 0.2f, 0.2f);
	SetTint(HurtFlash > 0.f && State != EKnightState::Dead ? &HurtRed : nullptr);
}
