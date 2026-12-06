#include "DVEnemy.h"

#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DVKnight.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

using namespace DV;
using namespace DV::Tuning;

namespace
{
	constexpr float ChopTime = 0.25f;
}

ADVEnemy::ADVEnemy()
{
	// An (empty) AI controller lets the enemy use the character movement system.
	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	BodyColor = FLinearColor(0.45f, 0.3f, 0.2f); // leather and fur
	WeaponColor = FLinearColor(0.35f, 0.25f, 0.15f); // wooden haft
	ShieldColor = FLinearColor(0.5f, 0.33f, 0.15f);

	// Axe: a shorter haft with a wide head at the end.
	Weapon->SetRelativeLocation(FVector(40.f, 0.f, 0.f));
	Weapon->SetRelativeScale3D(FVector(0.8f, 0.05f, 0.05f));
	WeaponTip->SetRelativeLocation(FVector(72.f, 0.f, 8.f));
	WeaponTip->SetRelativeScale3D(FVector(0.15f, 0.04f, 0.3f));

	// Round shield: a flat cylinder turned to face forward.
	Shield->SetStaticMesh(CylinderMesh);
	Shield->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
	Shield->SetRelativeScale3D(FVector(0.75f, 0.75f, 0.08f));
}

void ADVEnemy::Tick(float Dt)
{
	Super::Tick(Dt);
	AttackCooldown -= Dt;
	FlashTimer -= Dt;
	ChopTimer -= Dt;

	ADVKnight* Player = Cast<ADVKnight>(UGameplayStatics::GetPlayerPawn(this, 0));
	FVector ToPlayer = FVector::ZeroVector;
	float Distance = TNumericLimits<float>::Max();
	if (Player)
	{
		FVector Offset = Player->GetActorLocation() - GetActorLocation();
		Offset.Z = 0.f;
		Distance = Offset.Size();
		ToPlayer = Offset.GetSafeNormal();
	}
	const bool bPlayerAlive = Player && !Player->IsDead();

	FVector Horizontal = FVector::ZeroVector;
	switch (State)
	{
	case EEnemyState::Idle:
		if (bPlayerAlive && Distance < EnemySightRange)
		{
			SetState(EEnemyState::Chase);
		}
		break;
	case EEnemyState::Chase:
		if (!bPlayerAlive)
		{
			SetState(EEnemyState::Idle);
			break;
		}
		FaceDirection(ToPlayer, Dt * 8.f);
		if (Distance > EnemyAttackRange - 40.f)
		{
			Horizontal = ToPlayer * EnemySpeed;
		}
		if (Distance <= EnemyAttackRange && AttackCooldown <= 0.f)
		{
			SetState(EEnemyState::Windup, EnemyWindup);
		}
		break;
	case EEnemyState::Windup:
		FaceDirection(ToPlayer, Dt * 4.f);
		StateTimer -= Dt;
		if (StateTimer <= 0.f)
		{
			SwingAtPlayer(Player, Distance, ToPlayer);
		}
		break;
	case EEnemyState::Guard:
		FaceDirection(ToPlayer, Dt * 8.f);
		// Guard, recover and stunned all just wait for their timer.
		[[fallthrough]];
	case EEnemyState::Recover:
	case EEnemyState::Stunned:
		StateTimer -= Dt;
		if (StateTimer <= 0.f)
		{
			SetState(EEnemyState::Chase);
		}
		break;
	case EEnemyState::Dead:
		StateTimer -= Dt;
		if (StateTimer <= 0.f)
		{
			Destroy(); // remove the body from the world
			return;
		}
		break;
	}

	MoveFlat(Horizontal);
	UpdateLook(Dt);
}

void ADVEnemy::SetState(EEnemyState NewState, float Timer)
{
	State = NewState;
	StateTimer = Timer;
}

void ADVEnemy::NoticeIncomingAttack(EAttackKind Kind)
{
	const bool bCanReact = State == EEnemyState::Chase || State == EEnemyState::Idle;
	if (bCanReact && Kind == EAttackKind::Light && FMath::FRand() < EnemyBlockChance)
	{
		SetState(EEnemyState::Guard, EnemyGuardTime);
	}
}

