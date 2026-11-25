# 🎮 FPS Shooter — Tactical Single-Player FPS

A tactical single-player first-person shooter built from scratch in modern **C++17** and **OpenGL 3.3 Core (GLSL Shaders)**, based on the modular engine rewrite plan. Features 3 tactical combat maps with open skies and trees, 3 signature silenced weapons (Ghost, Spectre, Phantom), autonomous bot enemies with halal character design, 3 difficulty levels, automatic refills on enemy defeat, and zero-dependency standalone execution.

---

## ✨ Features

### 1. ⚙️ Difficulty Levels
- **EASY**: Relaxed bot aiming, 0.75× bot damage, slower bot reaction times. Great for learning maps and weapons.
- **MEDIUM**: Standard balanced tactical combat with realistic burst firing and strafing.
- **HARD**: Aggressive bot combatants with tight accuracy, fast peek reactions, 1.35× damage, and extra shields.
- Toggle anytime from the Main Menu or Pause Menu using **`[D]`** or hotkeys **`[4]`**, **`[5]`**, **`[6]`**.

### 2. 💉 Instant Health & Ammo Refill on Elimination
- Defeating any enemy automatically grants **+30 HP** (up to 100 max) and **+30 Reserve Ammo** for all weapons!
- Visual feedback: A green healing sparkle burst surrounds the player with an on-screen alert banner.
- In addition, defeated bots drop physical Radianite Health Vials, Shield Cells, and Ammo Packs on the ground.

### 3. 🗺️ 3 Tactical Combat Maps with Open Skies & Foliage
- **BIND**: Moroccan desert theme with warm sandstone walls, sand-tile ground, open sky, **desert palm trees**, brass street lanterns, supply barrels, **Site A** (bath hall, Radianite crates), **Site B** (hookah window, garden), and the one-way **Teleporter corridor**.
- **HAVEN**: Monastery theme featuring open courtyards, **monastery pagoda trees**, stone pagoda lanterns, **3 bomb sites (A, B, and C)**, A-Long sightlines, and central pavilion shrine.
- **ASCENT**: Venetian architecture under open blue skies, featuring **Italian cypress trees**, Venetian street lamps with glowing globes, planters, supply barrels, **Mid Courtyard** (catwalk, mid arches), **Site A** (heaven balcony & Radianite generator), and **Site B** (boathouse & market).
- **Atmospheric Open Sky**: Continuous sky dome with zenith-to-horizon gradient, sun disc, and subtle distance haze.

### 4. 🔫 3 Weapons
- **Ghost**: Silenced sidearm (15 rounds, 45 reserve, semi-auto tap fire, 30 body / 105 headshot damage).
- **Spectre**: Silenced SMG (30 rounds, 90 reserve, high fire rate spray, 22 body / 66 headshot damage).
- **Phantom**: Silenced assault rifle (30 rounds, 90 reserve, accurate burst, automatic fire, 35 body / 140 headshot damage).
- **First-Person 3D Viewmodels**: Fully rendered on-screen with real-time recoil kick, walking headbob/sway, reload dip animations, and glowing muzzle flashes.
- Switch via hotkeys `[1]`, `[2]`, `[3]`, mouse scroll wheel, or the Arsenal Buy Menu (`[B]`).

### 5. 🤖 Halal Character & Enemy Design
- Strictly featureless tactical combat bots: **NO eyes, NO nose, NO mouth, NO ears, and NO facial structure**.
- Styled as tactical combat training bots with smooth metallic helmets, armor pauldrons, glowing chest power cores, and leg greaves.
- **4 Bot Types**: Scout, Enforcer, Sentinel, and Sniper.
- Hit effects use glowing Radianite energy sparks and disintegration bursts upon defeat (no biological blood or gore).

### 6. 🖥️ Tactical HUD & Minimap
- **Dynamic Crosshair**: 4-tick crosshair with center dot, recoil bloom, and hit markers (`X` ticks: white on body hit, red on headshot!).
- **Minimap / Radar (Top-Left)**: Displays map walls, bomb sites, player position with directional view cone, and enemy bot pings.
- **Health & Shield**: 100 Health + 50 Heavy Shield (absorbs 66% of incoming damage).

---

## 🕹️ Controls

| Key | Action |
|---|---|
| **W, A, S, D** | Move Forward / Left / Backward / Right |
| **Mouse Look** | Aim / Look around (Raw mouse capture) |
| **Left Click** | Fire Weapon |
| **Left Shift** | Sprint |
| **Spacebar** | Jump |
| **R** | Reload |
| **1, 2, 3** | Equip Phantom (1), Spectre (2), Ghost (3) |
| **Scroll Wheel** | Cycle previous / next weapon |
| **B** | Open Arsenal / Buy Menu |
| **D** | Toggle Difficulty (Easy / Medium / Hard) |
| **ESC** | Pause Menu / Resume |

---

## 🚀 Running on Any Windows PC (Zero Dependencies)

The game is built with **static linking** (`-static -static-libgcc -static-libstdc++` and static GLFW). It has **zero third-party DLL dependencies** and runs directly on any clean Windows PC without needing anything installed.

### Option 1: Direct Executable
Just double-click **`fps shooting.exe`** in the project root folder.

### Option 2: Run Batch File
Double-click **`run.bat`**.

### Option 3: Rebuild Anytime
Double-click **`build.bat`**.
