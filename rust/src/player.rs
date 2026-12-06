//! The player's knight.
//!
//! The knight is always in exactly one "state" (see `State` below): free to move,
//! attacking, rolling, blocking or dead. Each frame we look at the state and the
//! keys being pressed, and decide what happens next. This is called a "state machine"
//! and it's how most action games handle combat.

use godot::classes::{
    CharacterBody3D, ICharacterBody3D, Input, InputEvent, InputEventMouseButton,
    InputEventMouseMotion, Label, Node3D, SpringArm3D,
};
use godot::classes::input::MouseMode;
use godot::prelude::*;

use crate::anim::{show_only_props, CharacterAnim};
use crate::combat::*;
use crate::enemy::{Enemy, HitOutcome};
use crate::input::setup_controls;

const MOUSE_SENSITIVITY: f32 = 0.003;
const GRAVITY: f32 = 20.0;
const LOCK_ON_RANGE: f32 = 15.0;

/// What the knight is doing right now.
#[derive(Clone, Copy, Debug, PartialEq)]
enum State {
    /// Walking, running or standing.
    Free,
    /// Swinging the sword. `timer` counts up from 0. `hit_done` stops one swing hitting twice.
    Attacking { kind: AttackKind, timer: f32, hit_done: bool },
    /// Rolling in `dir` (a flat direction). `timer` counts up from 0.
    Rolling { dir: Vector3, timer: f32 },
    /// Holding the guard up. `timer` = how long it's been up (for parry timing).
    Blocking { timer: f32 },
    /// Knocked off balance after your guard broke.
    Staggered { timer: f32 },
    Dead,
}

/// What happened when an enemy's blow reached the player. The enemy reacts to this.
#[derive(Clone, Copy, Debug, PartialEq)]
pub enum DefenseResult {
    Parried,
    Blocked,
    Dodged,
    Hit,
}

#[derive(GodotClass)]
#[class(base = CharacterBody3D)]
pub struct Player {
    base: Base<CharacterBody3D>,
    state: State,
    health: f32,
    stamina: f32,
    /// Seconds since we last spent stamina (regen waits a moment).
    since_stamina_used: f32,
    /// The enemy we're locked on to, if any.
    lock_target: Option<Gd<Enemy>>,
    /// Short message shown on screen ("PARRY!"), and how long it stays.
    message: String,
    message_timer: f32,
    /// Camera shake strength, fades to 0.
    shake: f32,
    /// A short reaction animation ("Block_Hit", "Hit_A") that plays over walking/blocking.
    reaction: Option<(&'static str, f32)>,
    /// Set when a new attack or roll starts, so its animation restarts from the beginning.
    restart_anim: bool,

    // Child nodes we look up once in `ready()`.
    model: Option<Gd<Node3D>>,
    anim: Option<CharacterAnim>,
    camera_pivot: Option<Gd<Node3D>>,
    spring_arm: Option<Gd<SpringArm3D>>,
}

#[godot_api]
impl ICharacterBody3D for Player {
    fn init(base: Base<CharacterBody3D>) -> Self {
        Self {
            base,
            state: State::Free,
            health: PLAYER_MAX_HEALTH,
            stamina: PLAYER_MAX_STAMINA,
            since_stamina_used: 10.0,
            lock_target: None,
            message: String::new(),
            message_timer: 0.0,
            shake: 0.0,
            reaction: None,
            restart_anim: false,
            model: None,
            anim: None,
            camera_pivot: None,
            spring_arm: None,
        }
    }

    /// Runs once when the knight appears in the world.
    fn ready(&mut self) {
        setup_controls();
        self.base_mut().add_to_group("player");
        self.model = Some(self.base().get_node_as::<Node3D>("Model"));
        // The knight model (from KayKit). Keep the sword and the badge shield, hide the rest.
        let knight = self.base().get_node_as::<Node3D>("Model/Knight");
        show_only_props(
            &knight,
            &["1H_Sword", "1H_Sword_Offhand", "2H_Sword", "Badge_Shield", "Rectangle_Shield", "Round_Shield", "Spike_Shield"],
            &["1H_Sword", "Badge_Shield"],
        );
        self.anim = CharacterAnim::new(&knight);
        self.camera_pivot = Some(self.base().get_node_as::<Node3D>("CameraPivot"));
        self.spring_arm = Some(self.base().get_node_as::<SpringArm3D>("CameraPivot/SpringArm3D"));
        Input::singleton().set_mouse_mode(MouseMode::CAPTURED);
    }

