# 🔄 FPS Game — Complete Rewrite Plan

This is the plan for rewriting the current **single-file, 3,200-line FreeGLUT / legacy-OpenGL** FPS into a **modern, modular C++17 game** using **GLFW + modern OpenGL (shaders)**.

---

## 0. Why rewrite this way?

| Current | Rewrite |
|---|---|
| One `main.cpp` with everything | Small modules, one responsibility each |
| FreeGLUT (deprecated, callback-spaghetti, no raw mouse delta) | **GLFW** (modern, proper mouse capture, Vulkan-ready) |
| Fixed-function pipeline (`glBegin/glEnd`, `gluOrtho2D`) | **GLAD-loaded OpenGL 3.3 core** + GLSL shaders (VAOs/VBOs, instancing-ready) |
| Hand-rolled math with `<cmath>` | **GLM** (`glm::vec3`, `mat4`, `lookAt`, `perspective`) |
| Manual `g++` via `build.bat` | **CMake** (works with MinGW, MSVC, CI later) |
| Text via GLUT bitmap fonts | **stb_truetype** baked font atlas (later milestone) |
| No audio, no asset files | Optional **miniaudio** + real asset pipeline (later milestone) |

**Golden rule of the rewrite:** get a spinning triangle running in the new stack *first*, then port one system at a time so the game is always buildable.

---

## 1. How to start — step-by-step

### Phase 0 — Foundations (do this first, before writing any game code)
1. **Install / verify toolchain**: MSYS2 MinGW64 `g++` (you have it), plus `cmake` (`pacman -S mingw-w64-x86_64-cmake`).
2. **Fetch libraries** via MSYS2 (simplest on Windows):
   ```
   pacman -S mingw-w64-x86_64-glfw mingw-w64-x86_64-glm
   ```
   Vendor **GLAD** (`glad.c` + headers) and later **stb** headers directly into `external/` so the build has zero surprises.
3. **New CMake project skeleton** in `projects/fps-game-v2/` with the structure below.
4. **Milestone A — "Triangle"**: window opens, GLAD loads, clear-color runs, a shader draws a triangle. Nothing else matters until this works.

