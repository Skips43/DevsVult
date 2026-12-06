// All combat numbers and rules in one place.
//
// Change a number here, rebuild, and press Play to feel the difference.
// Times are in seconds, distances in centimeters (Unreal's unit: 100 = 1 meter),
// speeds in centimeters per second. Damage and stamina are plain points.
//
// This file uses no Unreal types on purpose: the rules are plain C++, so they are
// easy to read and easy to test (see Tests/DVCombatRulesTests.cpp).
#pragma once

namespace DV
{
	/** How a weapon hurts. Armor protects better against some kinds than others. */
	enum class EDamageType : unsigned char
	{
		Cut,    // Sword edge. Great against cloth, bad against mail and plate.
		Pierce, // Thrust with the point. Slips through mail rings: our "armor piercing".
		Blunt,  // Mace or pommel. Hurts through any armor a little. (Not used yet.)
	};

	/** What a fighter is wearing. */
	enum class EArmor : unsigned char
	{
		Cloth,
		Mail,
		Plate,
	};

	/** The two attacks the player has for now. */
	enum class EAttackKind : unsigned char
	{
		Light, // Quick slash. Can be blocked.
		Heavy, // Slow thrust. Pierces mail and breaks the enemy's guard.
	};

	/** Everything that describes one attack. */
	struct FAttackStats
	{
		float Damage;
		EDamageType DamageType;
		float Windup;      // time before the blade lands
		float Recovery;    // time after the hit before you can act again
		float StaminaCost;
		float Reach;       // how far the weapon reaches (cm)
		bool bBreaksGuard; // breaks a blocking enemy's guard
	};

	/** How much of the damage gets through the armor (1.0 = all of it). */
	float ArmorMultiplier(EArmor Armor, EDamageType Kind);

	FAttackStats GetAttackStats(EAttackKind Kind);

	namespace Tuning
	{
		// ---- Player ----
		constexpr float PlayerMaxHealth = 100.f;
		constexpr float PlayerMaxStamina = 100.f;
		constexpr float StaminaRegenPerSec = 30.f;
		constexpr float StaminaRegenDelay = 0.7f; // seconds of rest before stamina comes back

		constexpr float WalkSpeed = 450.f;
		constexpr float SprintSpeed = 750.f;

		constexpr float RollSpeed = 1000.f;
		constexpr float RollTime = 0.45f;
		constexpr float RollInvulnerableTime = 0.3f; // you can't be hit in the first part of a roll
		constexpr float RollStamina = 25.f;

		constexpr float ParryWindow = 0.25f;     // raise your guard at most this long before a hit = PARRY
		constexpr float BlockStaminaCost = 15.f; // stamina lost when you block (without parrying)
		constexpr float PlayerStaggerTime = 0.6f;
		constexpr float LockOnRange = 1500.f;

		// ---- Enemy ----
		constexpr float EnemyMaxHealth = 100.f;
		constexpr float EnemyDamage = 20.f;
		constexpr float EnemySpeed = 320.f;
		constexpr float EnemyAttackRange = 230.f;
		constexpr float EnemySightRange = 1800.f;
		constexpr float EnemyWindup = 0.65f;        // glows red this long before striking: parry or roll!
		constexpr float EnemyRecovery = 0.8f;
		constexpr float EnemyParryStun = 1.4f;      // dazed after you parry it (free hits!)
		constexpr float EnemyGuardBreakStun = 0.9f; // staggered after a heavy attack breaks its guard
		constexpr float EnemyBlockChance = 0.4f;    // chance it raises its guard against a light attack
		constexpr float EnemyGuardTime = 0.8f;

		constexpr float StunnedDamageBonus = 1.5f;     // stunned enemies take extra damage
		constexpr float GuardBreakDamageFactor = 0.5f; // a guard break also does half damage
	}

	// ---------- The player defending against an enemy blow ----------

	enum class EDefenseResult : unsigned char
	{
		Parried,     // perfect timing: the enemy is stunned
		Blocked,     // guard held: costs stamina
		GuardBroken, // blocked with too little stamina: you take the hit and stagger
		Dodged,      // rolled through it (or already dead)
		Hit,         // you take the damage
	};

	/** What the player was doing at the moment the blow landed. */
	struct FPlayerDefense
	{
		bool bDead = false;
		bool bRolling = false;
		float RollTimer = 0.f;  // seconds since the roll started
		bool bBlocking = false;
		float BlockTimer = 0.f; // seconds since the guard went up
		float Stamina = 0.f;
	};

	EDefenseResult ResolvePlayerDefense(const FPlayerDefense& Defense);

	// ---------- An enemy receiving the player's attack ----------

	enum class EHitOutcome : unsigned char
	{
		Hit,
		Blocked,
		GuardBroken,
		Killed,
		Ignored, // already dead
	};

	struct FEnemyDefense
	{
		bool bDead = false;
		bool bGuarding = false;
		bool bStunned = false;
		float Health = 0.f;
		EArmor Armor = EArmor::Mail;
	};

	struct FEnemyHit
	{
		EHitOutcome Outcome;
		float Damage; // health the enemy loses
	};

	FEnemyHit ResolveEnemyHit(const FEnemyDefense& Enemy, EAttackKind Kind);
}
