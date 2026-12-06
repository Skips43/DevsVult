# Deus Vult: combat prototype v0.4 (Unreal Engine 5)

A tiny test arena to feel the combat: your knight against two barbarians, some stone
pillars. No story, no map, no final art yet: just the fighting.

The game moved from Godot + Rust to **Unreal Engine 5 + C++** in December 2026. The old
version is kept, untouched, in [`godot-legacy/`](godot-legacy/README.md).

**About the look:** for now the fighters are built from simple shapes (cylinders, boxes,
a sphere head) and the arena is made in code, so the project needs no art files at all.
The sword swings, the shield comes up, you tumble when you roll, and enemies glow to show
what they're about to do. Realistic models and animations from Fab (Unreal's free asset
store) are the next step.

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
| Esc | Stop playing (in the editor) |

**Read the enemy glow:** no glow = normal, **red = about to strike** (parry or roll now!),
blue = guarding (use the heavy attack), yellow = stunned (hit it!), white flash = you hit it.

---

## How to set it up on Windows, step by step

You do steps 1 to 4 only once. Unreal needs a good PC: it won't run well on the old
Ubuntu laptop. You need about **150 GB free** disk space in total.

### 1. Install the Epic Games Launcher and Unreal Engine
1. Go to https://store.epicgames.com/download, download the **Epic Games Launcher** and
   install it. Sign in (or create a free Epic account).
2. In the launcher click **Unreal Engine** (left side), then the **Library** tab.
3. Click the **+** next to "ENGINE VERSIONS", pick **5.8** in the little version menu,
   and click **Install**.
