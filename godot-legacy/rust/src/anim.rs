//! Helpers for the 3D characters (models from KayKit, free CC0 license).
//!
//! The models come with 76 ready-made animations (Idle, Walking_A, Block, Death_A...).
//! `CharacterAnim` plays the right one and blends smoothly between them.
//! `Tint` paints a see-through color over the whole model (red = about to attack, etc.).

use godot::classes::animation::LoopMode;
use godot::classes::base_material_3d::{ShadingMode, Transparency};
use godot::classes::{AnimationPlayer, MeshInstance3D, Node, Node3D, StandardMaterial3D};
use godot::prelude::*;

/// Animations that should repeat forever instead of stopping at the end.
const LOOPING: &[&str] = &[
    "Idle",
    "Walking_A",
    "Walking_Backwards",
    "Running_A",
    "Running_Strafe_Left",
    "Running_Strafe_Right",
    "Blocking",
];

pub struct CharacterAnim {
    player: Gd<AnimationPlayer>,
    current: String,
}

impl CharacterAnim {
    /// Finds the AnimationPlayer inside an imported model.
    pub fn new(model: &Gd<Node3D>) -> Option<Self> {
        let node = model.find_child_ex("AnimationPlayer").recursive(true).owned(false).done()?;
        let player = node.try_cast::<AnimationPlayer>().ok()?;
        for name in LOOPING {
            if let Some(mut anim) = player.get_animation(*name) {
                anim.set_loop_mode(LoopMode::LINEAR);
            }
        }
        Some(Self { player, current: String::new() })
    }

    /// Play `name` at `speed` (1.0 = normal). Does nothing if it's already playing,
    /// unless `restart` is true (used to swing again with the same attack).
    pub fn play(&mut self, name: &str, speed: f32, restart: bool) {
        if self.current == name && !restart {
            self.player.set_speed_scale(speed);
            return;
        }
        self.current = name.to_string();
        self.player.set_speed_scale(speed);
        self.player.play_ex().name(name).custom_blend(0.12).done();
        if restart {
            self.player.seek_ex(0.0).update(true).done();
        }
    }

    /// Length of an animation in seconds (at normal speed).
    pub fn length(&self, name: &str) -> f32 {
        self.player.get_animation(name).map(|a| a.get_length()).unwrap_or(1.0)
    }
}

/// Shows only the listed props (sword, shield...) and hides every other one.
pub fn show_only_props(model: &Gd<Node3D>, all_props: &[&str], keep: &[&str]) {
    for prop in all_props {
        if let Some(node) = model.find_child_ex(*prop).recursive(true).owned(false).done() {
            if let Ok(mut node) = node.try_cast::<Node3D>() {
                node.set_visible(keep.contains(prop));
            }
        }
    }
}

/// A colored glow painted over a whole character.
pub struct Tint {
    material: Gd<StandardMaterial3D>,
    meshes: Vec<Gd<MeshInstance3D>>,
    on: bool,
}

impl Tint {
    pub fn new(model: &Gd<Node3D>) -> Self {
        let mut material = StandardMaterial3D::new_gd();
        material.set_shading_mode(ShadingMode::UNSHADED);
        material.set_transparency(Transparency::ALPHA);
        let meshes = model
            .find_children_ex("*").type_("MeshInstance3D").recursive(true).owned(false).done()
            .iter_shared()
            .filter_map(|n: Gd<Node>| n.try_cast::<MeshInstance3D>().ok())
            .collect();
        Self { material, meshes, on: false }
    }

    /// `Some(color)` to glow (the color's alpha sets how strong), `None` to switch off.
    pub fn set(&mut self, color: Option<Color>) {
        match color {
            Some(c) => {
                self.material.set_albedo(c);
                if !self.on {
                    for mesh in self.meshes.iter_mut() {
                        mesh.set_material_overlay(&self.material);
                    }
                    self.on = true;
                }
            }
            None if self.on => {
                for mesh in self.meshes.iter_mut() {
                    mesh.set_material_overlay(Option::<&Gd<StandardMaterial3D>>::None);
                }
                self.on = false;
            }
            None => {}
        }
    }
}
