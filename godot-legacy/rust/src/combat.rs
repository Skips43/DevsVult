//! All combat numbers in one place.
//!
//! Change a number here, rebuild (`cargo build`), and press Play in Godot to feel the difference.
//! Times are in seconds. Damage and stamina are plain points.

/// How a weapon hurts. Armor protects better against some kinds than others.
#[derive(Clone, Copy, Debug, PartialEq)]
pub enum DamageType {
    /// Sword edge. Great against cloth, bad against mail and plate.
    Cut,
    /// Thrust with the point. Slips through mail rings: this is our "armor piercing".
    Pierce,
    /// Mace or pommel. Hurts through any armor a little. (Not used yet.)
    #[allow(dead_code)]
    Blunt,
}

/// What a fighter is wearing.
#[derive(Clone, Copy, Debug, PartialEq)]
pub enum Armor {
    #[allow(dead_code)]
    Cloth,
    Mail,
    #[allow(dead_code)]
    Plate,
}

/// How much of the damage actually gets through the armor (1.0 = all of it).
pub fn armor_multiplier(armor: Armor, kind: DamageType) -> f32 {
    match (armor, kind) {
        (Armor::Cloth, _) => 1.0,
        (Armor::Mail, DamageType::Cut) => 0.5,
        (Armor::Mail, DamageType::Pierce) => 0.9,
        (Armor::Mail, DamageType::Blunt) => 0.8,
        (Armor::Plate, DamageType::Cut) => 0.2,
        (Armor::Plate, DamageType::Pierce) => 0.5,
        (Armor::Plate, DamageType::Blunt) => 0.7,
    }
}

/// The two attacks the player has for now.
#[derive(Clone, Copy, Debug, PartialEq)]
pub enum AttackKind {
    /// Quick slash. Can be blocked.
    Light,
    /// Slow thrust. Pierces mail and breaks the enemy's guard.
    Heavy,
}

/// Everything that describes one attack.
pub struct AttackStats {
    pub damage: f32,
    pub damage_type: DamageType,
    /// Time before the blade lands (the "wind-up").
    pub windup: f32,
    /// Time after the hit before you can act again.
    pub recovery: f32,
    pub stamina_cost: f32,
    /// How far the weapon reaches, in meters.
    pub reach: f32,
    /// If true, this attack breaks a blocking enemy's guard.
    pub breaks_guard: bool,
}

pub fn attack_stats(kind: AttackKind) -> AttackStats {
    match kind {
        AttackKind::Light => AttackStats {
            damage: 24.0,
            damage_type: DamageType::Cut,
            windup: 0.18,
            recovery: 0.25,
            stamina_cost: 12.0,
            reach: 2.4,
            breaks_guard: false,
        },
        AttackKind::Heavy => AttackStats {
            damage: 34.0,
            damage_type: DamageType::Pierce,
            windup: 0.55,
            recovery: 0.45,
            stamina_cost: 25.0,
            reach: 2.8,
            breaks_guard: true,
        },
    }
}

// ---- Player tuning ----
pub const PLAYER_MAX_HEALTH: f32 = 100.0;
pub const PLAYER_MAX_STAMINA: f32 = 100.0;
pub const STAMINA_REGEN_PER_SEC: f32 = 30.0;
/// Seconds of rest before stamina starts coming back.
pub const STAMINA_REGEN_DELAY: f32 = 0.7;

pub const WALK_SPEED: f32 = 4.5;
pub const SPRINT_SPEED: f32 = 7.5;

pub const ROLL_SPEED: f32 = 10.0;
pub const ROLL_TIME: f32 = 0.45;
/// During the first part of a roll you cannot be hit ("invincibility frames").
pub const ROLL_INVULNERABLE_TIME: f32 = 0.3;
pub const ROLL_STAMINA: f32 = 25.0;

/// Raise your guard at most this long before a hit lands and it counts as a PARRY.
pub const PARRY_WINDOW: f32 = 0.25;
/// Stamina lost when you block a hit (without parrying).
pub const BLOCK_STAMINA_COST: f32 = 15.0;

// ---- Enemy tuning ----
pub const ENEMY_MAX_HEALTH: f32 = 100.0;
pub const ENEMY_DAMAGE: f32 = 20.0;
pub const ENEMY_SPEED: f32 = 3.2;
pub const ENEMY_ATTACK_RANGE: f32 = 2.3;
/// How long the enemy glows red before striking: your cue to parry or roll.
pub const ENEMY_WINDUP: f32 = 0.65;
pub const ENEMY_RECOVERY: f32 = 0.8;
/// How long an enemy is dazed after you parry it (free hits!).
pub const ENEMY_PARRY_STUN: f32 = 1.4;
/// How long an enemy staggers after a heavy attack breaks its guard.
pub const ENEMY_GUARD_BREAK_STUN: f32 = 0.9;
/// Chance (0 to 1) that the enemy raises its guard when you start a light attack.
pub const ENEMY_BLOCK_CHANCE: f64 = 0.4;