    /// Mouse movement turns the camera. Esc frees the mouse, a click grabs it again.
    fn unhandled_input(&mut self, event: Gd<InputEvent>) {
        let mut input = Input::singleton();
        if let Ok(motion) = event.clone().try_cast::<InputEventMouseMotion>() {
            if input.get_mouse_mode() == MouseMode::CAPTURED && self.lock_target.is_none() {
                let rel = motion.get_relative();
                let pivot = self.camera_pivot.as_mut().unwrap();
                let mut rot = pivot.get_rotation();
                rot.y -= rel.x * MOUSE_SENSITIVITY;
                rot.x = (rot.x - rel.y * MOUSE_SENSITIVITY).clamp(-1.2, 0.5);
                pivot.set_rotation(rot);
            }
        } else if let Ok(click) = event.clone().try_cast::<InputEventMouseButton>() {
            if click.is_pressed() && input.get_mouse_mode() != MouseMode::CAPTURED {
                input.set_mouse_mode(MouseMode::CAPTURED);
            }
        } else if event.is_action_pressed("ui_cancel") {
            input.set_mouse_mode(MouseMode::VISIBLE);
        }
    }

    /// Runs 60 times a second. This is the heart of the knight.
    fn physics_process(&mut self, delta: f64) {
        let dt = delta as f32;
        let input = Input::singleton();

        if self.state == State::Dead {
            if input.is_action_just_pressed("restart") {
                self.base().get_tree().reload_current_scene();
            }
            self.apply_gravity_and_move(Vector3::ZERO, dt);
            self.update_animation(Vector3::ZERO);
            self.update_hud();
            return;
        }

        if input.is_action_just_pressed("lock_on") {
            self.toggle_lock_on();
        }
        self.drop_dead_lock_target();

        let move_dir = self.camera_relative_input();
        let mut horizontal = Vector3::ZERO;

        // ---- The state machine ----
        self.state = match self.state {
            State::Free => {
                let sprinting = input.is_action_pressed("sprint") && self.lock_target.is_none();
                let speed = if sprinting { SPRINT_SPEED } else { WALK_SPEED };
                horizontal = move_dir * speed;
                if move_dir.length() > 0.1 && self.lock_target.is_none() {
                    self.face_direction(move_dir, dt * 12.0);
                }
                self.next_action(move_dir)
            }
            State::Attacking { kind, timer, hit_done } => {
                let stats = attack_stats(kind);
                let timer = timer + dt;
                let mut hit_done = hit_done;
                if !hit_done && timer >= stats.windup {
                    self.strike(kind);
                    hit_done = true;
                }
                // A tiny step forward makes swings feel weighty.
                if timer < stats.windup {
                    horizontal = self.facing() * 1.5;
                }
                if timer >= stats.windup + stats.recovery {
                    State::Free
                } else {
                    State::Attacking { kind, timer, hit_done }
                }
            }
            State::Rolling { dir, timer } => {
                let timer = timer + dt;
                // Fast at the start, slowing down at the end.
                let t = (timer / ROLL_TIME).min(1.0);
                horizontal = dir * ROLL_SPEED * (1.0 - t * 0.6);
                if timer >= ROLL_TIME {
                    State::Free
                } else {
                    State::Rolling { dir, timer }
                }
            }
            State::Blocking { timer } => {
                horizontal = move_dir * WALK_SPEED * 0.4;
                if input.is_action_pressed("block") {
                    State::Blocking { timer: timer + dt }
                } else {
                    State::Free
                }
            }
            State::Staggered { timer } => {
                let timer = timer - dt;
                if timer <= 0.0 { State::Free } else { State::Staggered { timer } }
            }
            State::Dead => State::Dead,
        };

        if self.lock_target.is_some() {
            self.follow_lock_target(dt);
        }

        self.regen_stamina(dt);
        self.apply_gravity_and_move(horizontal, dt);
        self.update_camera_shake(dt);
        self.update_reaction(dt);
        self.update_animation(horizontal);
        self.message_timer -= dt;
        self.update_hud();
    }
}

#[godot_api]
impl Player {
    // ---- Read-only info, used by the automated tests (godot/tests/) ----
    #[func]
    pub fn get_health(&self) -> f32 {
        self.health
    }

    #[func]
    pub fn get_stamina(&self) -> f32 {
        self.stamina
    }

    /// "Free", "Attacking", "Rolling", "Blocking", "Staggered" or "Dead".
    #[func]
    pub fn get_state_name(&self) -> GString {
        let name = match self.state {
            State::Free => "Free",
            State::Attacking { .. } => "Attacking",
            State::Rolling { .. } => "Rolling",
            State::Blocking { .. } => "Blocking",
            State::Staggered { .. } => "Staggered",
            State::Dead => "Dead",
        };
        name.into()
    }

