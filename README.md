# 🎮 FPS Shooter — Tactical Single-Player FPS

A tactical single-player first-person shooter built from scratch in modern **C++17** and **OpenGL 3.3 Core (GLSL Shaders)**, based on the modular engine rewrite plan. Features 3 tactical combat maps with open skies, climbable cover, active teleporters, and dynamic lighting; 3 signature silenced weapons (Ghost, Spectre, Phantom) with crouch & right-click ADS zoom; autonomous BFS-pathfinding bot enemies with strictly halal character design; procedural polyphonic audio; 3 difficulty levels; automatic refills on enemy defeat; and zero-dependency standalone execution.


---

##  Features

### 1. ⚙️ Difficulty Levels & Balanced Enemy Damage
- **EASY**: Relaxed bot aiming, reduced bot damage (`0.55×`), slower bot reaction times. Great for learning maps and weapons.
- **MEDIUM**: Standard balanced tactical combat (`0.85×` bot damage) with burst firing, pathfinding, and strafing.
- **HARD**: Sharp bot combatants (`1.15×` bot damage) with tighter accuracy, faster reactions, and extra shields.
- Toggle anytime from the Main Menu or Pause Menu using **`[D]`** or hotkeys **`[4]`**, **`[5]`**, **`[6]`**.

### 2. 💉 Instant Health, Ammo & Credit Rewards on Elimination
- Defeating any enemy automatically grants **+30 HP** (up to 100 max), **+30 Reserve Ammo** for all weapons, and **+$300 Credits**!
- Spend earned credits in the **Arsenal & Tactical Store (`[B]`)** on Heavy Shields (`$300`), Tactical Medkits (`$300`), or Ammo Crates (`$200`).
- Defeated bots also drop physical Health Vials, Shield Cells, and Ammo Packs on the ground.

### 3. 🗺️ 3 Distinct Multi-Lane Tactical Maps (`48×48` Carved Architecture)
Each map has its own multi-zone floor & wall texture palette, custom sky dome & horizon silhouette, sun/fog lighting profile, indoor vaulted rooms, walk-up ramps to `2.0m` high-ground decks, `1.22m` crouch-peek half-walls, masonry archways, and `95–110+` bespoke landmarks:
- **BIND (Moroccan Desert Noon)**: Asymmetric 2-site outpost with **no open Mid** — rotate through the **Striped-Awning Bazaar**, indoor **B-Hookah** (with `2.0m` elevated window ledge), indoor **A-Showers**, **U-Hall**, **B-Long Oasis Fountain**, elevated **A-Tower**, curved desert date palms, clay amphorae, brass lanterns, and **2 active glowing Teleporters** against distant desert mesas.
  <img width="1919" height="1079" alt="image" src="https://github.com/user-attachments/assets/d34fdbc1-62b3-45c4-ad09-ed4056359809" />

- **HAVEN (Highland Monastery Golden Sunset)**: Unique **3-site monastery (`A`, `B`, `C`)** featuring an enclosed **Site B Crimson Pagoda Pavilion** with upturned eaves, indoor cedar-wood **Garage**, mossy stone **A-Sewers**, grassy **Mid Courtyard**, Himalayan **Cherry-Blossom Sakura trees**, carved **Toro stone pagoda lanterns**, bronze incense braziers, and elevated **A-Tower** & **C-Platform** ringed by snow-dusted mountain peaks.
  <img width="1919" height="1005" alt="image" src="https://github.com/user-attachments/assets/1f81e585-3d8f-47e3-b855-172c4dcc29bc" />

- **ASCENT (Venetian Floating Piazza Morning)**: Open *sampietrini* cobblestone **Mid Courtyard** with an Istrian-stone **Wellhead**, walkable **`2.0m` Elevated Mid Catwalk** (with north & south ramps), checkered-marble **Market & Café-Awning Pizza**, **Tree Atrium** with a grand Mediterranean canopy, walled **B-Site Parapet & Boat House**, tall **Italian Cypress spires**, twin-globe wrought-iron lamps, blooming flower planters, and **Site A Rafters / Heaven**.
  <img width="1918" height="1002" alt="image" src="https://github.com/user-attachments/assets/2217d238-19f3-4918-a734-9a816b22f571" />

- **Tactical Blueprint Minimap**: Per-tile color-coded radar distinguishing lanes, indoor rooms, `2.0m` high-ground decks, ramps, Radianite stacks, cover blocks, sites, and teleporters.