4. Before it starts, click **Options** and **untick** the platforms you don't need
   (Android, iOS, Linux...) to save a lot of space. Keep "Starter Content" and
   "Templates and Feature Packs" ticked. Then let it download (it's big, be patient).

### 2. Install Visual Studio 2022 (the C++ compiler)
Unreal turns our C++ code into the game with Microsoft's compiler.
1. Go to https://visualstudio.microsoft.com/vs/older-downloads/ and download
   **Visual Studio 2022 Community** (free).
   (Visual Studio 2026 also exists, but people report build problems with Unreal 5.8,
   so 2022 is the safe choice for now.)
2. Run the installer. On the **Workloads** tab tick:
   - **Game development with C++**. On the right, under "Optional", also tick
     **Unreal Engine installer** and **IDE support for Unreal Engine** if you see them.
   - **Desktop development with C++**
   - **.NET desktop development**
3. Click **Install**. Restart the PC when it's done.

### 3. Get the code
Easiest way: install **GitHub Desktop** (https://desktop.github.com), sign in with the
GitHub account that owns the repository, then **File > Clone repository** and pick
`Skips43/DevsVult`. Choose a short folder like `C:\Dev\DevsVult`.

Inside you'll see:
```
DevsVult/
  unreal/          <- the Unreal project (open DeusVult.uproject)
    Source/DeusVult/   <- the game code (C++). You'll edit files here.
    Config/            <- project settings
  godot-legacy/    <- the old Godot + Rust version
  README.md        <- this file
```

### 4. Build and open the project
1. Open the folder `DevsVult\unreal` in File Explorer.
2. **Double-click `DeusVult.uproject`.** Unreal says the "DeusVult" modules are missing
   and asks *"Would you like to rebuild them now?"*. Click **Yes**.
   The first build takes a few minutes (a progress window may appear, or nothing at all:
   wait). Then the editor opens.
3. If it says the build **failed**: right-click `DeusVult.uproject` >
   **Generate Visual Studio project files** (on Windows 11 it's under
   "Show more options"). Open the new `DeusVult.sln` in Visual Studio 2022, pick
   **Development Editor** and **Win64** at the top, then **Build > Build Solution**.
   The **Error List** at the bottom says what's wrong: copy those lines to Claude.
4. The first time the editor opens it compiles shaders (bottom right corner, can take
   10 to 30 minutes). Let it finish.

### 5. Play
1. Press the green **Play** button at the top (or **Alt+P**).
2. Click inside the game view so it captures the mouse. Fight!
3. **Esc** stops playing. **Shift+F1** frees the mouse without stopping.

The editor view looks empty and dark before you press Play: that's normal, the arena,
the sun and the enemies are created by the code when the game starts
(see `DVArena.cpp` and `DVGameMode.cpp`).

### Getting new versions
In GitHub Desktop click **Fetch origin**, then **Pull**. Then double-click
`DeusVult.uproject` again: if the code changed it asks to rebuild, click **Yes**.

---

## Changing the game (your everyday loop)

1. Close the Unreal Editor.
2. Open a file in `unreal/Source/DeusVult/`. Start with **`DVCombatRules.h`**: every
   number is there and commented. Try a bigger parry window (`ParryWindow`) or a faster
   enemy (`EnemySpeed`). Distances are in centimeters (300 = 3 meters).
3. Double-click `DeusVult.uproject`, click **Yes** to rebuild, press Play.

(Unreal also has **Live Coding**, Ctrl+Alt+F11, to rebuild while the editor stays open.
It's handy for small changes inside `.cpp` files; for anything else, the close-and-reopen
loop above is the safe one.)

## Automated combat tests

The game can test itself. `Source/DeusVult/Tests/DVCombatRulesTests.cpp` has 10 checks
of the combat rules: enemies hit you if you stand still, light attacks hurt, a guard
stops light attacks, heavy attacks break a guard, a well-timed parry works (and an early
block doesn't count), blocking needs stamina, a roll dodges, stunned enemies take bonus
damage, pierce beats mail, and enemies can be killed.

**In the editor:** **Tools > Session Frontend** (in some versions **Tools > Test
Automation**), open the **Automation** tab, tick **DeusVult**, click **Start Tests**.
Ten green ticks = all good.

**From PowerShell** (editor closed), inside the `unreal` folder:
```
.\run_tests.ps1
```
Each test prints a `Result={Success}` line. A failed one says what broke.

## How we build with AI: change, test, review

1. **One small change at a time.** "Make the roll a bit longer", not "redo combat".
2. **Test:** run the automated tests, then press Play and *feel* it yourself.
   Tests catch broken rules; only you can tell if it feels good.
3. **Review and save:** if it's better, commit it in GitHub Desktop with a short
   message ("Longer roll"). If it's worse, right-click the changed files > **Discard changes**.
4. **Show, don't just tell.** When asking for a feel change, share a reference: a short
   For Honor parry clip, a screenshot, "like the Witcher 3 dodge".
5. **Combat first.** Art, map and story come after the fighting is fun.

When a new combat rule is added, a new test goes in `DVCombatRulesTests.cpp` with it.

## What's in the code

| File (in `unreal/Source/DeusVult/`) | What it does |
|---|---|
| `DVCombatRules.h` / `.cpp` | **All the numbers and rules**: damage, armor, stamina, timings, parry/block/dodge. Start here. |
| `DVKnight.h` / `.cpp` | Your knight: controls, camera, lock-on, attacks, block, parry, roll. |
| `DVEnemy.h` / `.cpp` | The barbarian's simple brain (chase, wind up, strike, guard). |
| `DVFighter.h` / `.cpp` | What both share: the shape body, its poses and colors, turning and moving. |
| `DVGameMode.h` / `.cpp` | Starts the match: picks the knight and HUD, spawns the arena and enemies, restarts. |
| `DVArena.h` / `.cpp` | The test arena made in code: floor, pillars, sun, sky, fog. |
| `DVHUD.h` / `.cpp` | Health and stamina bars, messages, enemy health, controls help. |
| `Tests/DVCombatRulesTests.cpp` | The automated combat tests. |
| `DeusVult.Build.cs` | Which engine parts the code uses. |

**Armor piercing, as it works now:** enemies wear **mail**. Light slashes are *cut* damage
(mail stops half). The heavy thrust is *pierce* damage (mail stops only 10%) and it breaks
a raised guard. Cloth and plate are already in `DVCombatRules.h` for later enemies.

**About Blueprints:** Unreal's visual scripting. We keep the game rules in C++ (easy for
AI to write and review, easy to test), and will use Blueprints where they are the natural
tool: animation blueprints, UI widgets, and tweaking values in the editor.

## Ideas for next steps
- Real knight and enemy models with animations: Unreal's free **Mannequin** (Third Person
  template) first, then medieval characters from **Fab** (fab.com, many free ones).
- For Honor style **directional guard** (left / top / right) with the mouse.
- Executions on stunned enemies, hit-stop, sound effects.
- New enemies: a Seljuk horse archer, a plate-armored knight, the first monster.