    /// Called by an enemy when its blow reaches us. Returns what happened so the enemy can react.
    pub fn receive_attack(&mut self, damage: f32) -> DefenseResult {
        match self.state {
            State::Dead => DefenseResult::Dodged,
            State::Rolling { timer, .. } if timer < ROLL_INVULNERABLE_TIME => {
                self.show_message("Dodged!");
                DefenseResult::Dodged
            }
            State::Blocking { timer } if timer <= PARRY_WINDOW => {
                self.show_message("PARRY!");
                self.shake = 0.15;
                DefenseResult::Parried
            }
            State::Blocking { .. } => {
                if self.stamina >= BLOCK_STAMINA_COST {
                    self.spend_stamina(BLOCK_STAMINA_COST);
                    self.show_message("Blocked");
                    self.reaction = Some(("Block_Hit", 0.4));
                    DefenseResult::Blocked
                } else {
                    // Out of stamina: the guard breaks and you take the hit.
                    self.show_message("Guard broken!");
                    self.take_damage(damage);
                    if self.state != State::Dead {
                        self.state = State::Staggered { timer: 0.6 };
                    }
                    DefenseResult::Hit
                }
            }
            _ => {
                self.take_damage(damage);
                if self.state != State::Dead {
                    self.reaction = Some(("Hit_A", 0.35));
                }
                DefenseResult::Hit
            }
        }
    }
}

// Helper functions. Not visible to Godot, only used by the code above.
impl Player {
    pub fn is_dead(&self) -> bool {
        self.state == State::Dead
    }

    /// Decide what to do next when free: attack, roll, block or keep walking.
    fn next_action(&mut self, move_dir: Vector3) -> State {
        let input = Input::singleton();
        if input.is_action_just_pressed("roll") && self.stamina >= ROLL_STAMINA {
            self.spend_stamina(ROLL_STAMINA);
            // Roll where you're steering, or backwards if no key is held.
            let dir = if move_dir.length() > 0.1 { move_dir } else { -self.facing() };
            self.restart_anim = true;
            return State::Rolling { dir: dir.normalized(), timer: 0.0 };
        }
        for (action, kind) in [("attack_light", AttackKind::Light), ("attack_heavy", AttackKind::Heavy)] {
            let cost = attack_stats(kind).stamina_cost;
            if input.is_action_just_pressed(action) && self.stamina >= cost {
                self.spend_stamina(cost);
                self.warn_enemies(kind);
                self.restart_anim = true;
                return State::Attacking { kind, timer: 0.0, hit_done: false };
            }
        }
        if input.is_action_pressed("block") {
            return State::Blocking { timer: 0.0 };
        }
        State::Free
    }

    /// The moment the blade lands: hit every enemy in front of us within reach.
    fn strike(&mut self, kind: AttackKind) {
        let stats = attack_stats(kind);
        let my_pos = self.base().get_global_position();
        let forward = self.facing();
        for mut enemy in self.enemies() {
            let to_enemy = enemy.get_global_position() - my_pos;
            let flat = Vector3::new(to_enemy.x, 0.0, to_enemy.z);
            let in_reach = flat.length() <= stats.reach;
            let in_front = flat.normalized().dot(forward) > 0.4;
            if in_reach && in_front {
                let outcome = enemy.bind_mut().receive_attack(kind);
                match outcome {
                    HitOutcome::Blocked => self.show_message("Enemy blocked. Try a heavy (F)!"),
                    HitOutcome::GuardBroken => {
                        self.show_message("Guard break!");
                        self.shake = 0.12;
                    }
                    HitOutcome::Hit => self.shake = 0.08,
                    HitOutcome::Killed => {
                        self.show_message("Enemy slain");
                        self.shake = 0.15;
                    }
                    HitOutcome::Ignored => {}
                }
            }
        }
    }

    /// Let nearby enemies know we started an attack, so they can try to block it.
    fn warn_enemies(&mut self, kind: AttackKind) {
        let my_pos = self.base().get_global_position();
        for mut enemy in self.enemies() {
            if enemy.get_global_position().distance_to(my_pos) < 4.0 {
                enemy.bind_mut().notice_incoming_attack(kind);
            }
        }
    }

    fn enemies(&self) -> Vec<Gd<Enemy>> {
        let tree = self.base().get_tree();
        tree.get_nodes_in_group("enemies")
            .iter_shared()
            .filter_map(|node| node.try_cast::<Enemy>().ok())
            .collect()
    }