### 4. 🔫 3 Silenced Weapons, Articulated 3D Reloads & ADS Zoom
- **Phantom**: Silenced assault rifle (30 rounds, 90 reserve, automatic fire, **39 body / 140 headshot** damage).
- **Spectre**: Silenced SMG (30 rounds, 90 reserve, rapid-fire spray, **22 body / 66 headshot** damage).
- **Ghost**: Silenced sidearm (15 rounds, 45 reserve, semi-auto precision tap, **30 body / 105 headshot** damage).
- **Multi-Stage 3D Reload Animation (`[R]`)**: Separate receiver, magazine, and reciprocating slide/bolt meshes execute a 4-phase tactical reload (tilt/inspect → magazine release & dropped-mag FX → fresh magazine seat slap → slide/bolt rack) synced with 3-stage procedural reload audio and a segmented HUD reload bar. Switching weapons cleanly cancels an active reload.
- **Crouching (`Left Ctrl` / `C`) & Right-Click ADS**: Duck behind low planters/barrels, silence footsteps, zoom FOV (`90°` → `72°`), and tighten weapon spread.

### 5. ⏱️ Time-Based High Score & Best-Time Records
- **Live Split Timer**: Real-time `MM:SS.cc` match clock in the top HUD compared against your saved Best Time for the active `(Map × Difficulty)` bracket.
- **Speed-Driven Arcade Scoring**: Clearing all 25 eliminations awards a speed score (`round((300000 / max(15.0, clearSeconds)) * difficultyMultiplier)`) plus `+75` bonus points per headshot elimination and a Speed Rank (**S**, **A**, **B**, or **C**).
- **Automatic Local Persistence**: Fastest clear times, per-bracket high scores, and all-time high score are saved automatically to `fps_highscore.dat` alongside `fps shooting.exe` (with `%LOCALAPPDATA%` fallback if read-only) and displayed on Main Menu map cards and the Post-Match Summary screen.

### 6. 🤖 Halal Character Design & Smart BFS Bot AI
- Strictly featureless tactical combat bots: **NO eyes, NO nose, NO mouth, NO ears, and NO facial structure**.
- **4 Bot Types**: Scout, Enforcer, Sentinel, and Sniper — navigating doorways via **BFS grid pathfinding**, strafing, retreating to cover when low HP, and displaying floating 3D health/shield bars when damaged.

### 7. 🔊 Procedural Audio & Crisp TrueType HUD
- **12-Voice Procedural Audio Engine**: Silenced weapon shots, metallic headshot *dink*, kill confirmation chime, footsteps, 3-stage reload clicks, new-record victory fanfare, pickups, and teleporter warp (`[V]` to mute/unmute).
- **Anti-Aliased TrueType UI**: Crisp baked font atlas, dynamic crosshair with hit markers & segmented reload bar, live split timer, directional red damage indicators, and real-time radar/minimap.

---

## 🕹️ Controls

| Key | Action |
|---|---|
| **W, A, S, D** | Move Forward / Left / Backward / Right |
| **Mouse Look** | Aim / Look around (Raw mouse capture) |
| **Left Click** | Fire Weapon |
| **Right Click (Hold)** | Aim Down Sights (ADS Zoom & Tighter Spread) |
| **Left Shift** | Sprint |
| **Left Ctrl / C** | Crouch (Silent Walk & Tighter Spread) |
| **Spacebar** | Jump (Climb Step-Boxes & Crates) |
| **R** | Reload |
| **1, 2, 3 / Scroll** | Equip Phantom (1), Spectre (2), Ghost (3) |
| **B** | Open Arsenal & Tactical Credit Store |
| **D** | Toggle Difficulty (Easy / Medium / Hard) |
| **V** | Mute / Unmute Audio SFX |
| **ESC** | Pause Menu / Resume |

---

##  Running on Any Windows PC (Zero Dependencies)

Built as an optimized `Release` `WIN32` binary with **full static linking** (`-static -static-libgcc -static-libstdc++` and static GLFW). It has **zero third-party DLL dependencies** and runs directly on any clean Windows PC without a background console window.

- **Direct Executable**: Double-click **`fps shooting.exe`** in the project root folder.
- **Run Batch File**: Double-click **`run.bat`**.
- **Rebuild Anytime**: Double-click **`build.bat`** (auto-configures CMake `Release` build and updates `fps shooting.exe`).

---

## 📚 Technical Report & Study Guide

See [**PROJECT_REPORT.md**](PROJECT_REPORT.md) for the complete architecture, OpenGL 3.3 Core pipeline, GLSL lighting & fog equations, VAO/VBO/EBO memory layouts, DDA raycasting, elevation-aware BFS bot AI, procedural texture/audio synthesis, and study/viva Q&A.
