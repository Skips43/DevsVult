// A simple enemy soldier (a barbarian with an axe and a round shield).
//
// It walks toward you, sometimes raises its guard, and attacks with a clear
// warning: its body glows RED during the wind-up. That's your cue to parry
// (tap right click just before the blow lands) or roll away (Space).
#pragma once

#include "CoreMinimal.h"
#include "DVFighter.h"
#include "DVCombatRules.h"
#include "DVEnemy.generated.h"

class ADVKnight;

UENUM()
enum class EEnemyState : uint8
{
	Idle,
	Chase,
	Windup,  // getting ready to strike (glowing red)
	Recover, // just struck, can't act for a moment
	Guard,   // holding its guard up against your light attacks (blue)
	Stunned, // dazed after a parry or guard break: hit it! (yellow)
	Dead,
};

UCLASS()
class DEUSVULT_API ADVEnemy : public ADVFighter
{
	GENERATED_BODY()

public:
	ADVEnemy();

	virtual void Tick(float DeltaSeconds) override;

	/** The player's blade reached us. */
	DV::EHitOutcome ReceiveAttack(DV::EAttackKind Kind);

	/** The player started an attack nearby. Maybe raise the guard. */
	void NoticeIncomingAttack(DV::EAttackKind Kind);

	bool IsDead() const { return State == EEnemyState::Dead; }
	bool IsGuarding() const { return State == EEnemyState::Guard; }
	bool IsStunned() const { return State == EEnemyState::Stunned; }
	float GetHealth() const { return Health; }

	UPROPERTY(EditAnywhere, Category = "Combat")
	float Health = DV::Tuning::EnemyMaxHealth;

private:
	void SetState(EEnemyState NewState, float Timer = 0.f);
	void SwingAtPlayer(ADVKnight* Player, float Distance, const FVector& ToPlayer);
	void Die();
	void UpdateLook(float DeltaSeconds);

	EEnemyState State = EEnemyState::Idle;
	/** Counts down in every state that has a duration. */
	float StateTimer = 0.f;
	DV::EArmor Armor = DV::EArmor::Mail;
	/** Wait before the next attack, so it doesn't swing nonstop. */
	float AttackCooldown = 1.f;
	/** White flash when hit. */
	float FlashTimer = 0.f;
	/** Counts down after the axe comes down (for the chop animation). */
	float ChopTimer = 0.f;
	float ShieldRaise = 0.f;
};