EHitOutcome ADVEnemy::ReceiveAttack(EAttackKind Kind)
{
	FEnemyDefense Defense;
	Defense.bDead = IsDead();
	Defense.bGuarding = IsGuarding();
	Defense.bStunned = IsStunned();
	Defense.Health = Health;
	Defense.Armor = Armor;

	const FEnemyHit Hit = ResolveEnemyHit(Defense, Kind);
	if (Hit.Damage > 0.f)
	{
		Health = FMath::Max(Health - Hit.Damage, 0.f);
		FlashTimer = 0.1f;
	}
	switch (Hit.Outcome)
	{
	case EHitOutcome::Killed:
		Die();
		break;
	case EHitOutcome::GuardBroken:
		SetState(EEnemyState::Stunned, EnemyGuardBreakStun);
		break;
	case EHitOutcome::Hit:
		// Getting hit interrupts a wind-up.
		if (State == EEnemyState::Windup)
		{
			SetState(EEnemyState::Recover, 0.4f);
		}
		break;
	default:
		break;
	}
	return Hit.Outcome;
}

void ADVEnemy::Die()
{
	SetState(EEnemyState::Dead, 3.f);
	// Stop blocking the way once dead.
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCharacterMovement()->DisableMovement();
}

/** The wind-up is over: strike! The player decides if it was parried, blocked or dodged. */
void ADVEnemy::SwingAtPlayer(ADVKnight* Player, float Distance, const FVector& ToPlayer)
{
	AttackCooldown = 1.f + FMath::FRand() * 1.5f;
	ChopTimer = ChopTime;
	const bool bInReach = Player
		&& Distance <= EnemyAttackRange + 30.f
		&& FVector::DotProduct(GetFacing(), ToPlayer) > 0.5f;
	if (!bInReach)
	{
		SetState(EEnemyState::Recover, EnemyRecovery); // swung at air
		return;
	}
	const EDefenseResult Result = Player->ReceiveAttack(EnemyDamage);
	if (Result == EDefenseResult::Parried)
	{
		SetState(EEnemyState::Stunned, EnemyParryStun);
	}
	else
	{
		SetState(EEnemyState::Recover, EnemyRecovery);
	}
}

/** Pose and color tell you what the enemy is doing. */
void ADVEnemy::UpdateLook(float Dt)
{
	FDVPose Pose;
	Pose.WeaponYaw = 10.f;
	ShieldRaise = FMath::FInterpTo(ShieldRaise, State == EEnemyState::Guard ? 1.f : 0.f, Dt, 20.f);
	Pose.ShieldRaise = ShieldRaise;

	if (State == EEnemyState::Windup)
	{
		// Raise the axe high while glowing red...
		const float T = 1.f - FMath::Clamp(StateTimer / EnemyWindup, 0.f, 1.f);
		Pose.WeaponPitch = FMath::Lerp(-20.f, 85.f, T);
	}
	else if (ChopTimer > 0.f)
	{
		// ...then chop down.
		const float T = FMath::Clamp((ChopTime - ChopTimer) / 0.08f, 0.f, 1.f);
		Pose.WeaponPitch = FMath::Lerp(85.f, -45.f, T);
	}

	if (State == EEnemyState::Stunned)
	{
		Pose.BodyPitch = 12.f + 6.f * FMath::Sin(StateTimer * 12.f); // wobbling
	}
	else if (State == EEnemyState::Dead)
	{
		Pose.BodyPitch = 90.f;
		Pose.BodyDrop = 55.f;
	}
	ApplyPose(Pose);

	static const FLinearColor White(1.f, 1.f, 1.f);
	static const FLinearColor Red(1.f, 0.05f, 0.05f);
	static const FLinearColor Yellow(1.f, 0.85f, 0.1f);
	static const FLinearColor Blue(0.2f, 0.45f, 1.f);
	const FLinearColor* Tint = nullptr;
	if (FlashTimer > 0.f)
	{
		Tint = &White; // you hit it
	}
	else if (State == EEnemyState::Windup)
	{
		Tint = &Red; // about to hit: parry or roll!
	}
	else if (State == EEnemyState::Stunned)
	{
		Tint = &Yellow; // dazed: attack now
	}
	else if (State == EEnemyState::Guard)
	{
		Tint = &Blue; // guarding: use the heavy attack
	}
	SetTint(Tint);
}
