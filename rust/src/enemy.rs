//! A simple enemy soldier.
//!
//! It walks toward you, sometimes raises its guard, and attacks with a clear
//! warning: its body glows RED during the wind-up. That's your cue to parry
//! (tap right click just before the blow lands) or roll away (Space).

use godot::classes::{CharacterBody3D, ICharacterBody3D, Label3D, Node3D};
use godot::prelude::*;

use crate::anim::{show_only_props, CharacterAnim, Tint};
use crate::combat::*;
use crate::player::{DefenseResult, Player};

const GRAVITY: f32 = 20.0;
/// The enemy won't notice you farther than this (meters).
const SIGHT_RANGE: f32 = 18.0;

#[derive(Clone, Copy, Debug, PartialEq)]
enum State {
    Idle,
    Chase,
    /// Getting ready to strike (glowing red). `timer` counts down.
    Windup { timer: f32 },
    /// Just struck; can't act for a moment.
    Recover { timer: f32 },
    /// Holding its guard up against your light attacks.
    Guard { timer: f32 },
    /// Dazed after a parry or guard break: hit it!
    Stunned { timer: f32 },
    Dead { timer: f32 },
}

/// What happened when the player's attack reached this enemy.
#[derive(Clone, Copy, Debug, PartialEq)]
pub enum HitOutcome {
    Hit,
    Blocked,
    GuardBroken,
    Killed,
    Ignored,
}

#[derive(GodotClass)]
#[class(base = CharacterBody3D)]
pub struct Enemy {
    base: Base<CharacterBody3D>,
    state: State,
    health: f32,
    armor: Armor,
    /// Wait before the next attack, so it doesn't swing nonstop.
    attack_cooldown: f32,
    /// White flash when hit.
    flash_timer: f32,

    model: Option<Gd<Node3D>>,
    label: Option<Gd<Label3D>>,
    anim: Option<CharacterAnim>,
    tint: Option<Tint>,
    /// Set when an attack starts, so its animation restarts from the beginning.
    restart_anim: bool,
}

#[godot_api]
impl ICharacterBody3D for Enemy {
    fn init(base: Base<CharacterBody3D>) -> Self {
        Self {
            base,
            state: State::Idle,
            health: ENEMY_MAX_HEALTH,
            armor: Armor::Mail,
            attack_cooldown: 1.0,
            flash_timer: 0.0,
            model: None,
            label: None,
            anim: None,
            tint: None,
            restart_anim: false,
        }
    }

    fn ready(&mut self) {
        self.base_mut().add_to_group("enemies");
        self.model = Some(self.base().get_node_as::<Node3D>("Model"));
        self.label = Some(self.base().get_node_as::<Label3D>("HealthLabel"));
        // The barbarian model (from KayKit): one-handed axe and round shield.
        let body = self.base().get_node_as::<Node3D>("Model/Barbarian");
        show_only_props(
            &body,
            &["1H_Axe", "1H_Axe_Offhand", "2H_Axe", "Barbarian_Round_Shield", "Mug"],
            &["1H_Axe", "Barbarian_Round_Shield"],
        );
        self.anim = CharacterAnim::new(&body);
        self.tint = Some(Tint::new(&body));
    }

    fn physics_process(&mut self, delta: f64) {
        let dt = delta as f32;
        self.attack_cooldown -= dt;
        self.flash_timer -= dt;

        let player = self.find_player();
        let (to_player, distance) = match &player {
            Some(p) => {
                let v = p.get_global_position() - self.base().get_global_position();
                let flat = Vector3::new(v.x, 0.0, v.z);
                (flat.normalized(), flat.length())
            }
            None => (Vector3::ZERO, f32::MAX),
        };
        let player_alive = player.as_ref().is_some_and(|p| !p.bind().is_dead());

        let mut horizontal = Vector3::ZERO;
        self.state = match self.state {
            State::Idle => {
                if player_alive && distance < SIGHT_RANGE { State::Chase } else { State::Idle }
            }
            State::Chase => {
                if !player_alive {
                    State::Idle
                } else {
                    self.face(to_player, dt * 8.0);
                    if distance > ENEMY_ATTACK_RANGE - 0.4 {
                        horizontal = to_player * ENEMY_SPEED;
                    }
                    if distance <= ENEMY_ATTACK_RANGE && self.attack_cooldown <= 0.0 {
                        self.restart_anim = true;
                        State::Windup { timer: ENEMY_WINDUP }
                    } else {
                        State::Chase
                    }
                }
            }
            State::Windup { timer } => {
                self.face(to_player, dt * 4.0);
                let timer = timer - dt;
                if timer <= 0.0 {
                    self.swing_at_player(player, distance, to_player)
                } else {
                    State::Windup { timer }
                }
            }
            State::Recover { timer } => {
                let timer = timer - dt;
                if timer <= 0.0 { State::Chase } else { State::Recover { timer } }
            }
            State::Guard { timer } => {
                self.face(to_player, dt * 8.0);
                let timer = timer - dt;
                if timer <= 0.0 { State::Chase } else { State::Guard { timer } }
            }
            State::Stunned { timer } => {
                let timer = timer - dt;
                if timer <= 0.0 { State::Chase } else { State::Stunned { timer } }
            }
            State::Dead { timer } => {
                let timer = timer - dt;
                if timer <= 0.0 {
                    self.base_mut().queue_free(); // remove the body from the world
                }
                State::Dead { timer }
            }
        };

        self.move_body(horizontal, dt);
        self.update_animation(horizontal);
        self.update_look();
    }
}