### Phase 1 — Core engine bones (Milestones B–D)
5. **Milestone B — "Camera"**: `Window`, `Input` (raw mouse delta, key map), `Camera` (yaw/pitch fly-cam, GLM `perspective` + `lookAt`). You can walk around an empty colored void.
6. **Milestone C — "World"**: port the 40×40 tile map into `Map`, render walls/floor/ceiling with a single textured shader + VAOs (one static mesh for the whole map). Port the 5 procedural texture generators into `TextureGen` (they're pure pixel-math — reuse almost as-is).
7. **Milestone D — "Movement"**: AABB-vs-tile collision, sprint, head-bob, gravity/jump. Copy the collision math from old `main.cpp` almost line-for-line.

### Phase 2 — Gameplay (Milestones E–H)
8. **Milestone E — "Shooting"**: hitscan raycast vs tiles & enemies, tracers, muzzle flash, recoil, the 3-weapon table.
9. **Milestone F — "Enemies"**: port the 4 enemy types + state machine (chase/strafe/retreat/cover) and LOS raycast.
10. **Milestone G — "Waves & pickups"**: wave escalation, drops, bob animation.
11. **Milestone H — "FX"**: particles (instanced points/quads), decals, screen shake, damage indicators.

### Phase 3 — Polish (Milestones I–K)
12. **Milestone I — "HUD"**: ortho overlay pass, baked-font text renderer, bars, minimap, menus, game states.
13. **Milestone J — "Audio"** *(optional)*: miniaudio — shoot, hit, pickup, wave-start sounds.
14. **Milestone K — "Ship"**: gameplay tuning pass, README v2, one-command build.

**Working rhythm per milestone:** write the module → build (`cmake --build build`) → run → commit → next. Never let `main.cpp` grow past ~150 lines; if it does, push code down into a module.

---

## 2. Target file structure

```
projects/fps-game-v2/
│
├── CMakeLists.txt                  # Root build: C++17, links glfw, opengl32, glad
├── .gitignore                      # build/, *.exe
├── README.md                       # New README for v2 (write at Milestone K)
├── REWRITE_PLAN.md                 # This file — delete/archive when done
│
├── external/                       # Vendored third-party (no build surprises)
│   ├── glad/
│   │   ├── include/glad/glad.h
│   │   ├── include/KHR/khrplatform.h
│   │   └── src/glad.c
│   ├── stb/                        # stb_truetype.h, stb_image.h (HUD & assets later)
│   └── miniaudio/miniaudio.h       # (optional, Milestone J)
│
├── assets/                         # Real files only (fonts/sounds later); textures stay procedural
│   └── fonts/
│
└── src/
    ├── main.cpp                    # ~100 lines: create subsystems, run the loop, nothing else
    │
    ├── core/                       # ── Engine layer (knows nothing about the game) ──
    │   ├── Window.h/.cpp           # GLFW window + GL context, VSync, resize callback
    │   ├── Input.h/.cpp            # Key/mouse state, raw mouse-delta, wheel, per-frame polling
    │   ├── Time.h/.cpp             # Delta time, fixed-timestep accumulator, fps counter
    │   ├── Shader.h/.cpp           # Load/compile GLSL, uniform helpers (GLM-friendly)
    │   ├── Texture.h/.cpp          # Upload pixel data, bind, mipmaps, samplers
    │   ├── Mesh.h/.cpp             # VAO/VBO/EBO wrapper; static mesh from vertex arrays
    │   └── Camera.h/.cpp           # FPS cam: yaw/pitch, view/projection, head-bob hook
    │
    ├── world/                      # ── The level ──
    │   ├── Map.h/.cpp              # 40×40 tile grid, AABB-vs-tile collision queries, LOS raycast
    │   ├── MapRenderer.h/.cpp      # Builds ONE static mesh for floor/walls/ceiling; textured draw
    │   ├── MapGen.h/.cpp           # Procedural map layout (4 rooms, pillars, corridors, cover)
    │   └── TextureGen.h/.cpp       # Port of the 5 procedural texture generators (pixel math)
    │
    ├── game/                       # ── Game rules & entities (no OpenGL calls here!) ──
    │   ├── Game.h/.cpp             # Top-level state machine MENU/PLAYING/PAUSED/GAME_OVER + update()
    │   ├── Player.h/.cpp           # Move/collide/sprint/jump, health/armor, respawn logic
    │   ├── Weapon.h/.cpp           # Weapon defs (pistol/shotgun/rifle), fire, reload, spread, recoil
    │   ├── Enemy.h/.cpp            # 4 types, AI state machine (chase/strafe/retreat/cover), LOS shooting
    │   ├── EnemyManager.h/.cpp     # Spawn waves, difficulty scaling, update/despawn, kill feed events
    │   ├── Projectile.h/.cpp       # Hitscan resolution + enemy bullets, tracer bookkeeping
    │   ├── Pickup.h/.cpp           # Health/ammo/armor drops, bob & collect logic
    │   └── WaveSystem.h/.cpp       # Wave escalation, spawn points, wave banners
    │
    ├── fx/                         # ── Visual effects ──
    │   ├── ParticleSystem.h/.cpp   # Sparks/blood/smoke/casings; instanced billboard quads, CPU physics
    │   ├── TracerRenderer.h/.cpp   # Bullet trails (player yellow / enemy red) as line primitives
    │   ├── DecalSystem.h/.cpp      # Bullet holes on walls (billboard quads with fade)
    │   └── ScreenFX.h/.cpp         # Damage flash, screen shake, hit indicators (pure state)
    │
    ├── ui/                         # ── HUD & menus (ortho pass, own shaders) ──
    │   ├── Renderer2D.h/.cpp       # Colored quads + lines in ortho space (bars, minimap, crosshair)
    │   ├── Text.h/.cpp             # stb_truetype baked atlas, text drawing (Milestone I)
    │   ├── HUD.h/.cpp              # Health/armor/ammo, combo, kill feed, minimap, damage arrows
    │   └── Menu.h/.cpp             # Main menu, pause, controls screen, game-over
    │
    └── util/                       # ── Small shared helpers ──
        ├── Math.h                  # AABB helpers, ray-tile casting, clamp/lerp, RNG
        └── Log.h/.cpp              # Simple stdout log with levels (debug builds)
```

**Dependency direction (strict):** `main → game → world/fx/ui → core → util`. Nothing in `game/` calls OpenGL directly — entities are pure state+logic, and `fx/ui/world` modules do the drawing. This is what makes the codebase testable and keeps files small.

---

## 3. Modules to build (with what each must do)

### `core/` — build first, game depends on all of them
| Module | Responsibilities | Port difficulty |
|---|---|---|
| **Window** | GLFW init, 1024×768 window, GL 3.3 core context, cursor-disabled capture, framebuffer resize | New (replaces GLUT callbacks) |
| **Input** | `keys[]`, special keys, mouse delta per frame (`glfwGetCursorPos` diff), wheel events, raw-motion flag | Port of GLUT input, easier in GLFW |
| **Time** | `dt` from `glfwGetTime`, clamp to avoid spiral-of-death, optional fixed timestep for physics | New (GLUT timer → proper loop) |
| **Shader** | Compile/link with error logging, `setMat4/setVec3/setFloat`, one shader for world, one for FX, one for 2D | New (biggest learning item) |
| **Texture** | `glTexImage2D` + mipmap upload from an RGBA byte buffer, bind units, linear/mipmap filtering | Thin port |
| **Mesh** | Interleaved pos/uv/normal VBO + index buffer, `draw()`; also a dynamic variant for particles/HUD | New |
| **Camera** | Yaw/pitch → `view` via `lookAt`, `projection` via `perspective(90°, aspect, 0.1, 100)`, eye position + head-bob offset, FOV kick when sprinting | Port of current camera math into GLM |

### `world/`
| Module | Responsibilities |
|---|---|
| **Map** | The 40×40 grid (floor/wall/crate/pillar codes), `isSolid(x,z)`, circle-vs-tile AABB collision resolve, DDA raycast for bullets and LOS. *Logic only — no GL.* |
| **MapGen** | The hand-crafted layout: 4 rooms, central arena with 8 pillars, corridors, crates, sniper perches. Keep the current layout data; can later add seeded generation. |
| **TextureGen** | Direct port of the 5 generators (brick floor, brick wall, ceiling panels, cracked stone, wood crates). Pure pixel-array math → returns buffer for `Texture`. |
| **MapRenderer** | Iterates tiles once at startup, emits one big static `Mesh` (wall quads, floor, ceiling, crates) with correct UVs per texture; draws with the world shader. Optionally simple per-face shading via normals or baked vertex light. |

### `game/`
| Module | Responsibilities |
|---|---|
| **Game** | Owns everything: state enum, `update(dt)` (player → enemies → projectiles → particles → waves → pickups), `render()`, pause handling, restart. |
| **Player** | WASD + collision, sprint multiplier, head-bob phase, jump/gravity, health/armor, damage intake (direction remembered for HUD indicators), reload state per weapon. |
| **Weapon** | Data-driven `WeaponDef {name, dmg, magSize, reserve, fireRate, spread, recoil, pellets, reloadTime}` + the 3 instances; fire → raycast request, ammo bookkeeping, viewmodel recoil timer. |
| **Enemy** | `EnemyType {Grunt, Fast, Heavy, Sniper}` with per-type stats & shape color; state machine (`CHASE/STRAFE/RETREAT/COVER`) on `stateTimer`; melee range check; shoot when LOS + cooldown. |
| **EnemyManager** | `std::vector<Enemy>`, spawn per wave, difficulty multipliers (HP/speed scale per wave), nearest-line-of-sight queries for AI, death events → pickups & kill feed. |
| **Projectile** | Player hitscan resolution (ray vs tiles, ray vs enemy AABB, nearest wins → spawn FX), enemy bullets as slow AABBs vs player; tracer spawn points. |
| **Pickup** | Type (health/ammo/armor), bob sine, radius collect, glow color; spawn on 33% enemy death. |
| **WaveSystem** | `wave` counter, enemies-per-wave = base + 2·wave, HP/speed multipliers, between-wave banner timer, spawn-point selection away from player. |

### `fx/`
| Module | Responsibilities |
|---|---|
| **ParticleSystem** | One pool; emitters for sparks/blood/smoke/shell-casings/enemy-flash; gravity, floor bounce, lifetime fade; rendered as instanced camera-facing quads. |
| **TracerRenderer** | Short-lived line segments (player yellow, enemy red) with fade. |
| **DecalSystem** | Ring buffer of bullet-hole quads oriented to the hit surface. |
| **ScreenFX** | Damage flash intensity decay, screen shake offset/decay, per-direction hit indicator angles — pure state the HUD reads. |

### `ui/`
| Module | Responsibilities |
|---|---|
| **Renderer2D** | Ortho projection, colored-quad + line batching for bars, minimap tiles, crosshair, damage arrows. |
| **Text** | Bake one font atlas with stb_truetype at startup; `drawText(str, x, y, scale, color)`. Replaces GLUT bitmap fonts. |
| **HUD** | Health/armor/ammo bars, crosshair, kill feed list, combo counter, minimap (top-right, map tiles + entity dots), damage flash & shake application. |
| **Menu** | Main menu / pause / controls / game-over screens driven by `Input`; selected-item navigation. |

### `util/`
| Module | Responsibilities |
|---|---|
| **Math.h** | Header-only: AABB struct + overlap, segment-tile DDA, clamp/lerp/damp, seeded RNG. Most of this is lifted from the old file. |
| **Log** | Timestamped level-logging; compiled out in release. |

---

## 4. Build system

`CMakeLists.txt` (root) sketch:

```cmake
cmake_minimum_required(VERSION 3.20)
project(fps_game_v2 CXX C)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS src/*.cpp)

add_executable(fps-game-v2 ${GAME_SOURCES} external/glad/src/glad.c)
target_include_directories(fps-game-v2 PRIVATE src external/glad/include external/stb)

find_package(glfw3 REQUIRED)   # MSYS2: pacman -S mingw-w64-x86_64-glfw
find_package(glm REQUIRED)     # MSYS2: pacman -S mingw-w64-x86_64-glm

target_link_libraries(fps-game-v2 PRIVATE glfw opengl32)
if(WIN32)
  set_target_properties(fps-game-v2 PROPERTIES WIN32_EXECUTABLE ON)  # no console
endif()
```

Build & run:
```bash
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build -j
./build/fps-game-v2.exe
```

---

## 5. Definition of done (per milestone)

| Milestone | You can… |
|---|---|
| **A** | Open a window and see a shaded triangle |
| **B** | Fly around with mouse-look |
| **C** | Walk through the textured 4-room map |
| **D** | Sprint, jump, collide with walls/crates |
| **E** | Shoot 3 weapons with tracers and wall impacts |
| **F** | 4 enemy types hunt, strafe, and shoot back |
| **G** | Survive escalating waves and grab pickups |
| **H** | See particles, decals, shake, damage flashes |
| **I** | Full HUD + menus with real text |
| **J** | Hear gunfire and hits *(optional)* |
| **K** | One-command build + fresh README v2 |

---

## 6. What stays, what changes from the old code

**Port nearly as-is (pure logic, no GL calls):**
- Tile map data & AABB collision resolution
- LOS raycast / DDA bullet casting
- Enemy AI state machine & per-type tuning values
- Wave scaling math, pickup drop logic
- All 5 procedural texture generators
- Weapon stat table, spread/recoil numbers

**Rewrite completely:**
- Everything touching `glBegin/glEnd`, `gluOrtho2D`, GLUT callbacks → shaders + VAO + GLFW loop
- Input handling → GLFW polling with mouse delta
- Text rendering → stb_truetype atlas
- The giant `main.cpp` → `Game` orchestrator + modules above

---

## 7. Suggested first work session

1. `mkdir -p projects/fps-game-v2/{src/{core,world,game,fx,ui,util},external,assets/fonts}`
2. Drop in `CMakeLists.txt`, `external/glad`, `.gitignore`
3. Write minimal `main.cpp` + `Window` + `Input` + `Time` → clear-color loop compiles & runs
4. Add GLAD + a hardcoded red triangle shader → **Milestone A done, commit**
5. Then proceed to `Camera` (Milestone B) — the rewrite snowballs from there.
