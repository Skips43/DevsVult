// Automated combat checks. They test the combat rules in DVCombatRules.h, so that a
// change to a number can't silently break parrying, blocking or rolling.
//
// Run them in the editor: Tools > Session Frontend > Automation tab, tick "DeusVult",
// then Start Tests. Or from PowerShell with unreal/run_tests.ps1.
//
// When a new combat rule is added, add a test for it here.
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "DVCombatRules.h"

#if WITH_DEV_AUTOMATION_TESTS

#define DV_TEST_FLAGS (EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

using namespace DV;
using namespace DV::Tuning;

namespace
{
	FPlayerDefense MakeBlocking(float BlockTimer, float Stamina = PlayerMaxStamina)
	{
		FPlayerDefense D;
		D.bBlocking = true;
		D.BlockTimer = BlockTimer;
		D.Stamina = Stamina;
		return D;
	}

	FPlayerDefense MakeRolling(float RollTimer)
	{
		FPlayerDefense D;
		D.bRolling = true;
		D.RollTimer = RollTimer;
		D.Stamina = PlayerMaxStamina;
		return D;
	}

	FEnemyDefense MakeEnemy(bool bGuarding = false, bool bStunned = false, float Health = EnemyMaxHealth)
	{
		FEnemyDefense E;
		E.bGuarding = bGuarding;
		E.bStunned = bStunned;
		E.Health = Health;
		E.Armor = EArmor::Mail;
		return E;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDVEnemyHitsIdlePlayer, "DeusVult.Combat.EnemyHitsIdlePlayer", DV_TEST_FLAGS)
bool FDVEnemyHitsIdlePlayer::RunTest(const FString& Parameters)
{
	FPlayerDefense Idle;
	Idle.Stamina = PlayerMaxStamina;
	TestTrue(TEXT("Standing still, you take the hit"), ResolvePlayerDefense(Idle) == EDefenseResult::Hit);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDVLightAttackHurtsEnemy, "DeusVult.Combat.LightAttackHurtsEnemy", DV_TEST_FLAGS)
bool FDVLightAttackHurtsEnemy::RunTest(const FString& Parameters)
{
	const FEnemyHit Hit = ResolveEnemyHit(MakeEnemy(), EAttackKind::Light);
	TestTrue(TEXT("Light attack lands"), Hit.Outcome == EHitOutcome::Hit);
	TestTrue(TEXT("Light attack does damage"), Hit.Damage > 0.f);
	TestTrue(TEXT("Mail stops half of a cut"), FMath::IsNearlyEqual(Hit.Damage, GetAttackStats(EAttackKind::Light).Damage * 0.5f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDVGuardBlocksLightAttack, "DeusVult.Combat.GuardBlocksLightAttack", DV_TEST_FLAGS)
bool FDVGuardBlocksLightAttack::RunTest(const FString& Parameters)
{
	const FEnemyHit Hit = ResolveEnemyHit(MakeEnemy(/*bGuarding*/ true), EAttackKind::Light);
	TestTrue(TEXT("A guarding enemy blocks light attacks"), Hit.Outcome == EHitOutcome::Blocked);
	TestTrue(TEXT("A blocked attack does no damage"), Hit.Damage == 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDVHeavyAttackBreaksGuard, "DeusVult.Combat.HeavyAttackBreaksGuard", DV_TEST_FLAGS)
bool FDVHeavyAttackBreaksGuard::RunTest(const FString& Parameters)
{
	const FEnemyHit Hit = ResolveEnemyHit(MakeEnemy(/*bGuarding*/ true), EAttackKind::Heavy);
	TestTrue(TEXT("Heavy attack breaks the guard"), Hit.Outcome == EHitOutcome::GuardBroken);
	TestTrue(TEXT("A guard break also does some damage"), Hit.Damage > 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDVParryInsideWindow, "DeusVult.Combat.ParryInsideWindow", DV_TEST_FLAGS)
bool FDVParryInsideWindow::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Guard raised 0.15 s before the hit = parry"), ResolvePlayerDefense(MakeBlocking(0.15f)) == EDefenseResult::Parried);
	TestTrue(TEXT("Guard raised right at the hit = parry"), ResolvePlayerDefense(MakeBlocking(0.f)) == EDefenseResult::Parried);
	TestTrue(TEXT("Guard raised too early = only a block"), ResolvePlayerDefense(MakeBlocking(ParryWindow + 0.1f)) == EDefenseResult::Blocked);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDVBlockNeedsStamina, "DeusVult.Combat.BlockNeedsStamina", DV_TEST_FLAGS)
bool FDVBlockNeedsStamina::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Enough stamina: the block holds"), ResolvePlayerDefense(MakeBlocking(1.f, BlockStaminaCost)) == EDefenseResult::Blocked);
	TestTrue(TEXT("Too little stamina: the guard breaks"), ResolvePlayerDefense(MakeBlocking(1.f, BlockStaminaCost - 1.f)) == EDefenseResult::GuardBroken);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDVRollDodges, "DeusVult.Combat.RollDodges", DV_TEST_FLAGS)
bool FDVRollDodges::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Early in a roll you can't be hit"), ResolvePlayerDefense(MakeRolling(0.1f)) == EDefenseResult::Dodged);
	TestTrue(TEXT("Late in a roll you can be hit"), ResolvePlayerDefense(MakeRolling(RollInvulnerableTime + 0.05f)) == EDefenseResult::Hit);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDVStunnedTakesBonusDamage, "DeusVult.Combat.StunnedTakesBonusDamage", DV_TEST_FLAGS)
bool FDVStunnedTakesBonusDamage::RunTest(const FString& Parameters)
{
	const float Normal = ResolveEnemyHit(MakeEnemy(), EAttackKind::Light).Damage;
	const float Stunned = ResolveEnemyHit(MakeEnemy(false, /*bStunned*/ true), EAttackKind::Light).Damage;
	TestTrue(TEXT("A stunned enemy takes extra damage"), Stunned > Normal);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDVHeavyPiercesMail, "DeusVult.Combat.HeavyPiercesMail", DV_TEST_FLAGS)
bool FDVHeavyPiercesMail::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Pierce gets through mail better than cut"),
		ArmorMultiplier(EArmor::Mail, EDamageType::Pierce) > ArmorMultiplier(EArmor::Mail, EDamageType::Cut));
	TestTrue(TEXT("Cloth stops nothing"), ArmorMultiplier(EArmor::Cloth, EDamageType::Cut) == 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDVEnemyCanBeKilled, "DeusVult.Combat.EnemyCanBeKilled", DV_TEST_FLAGS)
bool FDVEnemyCanBeKilled::RunTest(const FString& Parameters)
{
	FEnemyDefense E = MakeEnemy();
	for (int32 i = 0; i < 12; ++i)
	{
		const FEnemyHit Hit = ResolveEnemyHit(E, EAttackKind::Heavy);
		if (Hit.Outcome == EHitOutcome::Killed)
		{
			const FEnemyHit AfterDeath = ResolveEnemyHit(FEnemyDefense{ true }, EAttackKind::Heavy);
			TestTrue(TEXT("Dead enemies ignore further hits"), AfterDeath.Outcome == EHitOutcome::Ignored);
			return true;
		}
		E.Health -= Hit.Damage;
	}
	AddError(FString::Printf(TEXT("Enemy still alive after 12 heavy attacks (health %.0f)"), E.Health));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