    fn take_damage(&mut self, amount: f32) {
        self.health = (self.health - amount).max(0.0);
        self.shake = 0.2;
        if self.health <= 0.0 {
            self.state = State::Dead;
            self.lock_target = None;
            self.show_message("You died. Press R to try again");
        }
    }

    fn spend_stamina(&mut self, amount: f32) {
        self.stamina = (self.stamina - amount).max(0.0);
        self.since_stamina_used = 0.0;
    }

    fn regen_stamina(&mut self, dt: f32) {
        self.since_stamina_used += dt;
        let blocking = matches!(self.state, State::Blocking { .. });
        if self.since_stamina_used > STAMINA_REGEN_DELAY && !blocking {
            self.stamina = (self.stamina + STAMINA_REGEN_PER_SEC * dt).min(PLAYER_MAX_STAMINA);
        }
    }

    /// Turn WASD into a direction on the ground, relative to where the camera looks.
    fn camera_relative_input(&self) -> Vector3 {
        let input = Input::singleton();
        let raw = input.get_vector("move_left", "move_right", "move_forward", "move_back");
        let yaw = self.camera_pivot.as_ref().unwrap().get_rotation().y;
        let forward = Vector3::new(-yaw.sin(), 0.0, -yaw.cos());
        let right = Vector3::new(yaw.cos(), 0.0, -yaw.sin());
        let dir = right * raw.x - forward * raw.y;
        if dir.length() > 1.0 { dir.normalized() } else { dir }
    }

    /// The flat direction the knight's body is facing.
    fn facing(&self) -> Vector3 {
        let yaw = self.model.as_ref().unwrap().get_rotation().y;
        Vector3::new(-yaw.sin(), 0.0, -yaw.cos())
    }

    /// Smoothly turn the knight's body toward `dir`.
    fn face_direction(&mut self, dir: Vector3, weight: f32) {
        let target_yaw = (-dir.x).atan2(-dir.z);
        let model = self.model.as_mut().unwrap();
        let mut rot = model.get_rotation();
        rot.y = rot.y.lerp_angle(target_yaw, weight.min(1.0));
        model.set_rotation(rot);
    }

    fn apply_gravity_and_move(&mut self, horizontal: Vector3, dt: f32) {
        let mut velocity = self.base().get_velocity();
        velocity.x = horizontal.x;
        velocity.z = horizontal.z;
        if self.base().is_on_floor() {
            velocity.y = -0.1;
        } else {
            velocity.y -= GRAVITY * dt;
        }
        self.base_mut().set_velocity(velocity);
        self.base_mut().move_and_slide();
    }

    // ---- Lock-on (like For Honor: camera and body stay on one enemy) ----

    fn toggle_lock_on(&mut self) {
        if self.lock_target.take().is_some() {
            return; // was locked, now unlocked
        }
        let my_pos = self.base().get_global_position();
        self.lock_target = self
            .enemies()
            .into_iter()
            .filter(|e| !e.bind().is_dead())
            .filter(|e| e.get_global_position().distance_to(my_pos) < LOCK_ON_RANGE)
            .min_by(|a, b| {
                let da = a.get_global_position().distance_to(my_pos);
                let db = b.get_global_position().distance_to(my_pos);
                da.total_cmp(&db)
            });
    }

    fn drop_dead_lock_target(&mut self) {
        let dead = match &self.lock_target {
            Some(t) => !t.is_instance_valid() || t.bind().is_dead(),
            None => false,
        };
        if dead {
            self.lock_target = None;
        }
    }

    fn follow_lock_target(&mut self, dt: f32) {
        let target_pos = self.lock_target.as_ref().unwrap().get_global_position();
        let to_target = target_pos - self.base().get_global_position();
        let flat = Vector3::new(to_target.x, 0.0, to_target.z);
        if flat.length() < 0.01 {
            return;
        }
        let dir = flat.normalized();
        if !matches!(self.state, State::Rolling { .. }) {
            self.face_direction(dir, dt * 15.0);
        }
        let target_yaw = (-dir.x).atan2(-dir.z);
        let pivot = self.camera_pivot.as_mut().unwrap();
        let mut rot = pivot.get_rotation();
        rot.y = rot.y.lerp_angle(target_yaw, (dt * 8.0).min(1.0));
        rot.x = rot.x.lerp(-0.3, (dt * 4.0).min(1.0));
        pivot.set_rotation(rot);
    }

    // ---- Animations (from the KayKit model) ----

