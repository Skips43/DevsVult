# Deus Vult: combat prototype v0.1

A tiny test arena to feel the combat: one crusader knight (you, white with a red cross),
two enemy soldiers, some stone pillars. No story, no map, no real art yet: just the
fighting. Everything is boxes and capsules on purpose. Art comes much later.

Built with **Godot 4.7** (the engine) and **Rust** (all game rules), connected by
**godot-rust (gdext 0.5)**.

## Controls

| Key | Action |
|---|---|
| W A S D | Move (relative to the camera) |
| Mouse | Turn the camera |
| Shift | Sprint |
| Space | Roll (you can't be hit at the start of a roll) |
| Left click | Light attack: fast slash (cut damage) |
| F | Heavy attack: slow thrust that **pierces mail** and **breaks guard** |
| Right click (hold) | Block |
| Right click (tap just before a hit) | **PARRY**: the enemy is stunned and takes 1.5x damage |
| Tab | Lock on to the nearest enemy (camera and body stay on it) |
| R | Restart after dying |
| Esc | Free the mouse (click the window to grab it again) |

**Read the enemy colors:** brown = normal, **red = about to strike** (parry or roll now!),
blue = guarding (use the heavy attack), yellow = stunned (hit it!), white flash = you hit it.

---

## How to run it on your PC (Windows), step by step

You do steps 1 to 3 only once.

### 1. Install Rust
1. Go to https://rustup.rs and download **rustup-init.exe**.
2. Run it. If it says you need the **Visual Studio C++ Build Tools**, let it install them
   (pick "Quick install"). This takes a while and may need a restart.
3. When it asks, choose **1) Proceed with standard installation**.
4. Check it worked: open **PowerShell** (Start menu, type "PowerShell") and type:
   ```
   cargo --version
   ```
   You should see something like `cargo 1.9x.x`. If it says "not recognized", close
   PowerShell and open it again.

### 2. Install Godot
1. Go to https://godotengine.org/download and download **Godot Engine 4.7** for Windows
   (the normal one, **not** the ".NET" version).
2. It's a zip file. Unzip it anywhere, for example `C:\Godot\`. There's no installer:
   you just double-click the `.exe` to start Godot.

### 3. Put the project somewhere
Unzip / copy this `deus-vult` folder to, for example, `C:\Games\deus-vult`.
Inside you'll see:
```
deus-vult/
  rust/      <- the game code (Rust). You'll edit files in rust/src/
  godot/     <- the Godot project (scene, settings)
  README.md  <- this file
```

### 4. Build the Rust code
In PowerShell:
```
cd C:\Games\deus-vult\rust
cargo build
```
The first time takes a few minutes (it downloads and compiles godot-rust). After that it
takes seconds. It's done when you see `Finished`.

### 5. Open and play in Godot
1. Start Godot. In the Project Manager click **Import**.
2. Pick the file `C:\Games\deus-vult\godot\project.godot` and click **Import & Edit**.
3. Press **F5** (or the ▶ Play button, top right). Fight!

---

## Changing the game (your everyday loop)

1. Open a file in `rust/src/` in an editor. **VS Code** with the **rust-analyzer**
   extension is the easiest choice (free, shows errors as you type).
2. Change something. Start with `rust/src/combat.rs`: every number there is commented.
   Try making the parry window bigger (`PARRY_WINDOW`) or the enemy faster (`ENEMY_SPEED`).
3. Close the running game window, then in PowerShell run `cargo build` again.
4. Back in Godot press **F5**.

If `cargo build` says **"Access is denied"** or **"being used by another process"**, Godot is
holding the old code. Close Godot, build, and open it again.

If Godot shows an error about **deus_vult.dll** not found, you skipped step 4 (or it failed):
run `cargo build` and look for red `error` lines.

## What's in the code

| File | What it does |
|---|---|
| `rust/src/lib.rs` | The entry point Godot loads. Lists the other files. |
| `rust/src/combat.rs` | **All the numbers**: damage, armor, stamina, timings. Start here. |
| `rust/src/player.rs` | Your knight: movement, camera, lock-on, attacks, block, parry, roll. |
| `rust/src/enemy.rs` | The enemy soldier's simple brain (chase, wind up, strike, guard). |
| `rust/src/input.rs` | Creates the key bindings. |
| `godot/main.tscn` | The arena scene. Open it in Godot to move things around. |

**Armor piercing, as it works now:** enemies wear **mail**. Light slashes are *cut* damage
(mail stops half). The heavy thrust is *pierce* damage (mail stops only 10%) and it breaks
a raised guard. Cloth and plate are already in `combat.rs` for later enemies.

## Ideas for next steps
- For Honor style **directional guard** (left / top / right) with the mouse.
- Real knight model and animations (free ones from Mixamo to start).
- Stamina-based **executions** on stunned enemies, sound effects, hit-stop.
- Different enemies: a Seljuk horse archer, a plate-armored knight, the first monster.
