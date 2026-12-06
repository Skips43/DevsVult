//! Deus Vult: the Rust side of the game.
//!
//! Godot is the engine (it draws the 3D world, runs physics, reads the keyboard).
//! Rust is where *our* game rules live: how the knight moves, swings and parries.
//!
//! Each `mod` line below pulls in another file from this folder.

use godot::prelude::*;

mod anim; // plays the 3D models' animations, colors them
mod combat; // numbers for attacks, armor and stamina (easy to tweak!)
mod enemy; // a simple enemy soldier with basic AI
mod input; // creates the key bindings (WASD, mouse buttons...)
mod player; // the player's knight: movement, camera, attacks, parry, roll

/// This is the "front door" Godot knocks on when it loads our library.
struct DeusVultExtension;

#[gdextension]
unsafe impl ExtensionLibrary for DeusVultExtension {}