    /// Pick the animation that matches what the knight is doing right now.
    fn update_animation(&mut self, velocity: Vector3) {
        let facing = self.facing();
        let restart = std::mem::take(&mut self.restart_anim);
        let locked = self.lock_target.is_some();
        let Some(anim) = self.anim.as_mut() else { return };
        let speed = velocity.length();

        match self.state {
            State::Attacking { kind, .. } => {
                let stats = attack_stats(kind);
                let name = match kind {
                    AttackKind::Light => "1H_Melee_Attack_Slice_Horizontal",
                    AttackKind::Heavy => "1H_Melee_Attack_Stab",
                };
                // Speed the animation up/down so it lasts exactly as long as the attack.
                let rate = anim.length(name) / (stats.windup + stats.recovery);
                anim.play(name, rate, restart);
            }
            State::Rolling { dir, .. } => {
                let name = Self::direction_anim(dir, facing, ["Dodge_Forward", "Dodge_Backward", "Dodge_Left", "Dodge_Right"]);
                let rate = anim.length(name) / ROLL_TIME;
                anim.play(name, rate, restart);
            }
            State::Dead => anim.play("Death_A", 1.0, false),
            State::Staggered { .. } => anim.play("Hit_B", 1.0, false),
            _ if self.reaction.is_some() => {
                let (name, _) = self.reaction.unwrap();
                anim.play(name, 1.0, false);
            }
            State::Blocking { .. } => anim.play("Blocking", 1.0, false),
            State::Free if speed < 0.1 => anim.play("Idle", 1.0, false),
            State::Free if locked => {
                // Locked on: step sideways and backwards while facing the enemy.
                let name = Self::direction_anim(velocity, facing, ["Walking_A", "Walking_Backwards", "Running_Strafe_Left", "Running_Strafe_Right"]);
                anim.play(name, 1.0, false);
            }
            State::Free if speed > WALK_SPEED + 0.5 => anim.play("Running_A", 1.0, false),
            State::Free => anim.play("Walking_A", 1.3, false),
        }
    }

    /// Choose between forward / back / left / right versions of an animation.
    fn direction_anim(dir: Vector3, facing: Vector3, names: [&'static str; 4]) -> &'static str {
        let right = Vector3::new(-facing.z, 0.0, facing.x);
        let d = dir.normalized();
        let (fwd, side) = (d.dot(facing), d.dot(right));
        if fwd.abs() >= side.abs() {
            if fwd >= 0.0 { names[0] } else { names[1] }
        } else if side < 0.0 {
            names[2]
        } else {
            names[3]
        }
    }

    fn update_reaction(&mut self, dt: f32) {
        if let Some((name, timer)) = self.reaction {
            let timer = timer - dt;
            self.reaction = if timer > 0.0 { Some((name, timer)) } else { None };
        }
    }

    // ---- Feedback: camera shake and on-screen text ----

    fn update_camera_shake(&mut self, dt: f32) {
        self.shake = (self.shake - dt).max(0.0);
        let strength = self.shake * 0.6;
        let offset = Vector3::new(
            (godot::global::randf() as f32 - 0.5) * strength,
            0.6 + (godot::global::randf() as f32 - 0.5) * strength,
            0.0,
        );
        self.spring_arm.as_mut().unwrap().set_position(offset);
    }

    fn show_message(&mut self, text: &str) {
        self.message = text.to_string();
        self.message_timer = if self.state == State::Dead { 9999.0 } else { 1.2 };
    }

    fn update_hud(&mut self) {
        let Some(node) = self.base().get_tree().get_first_node_in_group("hud") else {
            return;
        };
        let Ok(mut label) = node.try_cast::<Label>() else { return };
        let bar = |value: f32, max: f32| {
            let filled = ((value / max) * 20.0).round() as usize;
            format!("{}{}", "#".repeat(filled), ".".repeat(20 - filled.min(20)))
        };
        let lock = if self.lock_target.is_some() { "   [LOCKED ON]" } else { "" };
        let msg = if self.message_timer > 0.0 || self.state == State::Dead { self.message.as_str() } else { "" };
        let text = format!(
            "HEALTH  [{}] {:.0}\nSTAMINA [{}] {:.0}{}\n\n{}\n\n\
             WASD move | Shift sprint | Space roll | Left click light | F heavy\n\
             Right click block (tap just before a hit = PARRY) | Tab lock on | Esc free mouse",
            bar(self.health, PLAYER_MAX_HEALTH),
            self.health,
            bar(self.stamina, PLAYER_MAX_STAMINA),
            self.stamina,
            lock,
            msg
        );
        label.set_text(&text);
    }
}