#[godot_api]
impl Enemy {
    // ---- Used by the automated tests (godot/tests/) ----
    #[func]
    pub fn get_health(&self) -> f32 {
        self.health
    }

    /// "Idle", "Chase", "Windup", "Recover", "Guard", "Stunned" or "Dead".
    #[func]
    pub fn get_state_name(&self) -> GString {
        let name = match self.state {
            State::Idle => "Idle",
            State::Chase => "Chase",
            State::Windup { .. } => "Windup",
            State::Recover { .. } => "Recover",
            State::Guard { .. } => "Guard",
            State::Stunned { .. } => "Stunned",
            State::Dead { .. } => "Dead",
        };
        name.into()
    }

    /// Test helper: make the enemy raise its guard right now.
    #[func]
    pub fn debug_force_guard(&mut self) {
        if !self.is_dead() {
            self.state = State::Guard { timer: 2.0 };
        }
    }

    /// Test helper: stop this enemy from attacking (it still follows you).
    #[func]
    pub fn debug_set_passive(&mut self, passive: bool) {
        self.attack_cooldown = if passive { 9999.0 } else { 0.0 };
    }
}

impl Enemy {
    pub fn is_dead(&self) -> bool {
        matches!(self.state, State::Dead { .. })
    }

    /// The player started an attack nearby. Maybe raise the guard.
    pub fn notice_incoming_attack(&mut self, kind: AttackKind) {
        let can_react = matches!(self.state, State::Chase | State::Idle);
        if can_react && kind == AttackKind::Light && godot::global::randf() < ENEMY_BLOCK_CHANCE {
            self.state = State::Guard { timer: 0.8 };
        }
    }

    /// The player's blade reached us.
    pub fn receive_attack(&mut self, kind: AttackKind) -> HitOutcome {
        if self.is_dead() {
            return HitOutcome::Ignored;
        }
        let stats = attack_stats(kind);
        if let State::Guard { .. } = self.state {
            if stats.breaks_guard {
                self.state = State::Stunned { timer: ENEMY_GUARD_BREAK_STUN };
                self.take_damage(stats.damage * 0.5, stats.damage_type);
                return if self.is_dead() { HitOutcome::Killed } else { HitOutcome::GuardBroken };
            }
            return HitOutcome::Blocked;
        }
        // Stunned enemies take extra damage: the reward for a good parry.
        let bonus = if matches!(self.state, State::Stunned { .. }) { 1.5 } else { 1.0 };
        self.take_damage(stats.damage * bonus, stats.damage_type);
        if self.is_dead() {
            HitOutcome::Killed
        } else {
            // Getting hit interrupts a wind-up.
            if matches!(self.state, State::Windup { .. }) {
                self.state = State::Recover { timer: 0.4 };
            }
            HitOutcome::Hit
        }
    }

    fn take_damage(&mut self, raw: f32, kind: DamageType) {
        let dealt = raw * armor_multiplier(self.armor, kind);
        self.health = (self.health - dealt).max(0.0);
        self.flash_timer = 0.1;
        if self.health <= 0.0 {
            self.state = State::Dead { timer: 3.0 };
            self.base_mut().remove_from_group("enemies");
            // Stop blocking the way once dead.
            self.base_mut().set_collision_layer(0);
        }
    }

