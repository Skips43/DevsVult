//! Creates the game's controls in code, so the project works without extra setup.
//! (You can still see and change them in Godot: Project > Project Settings > Input Map.)

use godot::classes::{InputEventKey, InputEventMouseButton, InputMap};
use godot::global::{Key, MouseButton};
use godot::prelude::*;

enum Bind {
    Key(Key),
    Mouse(MouseButton),
}

pub fn setup_controls() {
    let controls: &[(&str, Bind)] = &[
        ("move_forward", Bind::Key(Key::W)),
        ("move_back", Bind::Key(Key::S)),
        ("move_left", Bind::Key(Key::A)),
        ("move_right", Bind::Key(Key::D)),
        ("sprint", Bind::Key(Key::SHIFT)),
        ("roll", Bind::Key(Key::SPACE)),
        ("attack_light", Bind::Mouse(MouseButton::LEFT)),
        ("attack_heavy", Bind::Key(Key::F)),
        ("block", Bind::Mouse(MouseButton::RIGHT)),
        ("lock_on", Bind::Key(Key::TAB)),
        ("restart", Bind::Key(Key::R)),
    ];

    let mut map = InputMap::singleton();
    for (name, bind) in controls {
        let action = StringName::from(*name);
        if map.has_action(&action) {
            continue; // already set up (for example, you changed it in the editor)
        }
        map.add_action(&action);
        match bind {
            Bind::Key(key) => {
                let mut ev = InputEventKey::new_gd();
                ev.set_physical_keycode(*key);
                map.action_add_event(&action, &ev);
            }
            Bind::Mouse(button) => {
                let mut ev = InputEventMouseButton::new_gd();
                ev.set_button_index(*button);
                map.action_add_event(&action, &ev);
            }
        }
    }
}
