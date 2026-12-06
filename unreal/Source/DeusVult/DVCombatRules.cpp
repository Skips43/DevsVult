#include "DVCombatRules.h"

namespace DV
{
	float ArmorMultiplier(EArmor Armor, EDamageType Kind)
	{
		switch (Armor)
		{
		case EArmor::Cloth:
			return 1.0f;
		case EArmor::Mail:
			switch (Kind)
			{
			case EDamageType::Cut: return 0.5f;
			case EDamageType::Pierce: return 0.9f;
			case EDamageType::Blunt: return 0.8f;
			}
			break;
		case EArmor::Plate:
			switch (Kind)
			{
			case EDamageType::Cut: return 0.2f;
			case EDamageType::Pierce: return 0.5f;
			case EDamageType::Blunt: return 0.7f;
			}
			break;
		}
		return 1.0f;
	}

	FAttackStats GetAttackStats(EAttackKind Kind)
	{
		if (Kind == EAttackKind::Heavy)
		{
			//      Damage  Type                  Windup  Recovery  Stamina  Reach   BreaksGuard
			return { 34.f,  EDamageType::Pierce,  0.55f,  0.45f,    25.f,    280.f,  true };
		}
		return     { 24.f,  EDamageType::Cut,     0.18f,  0.25f,    12.f,    240.f,  false };
	}

	EDefenseResult ResolvePlayerDefense(const FPlayerDefense& D)
	{
		using namespace Tuning;
		if (D.bDead)
		{
			return EDefenseResult::Dodged;
		}
		if (D.bRolling && D.RollTimer < RollInvulnerableTime)
		{
			return EDefenseResult::Dodged;
		}
		if (D.bBlocking)
		{
			if (D.BlockTimer <= ParryWindow)
			{
				return EDefenseResult::Parried;
			}
			// Out of stamina: the guard breaks and you take the hit.
			return D.Stamina >= BlockStaminaCost ? EDefenseResult::Blocked : EDefenseResult::GuardBroken;
		}
		return EDefenseResult::Hit;
	}

	FEnemyHit ResolveEnemyHit(const FEnemyDefense& E, EAttackKind Kind)
	{
		using namespace Tuning;
		if (E.bDead)
		{
			return { EHitOutcome::Ignored, 0.f };
		}
		const FAttackStats Stats = GetAttackStats(Kind);
		const float Armor = ArmorMultiplier(E.Armor, Stats.DamageType);

		if (E.bGuarding)
		{
			if (!Stats.bBreaksGuard)
			{
				return { EHitOutcome::Blocked, 0.f };
			}
			const float Damage = Stats.Damage * GuardBreakDamageFactor * Armor;
			return { E.Health - Damage <= 0.f ? EHitOutcome::Killed : EHitOutcome::GuardBroken, Damage };
		}

		// Stunned enemies take extra damage: the reward for a good parry.
		const float Bonus = E.bStunned ? StunnedDamageBonus : 1.f;
		const float Damage = Stats.Damage * Bonus * Armor;
		return { E.Health - Damage <= 0.f ? EHitOutcome::Killed : EHitOutcome::Hit, Damage };
	}
}