    /// The wind-up is over: strike! The player decides if it was parried, blocked or dodged.
    fn swing_at_player(&mut self, player: Option<Gd<Player>>, distance: f32, to_player: Vector3) -> State {
        self.attack_cooldown = 1.0 + godot::global::randf() as f32 * 1.5;
        let facing = self.facing();
        let in_reach = distance <= ENEMY_ATTACK_RANGE + 0.3 && facing.dot(to_player) > 0.5;
        let Some(mut player) = player else { return State::Recover { timer: ENEMY_RECOVERY } };
        if !in_reach {
            return State::Recover { timer: ENEMY_RECOVERY }; // swung at air
        }
        let result = player.bind_mut().receive_attack(ENEMY_DAMAGE);
        match result {
            DefenseResult::Parried => State::Stunned { timer: ENEMY_PARRY_STUN },
            _ => State::Recover { timer: ENEMY_RECOVERY },
        }
    }

    fn find_player(&self) -> Option<Gd<Player>> {
        let node = self.base().get_tree().get_first_node_in_group("player")?;
        node.try_cast::<Player>().ok()
    }

    fn facing(&self) -> Vector3 {
        let yaw = self.model.as_ref().unwrap().get_rotation().y;
        Vector3::new(-yaw.sin(), 0.0, -yaw.cos())
    }

    fn face(&mut self, dir: Vector3, weight: f32) {
        if dir.length() < 0.01 {
            return;
        }
        let target_yaw = (-dir.x).atan2(-dir.z);
        let model = self.model.as_mut().unwrap();
        let mut rot = model.get_rotation();
        rot.y = rot.y.lerp_angle(target_yaw, weight.min(1.0));
        model.set_rotation(rot);
    }

    fn move_body(&mut self, horizontal: Vector3, dt: f32) {
        let mut velocity = self.base().get_velocity();
        velocity.x = horizontal.x;
        velocity.z = horizontal.z;
        velocity.y = if self.base().is_on_floor() { -0.1 } else { velocity.y - GRAVITY * dt };
        self.base_mut().set_velocity(velocity);
        self.base_mut().move_and_slide();
    }

    /// Pick the animation that matches what the enemy is doing.
    fn update_animation(&mut self, velocity: Vector3) {
        let restart = std::mem::take(&mut self.restart_anim);
        let Some(anim) = self.anim.as_mut() else { return };
        match self.state {
            State::Idle => anim.play("Idle", 1.0, false),
            State::Chase if velocity.length() > 0.1 => anim.play("Running_A", 0.9, false),
            State::Chase => anim.play("Idle", 1.0, false),
            State::Windup { .. } => {
                // The chop's axe lands about halfway through the animation:
                // slow it so that moment matches the end of the wind-up.
                let rate = anim.length("1H_Melee_Attack_Chop") * 0.5 / ENEMY_WINDUP;
                anim.play("1H_Melee_Attack_Chop", rate, restart);
            }
            State::Recover { .. } => {} // let the chop finish
            State::Guard { .. } => anim.play("Blocking", 1.0, false),
            State::Stunned { .. } => anim.play("Hit_B", 0.6, false),
            State::Dead { .. } => anim.play("Death_A", 1.0, false),
        }
    }

    /// Color tells you what the enemy is doing. Text above its head shows health.
    fn update_look(&mut self) {
        let color = if self.flash_timer > 0.0 {
            Some(Color::from_rgba(1.0, 1.0, 1.0, 0.6)) // white flash: you hit it
        } else {
            match self.state {
                State::Windup { .. } => Some(Color::from_rgba(1.0, 0.05, 0.05, 0.5)), // red: about to hit!
                State::Stunned { .. } => Some(Color::from_rgba(1.0, 0.85, 0.1, 0.45)), // yellow: dazed, attack now
                State::Guard { .. } => Some(Color::from_rgba(0.2, 0.45, 1.0, 0.4)),  // blue: guarding
                _ => None,                                                             // normal colors
            }
        };
        if let Some(tint) = self.tint.as_mut() {
            tint.set(color);
        }
        let text = if self.is_dead() {
            String::new()
        } else {
            let state = match self.state {
                State::Guard { .. } => " (guard)",
                State::Stunned { .. } => " (stunned!)",
                _ => "",
            };
            format!("{:.0} HP{}", self.health, state)
        };
        if let Some(label) = self.label.as_mut() {
            label.set_text(&text);
        }
    }
}
