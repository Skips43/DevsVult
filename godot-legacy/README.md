> **Archived.** This is the old Godot 4.7 + Rust version of the prototype (v0.3), kept for
> reference. The game moved to **Unreal Engine 5** in December 2026: see the `unreal/` folder
> and the main README. Everything below still works if you run it from inside `godot-legacy/`
> (for example `cd ~/DevsVult/godot-legacy/rust && cargo build`).

# Deus Vult: combat prototype v0.3

A tiny test arena to feel the combat: your knight against two barbarians, some stone
pillars. No story, no map, no final art yet: just the fighting.

**About the characters:** the knight and barbarians are free **placeholder** models from
[KayKit Adventurers](https://kaylousberg.itch.io/kaykit-adventurers) by Kay Lousberg (CC0, free
for any use; license in `godot/assets/characters/`). They're cartoony, not the realistic
Witcher look we want later, but they come with 76 animations (walk, run, slash, stab, block,
dodge, hit, death) so the combat now *looks* like combat. Swapping in realistic models later
mostly means changing the animation names in `rust/src/player.rs` and `rust/src/enemy.rs`.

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

**Read the enemy glow:** no glow = normal, **red = about to strike** (parry or roll now!),
blue = guarding (use the heavy attack), yellow = stunned (hit it!), white flash = you hit it.

---

## How to run it on Ubuntu, step by step

You do steps 1 to 3 only once.

### 1. Install Rust
Open a **Terminal** (Ctrl+Alt+T) and run these one at a time:
```
sudo apt update
sudo apt install build-essential curl git
curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh
```
When it asks, press **Enter** for the standard installation. Then close the Terminal,
open a new one, and check it worked:
```
cargo --version
```

### 2. Install Godot
1. Go to https://godotengine.org/download/linux and download **Godot Engine 4.7**
   (the normal one, **not** ".NET").
2. Unzip it, for example into `~/Godot/`. Make it runnable once:
   ```
   chmod +x ~/Godot/Godot_v4.7-stable_linux.x86_64
   ```
3. Start it by double-clicking it, or from the Terminal:
   `~/Godot/Godot_v4.7-stable_linux.x86_64`

### 3. Get the code
```
cd ~
git clone https://github.com/Skips43/DevsVult.git
```
Inside you'll see:
```
DevsVult/
  rust/      <- the game code (Rust). You'll edit files in rust/src/
  godot/     <- the Godot project (scene, settings, 3D models)
  README.md  <- this file
```

### 4. Build the Rust code
```
cd ~/DevsVult/rust
cargo build
```
The first time takes a few minutes. It's done when you see `Finished`.

### 5. Open and play in Godot
1. Start Godot. In the Project Manager click **Import**.
2. Pick `~/DevsVult/godot/project.godot` and click **Import & Edit**.
3. Press **F5** (or the ▶ Play button, top right). Fight!

### Getting new versions
When new changes are pushed to GitHub, update your copy with:
```
cd ~/DevsVult
git pull
cd rust && cargo build
```
(On Windows the steps are the same idea: install Rust from rustup.rs, download Godot for
Windows, and use `run_tests.ps1` instead of `run_tests.sh`.)

---

## Changing the game (your everyday loop)

1. Open a file in `rust/src/` in an editor. **VS Code** with the **rust-analyzer**
   extension is the easiest choice (free, shows errors as you type).
2. Change something. Start with `rust/src/combat.rs`: every number there is commented.
   Try making the parry window bigger (`PARRY_WINDOW`) or the enemy faster (`ENEMY_SPEED`).
3. Close the running game window, then in the Terminal (inside `rust/`) run `cargo build` again.
4. Back in Godot press **F5**.

If Godot still runs the old code after a build, close Godot and open it again.

If Godot shows an error about **libdeus_vult.so** not found, you skipped step 4 (or it failed):
run `cargo build` and look for red `error` lines.

## Automated combat tests

The game can test itself. `godot/tests/run_tests.gd` plays 7 short fights with no window
and checks that: enemies hit you if you stand still, light attacks hurt, heavy attacks
break a guard, a well-timed parry stuns, an early block saves health but costs stamina,
a roll dodges, and enemies can be killed. It takes about 10 seconds.

In the Terminal, inside the `DevsVult` folder (use the path to *your* Godot):
```
./run_tests.sh ~/Godot/Godot_v4.7-stable_linux.x86_64
```

You should see seven `PASS` lines. A `FAIL` line says what broke, for example
`enemy should be Stunned after a parry, was Recover` if the parry window got too small.

## How we build with AI: change, test, review

This is the loop for every change, whether you or Claude makes it:

1. **One small change at a time.** "Make the roll a bit longer", not "redo combat".
2. **Test:** run `./run_tests.sh` (the robot check), then press F5 and *feel* it yourself.
   Tests catch broken rules; only you can tell if it feels good.
3. **Review and save:** if it's better, save it with git (`git add -A` then
   `git commit -m "Longer roll"`). If it's worse, throw it away with `git checkout .`
4. **Show, don't just tell.** When asking for a feel change, share a reference: a short
   For Honor parry clip, a screenshot, "like the Witcher 3 dodge".
5. **Stay on capsules until combat is fun.** Art, map and story come after.

When a new combat rule is added, a new test is added to `godot/tests/run_tests.gd` with it.

## What's in the code

| File | What it does |
|---|---|
| `rust/src/lib.rs` | The entry point Godot loads. Lists the other files. |
| `rust/src/combat.rs` | **All the numbers**: damage, armor, stamina, timings. Start here. |
| `rust/src/player.rs` | Your knight: movement, camera, lock-on, attacks, block, parry, roll. |
| `rust/src/enemy.rs` | The enemy soldier's simple brain (chase, wind up, strike, guard). |
| `rust/src/input.rs` | Creates the key bindings. |
| `rust/src/anim.rs` | Plays the models' animations and the colored glow. |
| `godot/assets/characters/` | The 3D models (Knight, Barbarian). |
| `godot/main.tscn` | The arena scene. Open it in Godot to move things around. |
| `godot/tests/run_tests.gd` | The automated combat tests. |
| `run_tests.ps1` / `run_tests.sh` | Build + run the tests in one command. |

**Armor piercing, as it works now:** enemies wear **mail**. Light slashes are *cut* damage
(mail stops half). The heavy thrust is *pierce* damage (mail stops only 10%) and it breaks
a raised guard. Cloth and plate are already in `combat.rs` for later enemies.

## Ideas for next steps
- For Honor style **directional guard** (left / top / right) with the mouse.
- Real knight model and animations (free ones from Mixamo to start).
- Stamina-based **executions** on stunned enemies, sound effects, hit-stop.
- Different enemies: a Seljuk horse archer, a plate-armored knight, the first monster.
