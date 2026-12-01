# FPS Shooter — Complete Technical Reference, OpenGL Architecture & Study Guide

> **Document Purpose**: This document serves both as the **master technical source for writing a formal Project Report Book** and as a **Computer Graphics & Game Engine Study Guide** (covering OpenGL 3.3 Core Profile, GLSL shaders, 3D math, collision/raycasting algorithms, AI pathfinding, procedural generation, and systems architecture).

---

## Table of Contents

1. [Executive Summary & Project Objectives](#1-executive-summary--project-objectives)
2. [Technology Stack & Zero-Dependency Build System](#2-technology-stack--zero-dependency-build-system)
3. [Complete Repository & Folder Structure](#3-complete-repository--folder-structure)
4. [High-Level Engine Architecture & Game Loop](#4-high-level-engine-architecture--game-loop)
5. [OpenGL 3.3 Core Graphics Method & Rendering Pipeline](#5-opengl-33-core-graphics-method--rendering-pipeline)
   - 5.1 [Context Initialization & Hardware State](#51-context-initialization--hardware-state)
   - 5.2 [Vertex Memory Layout, VAO, VBO & EBO](#52-vertex-memory-layout-vao-vbo--ebo)
   - 5.3 [Static Batching vs. Dynamic Buffer Orphaning](#53-static-batching-vs-dynamic-buffer-orphaning)
   - 5.4 [Coordinate Spaces & Camera Transformation Matrices](#54-coordinate-spaces--camera-transformation-matrices)
   - 5.5 [GLSL Lighting Model: Blinn/Phong, 24 Point Lights, Baked AO & Fog](#55-glsl-lighting-model-blinnphong-24-point-lights-baked-ao--fog)
   - 5.6 [Multi-Pass Frame Rendering Order (7 Stages)](#56-multi-pass-frame-rendering-order-7-stages)
   - 5.7 [Viewmodel Depth-Clear & Separate FOV Technique](#57-viewmodel-depth-clear--separate-fov-technique)
6. [Subsystem Deep Dives (How Every System Works)](#6-subsystem-deep-dives-how-every-system-works)
   - 6.1 [Procedural Texture Synthesis (`TextureGen`)](#61-procedural-texture-synthesis-texturegen)
   - 6.2 [Multi-Layer World Grid, Ramps & Carved BSP Map Generation (`Map` & `MapGen`)](#62-multi-layer-world-grid-ramps--carved-bsp-map-generation-map--mapgen)
   - 6.3 [Physics, Swept Circle-AABB/Cylinder Collision & Ramp Adhesion](#63-physics-swept-circle-aabbcylinder-collision--ramp-adhesion)
   - 6.4 [3D Amanatides & Woo DDA Grid Raycasting & Hitscan Ballistics](#64-3d-amanatides--woo-dda-grid-raycasting--hitscan-ballistics)
   - 6.5 [Articulated 3-Part Weapon Viewmodels & 4-Phase Reload Animation](#65-articulated-3-part-weapon-viewmodels--4-phase-reload-animation)
   - 6.6 [Autonomous Bot AI & Elevation-Aware Reverse BFS Pathfinding](#66-autonomous-bot-ai--elevation-aware-reverse-bfs-pathfinding)
   - 6.7 [Visual FX: Billboards, Surface-Tangent Decals, Tracers & ScreenFX](#67-visual-fx-billboards-surface-tangent-decals-tracers--screenfx)
   - 6.8 [2D Orthographic UI Batcher & TrueType Font Atlas (`Renderer2D` & `Text`)](#68-2d-orthographic-ui-batcher--truetype-font-atlas-renderer2d--text)
   - 6.9 [12-Voice Procedural PCM Audio Synthesizer (`Audio`)](#69-12-voice-procedural-pcm-audio-synthesizer-audio)
   - 6.10 [Time-Based High Score & Persistent Binary/Text Records (`HighScore`)](#610-time-based-high-score--persistent-records-highscore)
7. [Complexity & Performance Analysis](#7-complexity--performance-analysis)
8. [Study Notes & Viva / Exam Q&A](#8-study-notes--viva--exam-qa)

---

## 1. Executive Summary & Project Objectives

**FPS Shooter** is a standalone 3D tactical single-player first-person shooter written from scratch in **modern C++17** and **OpenGL 3.3 Core Profile** without relying on commercial game engines (such as Unity or Unreal). Every major subsystem — 3D mesh batching, GLSL shaders, procedural textures, raycasting physics, bot pathfinding, 2D UI font rendering, and real-time polyphonic audio synthesis — is implemented directly on top of OS and graphics primitives.

### Key Design Pillars
1. **Modern Programmable Graphics Pipeline**: Uses programmable Vertex and Fragment shaders (`#version 330 core`), Vertex Array Objects (`VAO`), indexed Vertex/Element Buffer Objects (`VBO`/`EBO`), `4×` MSAA hardware anti-aliasing, trilinear mipmapping, baked corner Ambient Occlusion (AO), up to 24 dynamic point lights, and per-map atmospheric sky domes.
2. **Three Distinct Multi-Lane Tactical Arenas (`48 × 48` Grid / `96m × 96m`)**:
   - **Bind**: Scorching Moroccan desert outpost with zellige mosaic courtyards, striped bazaar awnings, indoor *B-Hookah* (with `2.0m` window drop-ledge), indoor *A-Showers*, *U-Hall*, oasis fountains, curved date palms, and **two active two-way Teleporters**.
   - **Haven**: Golden-hour highland monastery featuring **three objective sites (`A`, `B`, `C`)**, an enclosed crimson *Site B Pagoda Pavilion* with upturned eaves, indoor cedar *Garage*, mossy stone *A-Sewers*, sakura cherry-blossom trees, and carved *Toro* stone lanterns.
   - **Ascent**: Mediterranean floating piazza with fan-pattern cobblestones, an Istrian-stone wellhead, a walkable **`2.0m` Elevated Mid Catwalk**, checkered-marble *Market & Pizza*, *Tree Atrium*, walled *Site B* parapet pit + *Boat House*, and *Site A Rafters*.
3. **Ethical / Halal Visual Design**: All combat bots and world props use strictly featureless, geometric, architectural, and botanical forms — **zero** eyes, nose, mouth, ears, portraits, or facial structures.
4. **Tactical Gunplay & Progression**: Three silenced weapons (*Phantom* rifle, *Spectre* SMG, *Ghost* sidearm) with crouch (`Left Ctrl`/`C`), Right-Click ADS FOV zoom, recoil/spread bloom, articulated 3-part 3D reload animations, kill rewards (`+30 HP`, `+30 Reserve Ammo`, `+$300 Credits`), an in-match Tactical Store (`[B]`), and a persistent time-based High Score & Speed Rank system (**S / A / B / C**).
5. **Zero-Dependency Portability**: Statically linked into a single `~1.83 MB` Windows executable (`fps shooting.exe`) that runs on any clean Windows PC without installing runtimes, external DLLs, or asset packs.

---

## 2. Technology Stack & Zero-Dependency Build System

| Component | Technology / Library | Role in Engine |
|---|---|---|
| **Language** | **C++17** (`-O3 -DNDEBUG -s`) | RAII resource management (`Mesh`, `Texture`), `std::unique_ptr`, `constexpr`, structured math |
| **Graphics API** | **OpenGL 3.3 Core Profile** | Hardware-accelerated 3D & 2D programmable shader rendering (fixed-function `glBegin`/`glEnd` is completely absent) |
| **Extension Loader** | **GLAD** (`external/glad/src/glad.c`) | Dynamically resolves OpenGL 3.3 function pointers at runtime from the GPU driver via `glfwGetProcAddress` |
| **Window & Input** | **GLFW 3** (`libglfw3.a`, static) | Cross-GPU OpenGL context creation, VSync, raw mouse motion capture (`GLFW_RAW_MOUSE_MOTION`), keyboard polling |
| **3D Math** | **GLM** (OpenGL Mathematics) | Header-only vector (`vec2`, `vec3`, `vec4`) and column-major matrix (`mat3`, `mat4`) algebra matching GLSL types |
| **Typography & Image** | **`stb_truetype.h` & `stb_image.h`** | Single-header TrueType glyph rasterization (`512×512` alpha font atlas) with built-in vector font fallback |
| **Audio Engine** | **Win32 Multimedia (`winmm` / `waveOut`)** | 12-voice polyphonic low-latency PCM audio playback of procedurally synthesized `22.05 kHz` 16-bit waveforms |
| **Build System** | **CMake 3.20+ & Ninja / MinGW-w64** | Automated `Release` `WIN32` GUI build via `build.bat` |

### How Zero-Dependency Static Linking Works
In `CMakeLists.txt`, the target is compiled as a native Windows GUI subsystem binary (`WIN32`, suppressing the background console window) with static runtime flags:
```cmake
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static -static-libgcc -static-libstdc++")
```
Inspecting the PE import table (`objdump -p "fps shooting.exe"`) confirms that the binary imports **only standard Windows OS DLLs** guaranteed on every Windows installation (`KERNEL32.dll`, `USER32.dll`, `GDI32.dll`, `SHELL32.dll`, `WINMM.dll`, `OPENGL32.dll`, and UCRT). Even fonts fall back automatically from `C:/Windows/Fonts/bahnschrift.ttf` → `segoeui.ttf` → `arial.ttf` → embedded `stb_easy_font`, and textures/meshes/sounds are generated procedurally in memory at startup.

---

## 3. Complete Repository & Folder Structure

The codebase is organized into **6 clean architectural layers** (`core`, `world`, `game`, `fx`, `ui`, `util`) to enforce separation of concerns:

```text
fps-opengl/
├── CMakeLists.txt              # CMake build definition (C++17, static MinGW/GLFW, WIN32 target)
├── build.bat                   # One-click Release compiler & standalone exe packager
├── run.bat                     # Quick launcher for "fps shooting.exe"
├── fps shooting.exe            # Standalone 1.83 MB zero-dependency executable
├── README.md                   # User-facing overview & controls quick-reference
├── PROJECT_REPORT.md           # Complete technical architecture & study guide (this file)
│
├── external/                   # Vendored single-file / header-only libraries
│   ├── glad/                   # OpenGL 3.3 Core loader (glad.h, khrplatform.h, glad.c)
│   └── stb/                    # stb_image.h, stb_truetype.h, stb_easy_font.h
│
└── src/
    ├── main.cpp                # WinMain / main entry point; owns Game lifecycle
    │
    ├── core/                   # Low-level OS, OpenGL, Timing, Input & Audio wrappers
    │   ├── Window.h / .cpp     # GLFW window, OpenGL 3.3 Core + 4x MSAA context, raw cursor lock
    │   ├── Input.h / .cpp      # Edge-triggered (isKeyPressed) vs. held (isKeyDown) input + mouse delta
    │   ├── Time.h / .cpp       # High-resolution delta-time (dt) & frame clamping
    │   ├── Shader.h / .cpp     # GLSL Vertex/Fragment compilation, linking & uniform setters
    │   ├── Mesh.h / .cpp       # Move-only RAII VAO/VBO/EBO wrapper + static & streaming upload
    │   ├── Texture.h / .cpp    # Move-only RAII OpenGL 2D texture + trilinear mipmap generation
    │   ├── Camera.h / .cpp     # Yaw/Pitch Euler angles, view/projection matrices, bob/recoil/shake
    │   └── Audio.h / .cpp      # 12-voice Win32 waveOut engine & procedural DSP sound synthesis
    │
    ├── util/                   # Pure mathematical & diagnostic utilities
    │   ├── Math.h              # Lerp, RNG, 3D AABB slab raycast, Ray-Sphere & Ray-Cylinder solvers
    │   └── Log.h               # Lightweight logging macros
    │
    ├── world/                  # Level data, procedural map layouts, textures & static batching
    │   ├── Map.h / .cpp        # 48x48 multi-layer grid, collision, ramp elevation, DDA raycast & BFS
    │   ├── MapGen.h / .cpp     # Carved architectural generators for Bind, Haven & Ascent
    │   ├── TextureGen.h / .cpp # 17 procedural 256x256 RGBA textures (brick, zellige, marble, wood...)
    │   └── MapRenderer.h / .cpp# Multi-material static mesh builder, sky dome, 24 point lights & props
    │
    ├── game/                   # Core gameplay entities, rules, weapons, AI & persistence
    │   ├── Game.h / .cpp       # Master state machine, embedded GLSL shaders, hitscan & match loop
    │   ├── Player.h / .cpp     # FPS movement, crouch, ADS, sprint, jump, shields, credits & teleporters
    │   ├── Weapon.h / .cpp     # Ghost/Spectre/Phantom stats, 3-part viewmodel & 4-phase reload anim
    │   ├── Enemy.h / .cpp      # Halal 4-class bot meshes, hitboxes (sphere head + AABB body) & AI FSM
    │   ├── EnemyManager.h/.cpp # Wave spawner (LOS-safe), bot separation, bot shooting & drop spawning
    │   ├── Pickup.h / .cpp     # Floating Health, Shield & Ammo world pickups
    │   └── HighScore.h / .cpp  # 3x3 (Map x Difficulty) Best Time & Speed Score system + disk save
    │
    ├── fx/                     # Real-time 3D & screen-space combat feedback effects
    │   ├── ParticleSystem.h/.cpp # Camera-facing additive billboards, gravity/bounce & burst FX
    │   ├── DecalSystem.h / .cpp  # Surface-normal-aligned bullet impact quads (depth-bias offset)
    │   ├── TracerRenderer.h/.cpp # High-speed emissive bullet streak ribbons
    │   └── ScreenFX.h / .cpp     # Trauma camera shake, hit-marker timer & directional damage chevrons
    │
    └── ui/                     # 2D HUD, Radar, Tactical Store & Menu screens
        ├── Renderer2D.h / .cpp # Batched orthographic 2D quad/line/circle/textured-quad renderer
        ├── Text.h / .cpp       # Baked TrueType glyph quad emitter & string width measurement
        ├── HUD.h / .cpp        # Crosshair, reload bar, split timer, projected bot HP bars & blueprint radar
        └── Menu.h / .cpp       # Main Menu (with map records), Buy Store, Pause & Post-Match Summary
```

---

## 4. High-Level Engine Architecture & Game Loop

```mermaid
flowchart TD
    Main["main.cpp"] --> Init["Game::init()"]
    Init --> Win["Window::init() (GLFW + GLAD + OpenGL 3.3 Core)"]
    Win --> SubInit["Init Input, Time, Audio, HighScore, Shaders, Renderer2D, Text, TextureManager, Shared Meshes"]
    SubInit --> LoadMap["Game::loadMap(MapId): MapGen -> MapRenderer::build()"]
    LoadMap --> Loop{"!Window::shouldClose()"}

    Loop -->|Each Frame| Poll["Time::update() + Input::update() + Window::pollEvents()"]
    Poll --> Update["Game::update(dt)"]
    Update --> StateCheck{"GameState?"}
    StateCheck -->|Playing| Sim["Player, Weapon, Teleporters, Hitscan, EnemyManager, Pickups, FX, Victory/Defeat Check"]
    StateCheck -->|MainMenu / BuyMenu / Paused / GameOver| MenuUpd["Menu::update() (Map/Diff/Store Input)"]
    Sim --> Render["Game::render()"]
    MenuUpd --> Render
    Render --> Swap["Window::swapBuffers()"]
    Swap --> Loop
```

### Critical Initialization Ordering Lesson
In OpenGL, **no `gl*` function may be called before an OpenGL context is current and `gladLoadGLLoader` has succeeded** — otherwise calling a null function pointer triggers an immediate `0xC0000005` Access Violation. Therefore, all C++ constructors (`Game`, `Player`, `Mesh`, `Renderer2D`) are pure CPU initializers, and all GPU resource uploads occur strictly inside `Game::init()` *after* `mWindow.init()`.

### Frame Delta-Time (`dt`) Clamping
`Time::update()` computes the elapsed frame duration $dt = t_{\text{now}} - t_{\text{prev}}$ and clamps spikes (e.g., if the user drags the window title bar) so physics integration $\mathbf{p}_{t+1} = \mathbf{p}_t + \mathbf{v}\,dt$ never tunnels through walls.

---

## 5. OpenGL 3.3 Core Graphics Method & Rendering Pipeline

### 5.1 Context Initialization & Hardware State
Configured in `src/core/Window.cpp`:
- **Profile**: OpenGL `3.3` (`GLFW_OPENGL_CORE_PROFILE`) — deprecates legacy fixed-function matrices (`glMatrixMode`) in favor of explicit shader uniforms and VAOs.
- **Anti-Aliasing**: `glfwWindowHint(GLFW_SAMPLES, 4)` + `glEnable(GL_MULTISAMPLE)` enables hardware `4×` Multisample Anti-Aliasing (MSAA) on polygon edges.
- **Hidden Surface Removal**:
  - `glEnable(GL_DEPTH_TEST)` with `glDepthFunc(GL_LESS)` ensures closer fragments overwrite farther ones via the 24-bit Z-buffer.
  - `glEnable(GL_CULL_FACE)` with `glCullFace(GL_BACK)` discards back-facing triangles (whose screen-space vertices wind clockwise), cutting fragment shader work on closed solids nearly in half.

---

### 5.2 Vertex Memory Layout, VAO, VBO & EBO
Every 3D and 2D mesh in the engine shares a single unified `48-byte` interleaved `Vertex` struct (`src/core/Mesh.h`):

```cpp
struct Vertex {
    glm::vec3 position; // 12 bytes (offset  0) -> layout(location = 0)
    glm::vec3 normal;   // 12 bytes (offset 12) -> layout(location = 1)
    glm::vec2 texCoord; //  8 bytes (offset 24) -> layout(location = 2)
    glm::vec4 color;    // 16 bytes (offset 32) -> layout(location = 3)
};                      // Total stride = 48 bytes
```

| Attribute Location | GLSL Input | Components | Byte Offset | Purpose in Engine |
|---|---|---|---|---|
| `location = 0` | `vec3 aPos` | `3 × float` | `0` | Local or world-space 3D vertex coordinate |
| `location = 1` | `vec3 aNormal` | `3 × float` | `12` | Surface unit normal for diffuse & specular lighting |
| `location = 2` | `vec2 aTexCoord` | `2 × float` | `24` | UV texture coordinates (`GL_REPEAT` tiled on walls/floors) |
| `location = 3` | `vec4 aColor` | `4 × float` | `32` | Per-vertex tint **and** baked Ambient Occlusion factor (in world floors/walls) |

**Why Indexed Drawing (`EBO` / `GL_ELEMENT_ARRAY_BUFFER`)?**
A rectangular quad has 2 triangles (`6` indices: `0, 1, 2, 2, 3, 0`), sharing `4` unique vertices instead of duplicating `6` vertices. Indexed drawing via `glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0)` saves **33% vertex memory and vertex-shader executions** on all grid quads and cubes.

**Move-Only RAII Ownership**:
`Mesh` and `Texture` delete their copy constructors (`Mesh(const Mesh&) = delete`) and implement move semantics (`Mesh(Mesh&&) noexcept`), ensuring `glDeleteVertexArrays` / `glDeleteBuffers` / `glDeleteTextures` are called exactly once when an object goes out of scope, preventing GPU memory leaks and double-free bugs.

---

### 5.3 Static Batching vs. Dynamic Buffer Orphaning
`Mesh` supports two distinct GPU upload strategies depending on how often geometry changes:

1. **Static World Batching (`GL_STATIC_DRAW`)**:
   - When `MapRenderer::build()` constructs a `48 × 48` map, it does **not** draw 2,304 tiles one by one (which would cause thousands of CPU-bound draw calls).
   - Instead, it merges all geometry sharing the same material into static CPU arrays and uploads them **once** per map load into `mFloorMeshes[0..2]`, `mWallMeshes[0..1]`, `mCeilingMesh`, `mCanopyMesh`, `mRadianiteMesh`, `mMetalBoxMesh`, `mWoodCrateMesh`, and `mPropsMesh`.
   - Result: **An entire `96m × 96m` tactical map renders in ~12 `glDrawElements` calls per frame!**

2. **Dynamic Streaming with Buffer Orphaning (`GL_STREAM_DRAW`)**:
   - Particles, bullet tracers, decals, and the 2D HUD change every single frame.
   - Calling `glGenBuffers`/`glDeleteBuffers` every frame stalls the GPU pipeline. Instead, `Mesh::uploadDynamic()` keeps persistent `VAO`/`VBO`/`EBO` handles and **orphans** the previous backing store before writing:
     ```cpp
     glBufferData(GL_ARRAY_BUFFER, capacityBytes, nullptr, GL_STREAM_DRAW); // Orphan old buffer
     glBufferSubData(GL_ARRAY_BUFFER, 0, activeBytes, vertices.data());    // Write new frame data
     ```
   - Passing `nullptr` tells the OpenGL driver it can keep rendering the previous frame from the old memory block while giving the CPU a fresh memory block immediately — **eliminating CPU-GPU synchronization stalls**.

---

### 5.4 Coordinate Spaces & Camera Transformation Matrices
A vertex $\mathbf{p}_{\text{local}}$ is transformed to clip space in the vertex shader (`kWorldVert` / `kEntityVert`) via column-major matrix multiplication:

$$\mathbf{p}_{\text{clip}} = \mathbf{P} \cdot \mathbf{V} \cdot \mathbf{M} \cdot \begin{bmatrix} \mathbf{p}_{\text{local}} \\ 1 \end{bmatrix}$$

1. **Model Matrix ($\mathbf{M}$)**: Translates, rotates, and scales local object geometry into World Space ($\mathbf{p}_{\text{world}} = \mathbf{M}\,\mathbf{p}_{\text{local}}$). For pre-batched world meshes, $\mathbf{M} = \mathbf{I}_4$ (identity).
2. **Euler FPS Camera & View Matrix ($\mathbf{V}$, `src/core/Camera.cpp`)**:
   From yaw $\psi$ and clamped pitch $\theta \in [-89^\circ, +89^\circ]$ (clamped to prevent Gimbal flip at the poles), including weapon recoil offsets $(\Delta\psi_{\text{recoil}}, \Delta\theta_{\text{recoil}})$:

   $$\mathbf{f} = \text{normalize}\!\begin{bmatrix} \cos\psi \cos\theta \\ \sin\theta \\ \sin\psi \cos\theta \end{bmatrix}, \quad \mathbf{r} = \text{normalize}(\mathbf{f} \times \mathbf{u}_{\text{world}}), \quad \mathbf{u} = \text{normalize}(\mathbf{r} \times \mathbf{f})$$

   Eye position incorporates sinusoidal walk head-bob and trauma screen-shake along $\mathbf{r}$ and $\mathbf{u}_{\text{world}}$, feeding `glm::lookAt(eye, eye + mFront, mUp)`.
3. **Perspective Projection Matrix ($\mathbf{P}$)**:
   `glm::perspective(glm::radians(mFOV), aspect, 0.1f, 300.0f)` dynamically interpolates vertical FOV between:
   - `90°` (Standard hip-fire)
   - `95°` (Sprinting speed sense)
   - `72°` (Right-Click Aim-Down-Sights zoom)

---

### 5.5 GLSL Lighting Model: Blinn/Phong, 24 Point Lights, Baked AO & Fog
Implemented in `kWorldFrag` (`src/game/Game.cpp`), every world fragment computes four lighting layers plus atmospheric depth cues:

1. **Directional Sun Diffuse & Specular**:
   $$I_{\text{diff}} = \max(\mathbf{n} \cdot \mathbf{l}_{\text{sun}},\, 0), \qquad \mathbf{s} = \mathbf{c}_{\text{sun}} \cdot 0.18 \cdot \max(\mathbf{v} \cdot \text{reflect}(-\mathbf{l}_{\text{sun}}, \mathbf{n}),\, 0)^{16}$$

2. **Up to 24 Dynamic Point Lights** (Lanterns, Radianite Crates, Oasis Fountains, Teleporters, Indoor Ceiling Fixtures) with quadratic distance attenuation and half-Lambert wrap (`0.7 * dot + 0.3`) for soft fill:
   $$\text{atten}_i = \left(1 - \frac{d_i}{R_i}\right)^2, \qquad \mathbf{L}_{\text{point}} = \sum_{i=0}^{N-1} \mathbf{c}_i \cdot \text{atten}_i \cdot \left(0.7\max\!\left(\mathbf{n}\cdot\frac{\mathbf{p}_i - \mathbf{p}}{d_i}, 0\right) + 0.3\right) \cdot 0.85$$

3. **Baked Per-Vertex Ambient Occlusion (AO)**:
   During `MapRenderer::build()`, each floor corner $(c_x, c_z)$ counts how many of its 4 touching grid cells are solid ($k \in \{0,1,2,3,4\}$) and stores $ao = 1.0 - 0.11k$ in `vColor.rgb` (and `0.72` at the base of walls). Hardware barycentric interpolation smoothly darkens wall bases and tight corners at **zero runtime GPU cost**!

4. **Linear-Clamped Per-Map Atmospheric Distance Fog**:
   $$f_{\text{fog}} = \text{clamp}\!\left(\frac{\|\mathbf{p}_{\text{eye}} - \mathbf{p}_{\text{frag}}\| - d_{\text{start}}}{d_{\text{span}}},\; 0.0,\; 0.66\right), \qquad \mathbf{C}_{\text{out}} = \text{mix}(\mathbf{C}_{\text{lit}},\, \mathbf{C}_{\text{fog}},\, f_{\text{fog}})$$

---

### 5.6 Multi-Pass Frame Rendering Order (7 Stages)
Order of draw passes in `Game::render()` is critical for correct depth testing and alpha blending:

```mermaid
sequenceDiagram
    participant CPU as Game::render()
    participant World as mWorldShader (3D World)
    participant Ent as mEntityShader (Entities/FX)
    participant UI as mRenderer2D (2D Ortho)
    participant FBO as Framebuffer (Color + Depth)

    CPU->>FBO: glClear(COLOR | DEPTH) with Map Fog Color
    CPU->>World: Pass 1: Sky Dome & Horizon Ring (glDepthMask(FALSE), Cull OFF, Centered on Eye)
    CPU->>World: Pass 2: Opaque Static Map Batches (3 Floors, 2 Walls, Ceilings, Canopies, Crates, Props)
    CPU->>World: Pass 3: Alpha-Blended Site A/B/C Ground Decals & Bullet Impact Decals
    CPU->>Ent: Pass 4: Opaque 3D Entities (Halal Combat Bots + Rotating Pickups)
    CPU->>Ent: Pass 5: Additive Emissive FX (Tracers & Billboards: GL_ONE blend, glDepthMask(FALSE))
    CPU->>Ent: Pass 6: First-Person 3-Part Weapon Viewmodel (glClear(DEPTH), 65 deg FOV)
    CPU->>UI: Pass 7: 2D Orthographic HUD / Radar / Menus (Depth OFF, Batched Flush)
```

---

### 5.7 Viewmodel Depth-Clear & Separate FOV Technique
A classic problem in 3D FPS games is **weapon wall-clipping**: if you walk right up to a wall, the gun barrel extends `0.5m` in front of the camera and pokes *inside* the wall polygon, disappearing!
In `Weapon::renderViewmodel()` (`src/game/Weapon.cpp`), we solve this using two industry-standard tricks:
1. **`glClear(GL_DEPTH_BUFFER_BIT)`** right after the 3D world and particles finish drawing: this wipes only the Z-buffer while keeping all rendered color pixels intact, so the weapon depth-tests properly against *itself* (receiver occludes magazine/slide properly) while **never clipping into world walls**.
2. **Locked `65°` Viewmodel Perspective + Identity View Matrix**: While the world camera FOV dynamically zooms between `72°` and `95°`, the weapon uses its own dedicated `glm::perspective(radians(65.0f), aspect, 0.01f, 10.0f)` in camera space (`view = I`), preventing fish-eye distortion of the gun model during sprint FOV changes and allowing `0.01m` near-plane inspection during reloads.

---

## 6. Subsystem Deep Dives (How Every System Works)

### 6.1 Procedural Texture Synthesis (`TextureGen`)
Instead of shipping megabytes of external `.png`/`.jpg` files, `src/world/TextureGen.cpp` synthesizes **17 seamless `256 × 256` RGBA8 textures** in CPU memory at startup and uploads them with `glGenerateMipmap(GL_TEXTURE_2D)` (`GL_LINEAR_MIPMAP_LINEAR` trilinear filtering eliminates distant moiré shimmering):
- **Deterministic Spatial Hashing (`hash2D`)**: Computes fast integer bit-mixing per `(x, y)` pixel and per brick/stone cell so mortar joints, bevel highlights, moss crevices, wood grain (`sin` domain-warped waves), Moroccan 8-point *zellige* geometric star medallions ($\min(\max(|x|,|y|), \frac{|x|+|y|}{\sqrt{2}})$), and arched *sampietrini* cobblestone fans are crisp and reproducible.

---

### 6.2 Multi-Layer World Grid, Ramps & Carved BSP Map Generation (`Map` & `MapGen`)
Each map is a `48 × 48` grid (`TILE_SIZE = 2.0m` → `96m × 96m` arena) backed by **four parallel per-cell layers** in `src/world/Map.h`:
1. `mTiles` (`TileType`): Structural or prop content (`Wall`, `Platform`, `RampNorth/South/East/West`, `HalfWall`, `Archway`, `Pillar`, `RadianiteBox`, `MetalBox`, `StepBox`, `Teleporter`, `Fountain`, `Tree`, `PalmTree`, `LampPost`, `Barrel`, `Planter`, `SiteA/B/C`).
2. `mFloorZones` (`FloorZone::Primary / Secondary / Interior`): Selects among the map's 3 floor textures per cell.
3. `mWallStyles` (`WallStyle::Primary / Accent`): Selects between primary masonry and accent stucco/stone per wall cell.
4. `mCeilings` (`CeilingType::None / IndoorVault / MarketCanopy / PagodaRoof`): Independent overhead layer! Separating ceilings from `TileType` allows crates, pillars, ramps, and site decals to sit inside enclosed rooms (`Hookah`, `Showers`, `Garage`, `Site B Pagoda`, `Market`, `Boat House`) without punching holes in the ceiling above them.

**Solid-First Carved Level Design (`MapGen.cpp`)**:
Rather than placing hollow boxes in an empty square, `MapGen` fills all `2,304` cells with solid `Wall` mass (`fillSolidBase`) and carves interconnected rooms, chokes, courtyards, and flanking corridors (`carveRoom`), guaranteeing zero empty outer "dead space" and authentic multi-lane tactical sightlines.

---

### 6.3 Physics, Swept Circle-AABB/Cylinder Collision & Ramp Adhesion
Implemented in `Map::resolveCollision()` and `Player::update()`:
- **2D Circle-vs-Shape Horizontal Sliding**: The player and bots are modeled in XZ as circles of radius $r = 0.35\text{m}$. Movement $\Delta\mathbf{p} = (\Delta x, \Delta z)$ is resolved **separately per axis** (first test $x + \Delta x$, then test $z + \Delta z$). Separate-axis resolution gives **automatic smooth wall-sliding** when running diagonally into walls or cylindrical props (`Tree`, `LampPost`, `Barrel`).
- **Continuous Ramp Slope Sampling**: Inside a `Ramp` cell $(g_x, g_z)$ with normalized local coordinates $(u, v) \in [0,1]^2$, surface elevation interpolates linearly from $0\text{m}$ to $2.0\text{m}$ (e.g., $h_{\text{RampNorth}}(u,v) = (1 - v)\cdot 2.0\text{m}$). Entities entering from the low end ($y + 0.55\text{m} \ge h_{\text{ramp}}$) glide smoothly up onto `2.0m` `Platform`s, while entities on the ground ($y = 0$) colliding with the `2.0m` side/back cliff of a ramp are blocked cleanly.
- **Downhill Ramp Adhesion**: When grounded on the previous frame and walking downhill on a ramp without jumping, `Player::update()` snaps $y$ to `supportY` so the player walks smoothly down stairs/ramps instead of micro-falling every frame.

---

### 6.4 3D Amanatides & Woo DDA Grid Raycasting & Hitscan Ballistics
Weapon firing uses instantaneous **3D hitscan raycasting** (`Game::handlePlayerShooting()`):
1. **Spread Perturbation**: Starting from camera eye $\mathbf{o}$ and forward vector $\mathbf{d}$, dynamic spread scales up when moving (`2.4×`), scales down when crouching (`0.55×`), and tightens during Right-Click ADS (`0.45×`).
2. **World Occlusion Distance via 3D DDA (`Map::raycast`)**:
   Instead of testing all `2,304` tiles ($O(W \cdot H)$), `Map::raycast` steps across the `48 × 48` grid along the ray using the **Amanatides & Woo Digital Differential Analyzer (DDA)** algorithm in $O(W + H)$ steps (`tMaxX`, `tMaxZ`, `invDx`, `invDz`), testing only cells the ray actually pierces:
   - Exact **Slab Method** (`Math::AABB::raycast`) for `Wall`, `Platform`, `HalfWall`, `Crate`, `Pillar`, `Planter`, `Fountain`, and overhead `Archway` lintels (`y = 2.85m..4.2m`).
   - Exact **Ray-Plane + AABB Wedge** (`rayRampWedgeIntersect`) for sloped `Ramp`s.
   - Exact **Quadratic Ray-Cylinder + Cap** (`Math::rayCylinderIntersect`) for round `Tree`, `PalmTree`, `LampPost`, and `Barrel` trunks.
   - Analytical plane hits for `y = 0` ground and `y = 4.2m` `IndoorVault` ceilings.
3. **Entity Hitbox Priority (`Enemy::checkHit`)**:
   Tests only bots closer than `worldDist` — checking the **head sphere** ($r = 0.23\text{m}$ at $y + 1.62\text{m}$) first for `3×–3.6×` headshot damage (`140` with Phantom, `105` with Ghost!), then the **torso AABB** (`0.7m × 1.45m × 0.7m`).

---

### 6.5 Articulated 3-Part Weapon Viewmodels & 4-Phase Reload Animation
In `src/game/Weapon.cpp`, each weapon (`Phantom`, `Spectre`, `Ghost`) is split into **three independent `Mesh` objects**:
1. `mBodyMesh`: Receiver, grip, stock, holographic/iron sights, and suppressor barrel.
2. `mMagMesh`: Detachable box/pistol magazine.
3. `mSlideMesh`: Reciprocating pistol slide (`Ghost`) or side charging handle & ejection bolt (`Spectre`, `Phantom`).

**Hierarchical Matrix Composition**:
$$\mathbf{M}_{\text{body}} = \mathbf{T}(\mathbf{p}_{\text{base}}) \cdot \mathbf{R}_x(\theta_p) \cdot \mathbf{R}_y(\theta_y) \cdot \mathbf{R}_z(\theta_r)$$
$$\mathbf{M}_{\text{mag}} = \mathbf{M}_{\text{body}} \cdot \mathbf{T}(\mathbf{p}_{\text{mag}}) \cdot \mathbf{R}_z(\phi_{\text{mag}}), \qquad \mathbf{M}_{\text{slide}} = \mathbf{M}_{\text{body}} \cdot \mathbf{T}(0,\, 0,\, z_{\text{slide}})$$

Because $\mathbf{M}_{\text{mag}}$ and $\mathbf{M}_{\text{slide}}$ multiply onto $\mathbf{M}_{\text{body}}$, tilting the rifle inward (`bodyRoll = +27°`, `bodyPitch = +13°`) automatically carries the magazine well and bolt along with the receiver! Smooth Hermite interpolation $S(x) = x^2(3 - 2x)$ drives 4 reload phases (`[0..16%]` inspect tilt → `[18..44%]` mag release + physical dropped-mag particle + `ReloadMagOut` SFX → `[47..70%]` fresh mag insert + upward seat-slap impulse + `ReloadMagIn` SFX → `[76..91%]` slide/bolt rack + `ReloadBolt` SFX → return to ready). Every live shot also kicks `slideBackZ` rearward via `mMuzzleFlash * 0.055f`.

---

### 6.6 Autonomous Bot AI & Elevation-Aware Reverse BFS Pathfinding
Implemented across `Enemy.cpp`, `EnemyManager.cpp`, and `Map.cpp`:
- **4 Bot Archetypes**: `Scout` (fast close-range), `Enforcer` (balanced medium-range + light shield), `Sentinel` (heavy `50` shield anchor), and `Sniper` (long-range `24m` precision).
- **Finite State Machine (FSM)**:

```mermaid
stateDiagram-v2
    [*] --> Patrol
    Patrol --> Chase : Timer / Player Detected
    Chase --> Strafe : Has LOS & Within Preferred Range
    Strafe --> Chase : Player Breaks LOS or Moves Far
    Chase --> Cover : Has LOS & HP < 35%
    Strafe --> Cover : Has LOS & HP < 35%
    Cover --> Chase : Breaks LOS / Repositions
    Chase --> Dead : HP == 0
    Strafe --> Dead : HP == 0
    Cover --> Dead : HP == 0
```

- **8-Way Elevation-Aware Reverse BFS (`Map::findNextStep`)**:
  When a bot does not have direct Line-of-Sight (`!map.hasLineOfSight`), it runs a stack-allocated (`std::array<int16_t, 2304>`, zero heap allocations!) **Reverse Breadth-First Search** starting from the player's cell `(tx, tz)` outward to the bot's cell `(sx, sz)`.
  - **Corner-Cutting Prevention**: Diagonal moves (`dx != 0 && dz != 0`) are permitted only if *both* cardinal neighbors `(cx + dx, cz)` and `(cx, cz + dz)` are clear, preventing bots from snagging on doorway corners.
  - **Directional Ramp & Platform Rules (`canBotStepSymmetric`)**: Ground cells connect only to the **low (`0m`) entrance** of a `Ramp`, and `2.0m` `Platform` cells connect only to the **high (`2m`) exit** of a `Ramp`. As a result, bots never walk into `2.0m` cliff walls — they naturally walk to the foot of a staircase/ramp, ascend onto towers or the Mid Catwalk, and descend ramps to chase the player!

---

### 6.7 Visual FX: Billboards, Surface-Tangent Decals, Tracers & ScreenFX
- **Spherical Camera-Facing Billboards (`ParticleSystem.cpp`)**: Each particle constructs an orthonormal camera-facing quad basis $\mathbf{t}_{\text{cam}} = \text{normalize}(\mathbf{p}_{\text{cam}} - \mathbf{p})$, $\mathbf{r} = \text{normalize}(\mathbf{u}_y \times \mathbf{t}_{\text{cam}})$, $\mathbf{u} = \mathbf{t}_{\text{cam}} \times \mathbf{r}$, rendered with **additive blending** (`glBlendFunc(GL_SRC_ALPHA, GL_ONE)`) and `glDepthMask(GL_FALSE)` for glowing sparks, elimination bursts, shell casings, and dropped magazines.
- **Z-Fighting-Free Bullet Decals (`DecalSystem.cpp`)**: Computes a tangent frame $(\mathbf{r}, \mathbf{u})$ perpendicular to the hit surface normal $\mathbf{n}$ and offsets the quad center by $+\mathbf{n} \cdot 0.005\text{m}$ so bullet holes lie flush on angled ramps, pillars, floors, and walls without depth-buffer flickering.
- **Directional Damage Chevrons (`HUD.cpp` & `ScreenFX.cpp`)**: Projects the world-space vector toward the attacker onto the player's horizontal $(\mathbf{r}_{xz}, \mathbf{f}_{xz})$ basis via 2D dot products to point red arc chevrons around the crosshair toward off-screen attackers.

---

### 6.8 2D Orthographic UI Batcher & TrueType Font Atlas (`Renderer2D` & `Text`)
- **`Renderer2D`**: Projects pixel coordinates $(0..W,\, 0..H)$ with top-left origin `(0, 0)` using `glm::ortho(0, W, H, 0, -1, 1)` with `GL_DEPTH_TEST` disabled. Consecutive untextured shapes (`drawRect`, `drawLine`, `drawCircle`) accumulate into a single vertex array and flush in **one** GPU draw call whenever the bound texture changes.
- **`Text`**: Uses `stbtt_BakeFontBitmap` to bake ASCII `32..127` from system TrueType fonts (`bahnschrift.ttf` / `segoeui.ttf`) into a `512 × 512` alpha texture, converting single-channel alpha into `[255, 255, 255, alpha]` RGBA so arbitrary text colors can be tinted via vertex color multiplication.

---

### 6.9 12-Voice Procedural PCM Audio Synthesizer (`Audio`)
`src/core/Audio.cpp` synthesizes **13 distinct 16-bit mono `22,050 Hz` PCM clips** mathematically at startup and plays them over a pool of **12 concurrent `HWAVEOUT` voices** (allowing overlapping rapid-fire gunshots, footsteps, hit markers, and reload clicks):
- **Silenced Shots (`makeSilencedShot`)**: Exponentially decaying pitch sweep $f(t) = f_0 + (f_1 - f_0)t^{0.45}$ blended with one-pole low-pass filtered white noise (`lp = 0.55 * lp + 0.45 * noise`) to model suppressor gas baffle *thwip*.
- **Headshot Dink & Kill Chime (`makeToneSequence`)**: Dual inharmonic partials ($f$ and $1.503f$) for metallic helmet resonance, and octave-paired rising tones for kill confirmation.
- **3-Stage Mechanical Reloads (`makeMechClick`) & Victory Record Fanfare**: Split-transient clicks (`ReloadMagOut`, `ReloadMagIn`, `ReloadBolt`) and a 4-note major arpeggio (`523, 659, 784, 1046 Hz`) on setting a new Best Time / High Score.

---

### 6.10 Time-Based High Score & Persistent Records (`HighScore`)
`src/game/HighScore.cpp` maintains a `3 × 3` matrix of `ScoreRecord`s indexed by `(MapId, Difficulty)` plus `mOverallHighScore`:
- **Speed Score Formula** (awarded only on full `25/25` Victory so quick defeats cannot corrupt `bestTimeSec`):
  $$\text{TimeScore} = \text{round}\!\left(\frac{300000}{\max(15.0,\, T_{\text{sec}})} \times M_{\text{diff}}\right), \qquad \text{TotalScore} = \text{TimeScore} + 75 \times K_{\text{headshot}}$$
  where $M_{\text{diff}} \in \{0.85\text{ (Easy)},\; 1.00\text{ (Medium)},\; 1.35\text{ (Hard)}\}$.
- **Speed Ranks**: **S** ($T < 65\text{s}$), **A** ($T < 95\text{s}$), **B** ($T < 135\text{s}$), **C** ($T \ge 135\text{s}$).
- **Resilient Persistence**: Resolves `fps_highscore.dat` next to `fps shooting.exe` via Win32 `GetModuleFileNameA`, automatically falling back to `%LOCALAPPDATA%\FPSShooter\fps_highscore.dat` if launched from a write-protected directory.

---

## 7. Complexity & Performance Analysis

| Operation | Naive Approach | Engine Implementation | Time Complexity |
|---|---|---|---|
| **3D World Rendering** | Draw each tile separately (`2,304` draw calls) | Pre-batched static VAOs per material (`MapRenderer::build`) | **$O(1)$ draw calls/frame** (`~12` calls) |
| **Hitscan & LOS Raycast** | Test ray against every tile in grid | 3D Amanatides & Woo Grid DDA (`Map::raycast`) | **$O(W + H)$** (`≤ 104` grid steps) |
| **Bot Pathfinding** | Heap-allocated A* with `std::priority_queue` | Stack-allocated `std::array` Reverse 8-way BFS (`Map::findNextStep`, throttled to `0.35s`/bot) | **$O(W \cdot H)$** (`2,304` cells, `~0.02 ms`, `0` heap allocs) |
| **Dynamic 2D HUD & Radar** | Immediate-mode quad per element | Batched `Renderer2D` + `GL_STREAM_DRAW` buffer orphaning | **`3–5` draw calls/frame** |
| **Enemy Mesh Memory** | Upload separate VBOs per bot instance | Shared static meshes (`Enemy::initSharedMeshes`) instanced via `uModel` | **`1` shared mesh set** for all bots |

---

## 8. Study Notes & Viva / Exam Q&A

**Q1: Why does this project use OpenGL 3.3 Core Profile instead of legacy OpenGL (`glBegin` / `glEnd`)?**
> Legacy Immediate Mode sends vertices one by one from CPU to GPU across the PCIe bus every frame and uses fixed-function lighting. OpenGL 3.3 Core stores geometry persistently in GPU VRAM (`VBO`/`EBO`) bound via a `VAO` and executes custom GLSL Vertex and Fragment shaders in massively parallel GPU cores, allowing custom per-fragment point lighting, vertex AO, and high frame rates.

**Q2: What is the difference between a `VBO`, an `EBO`, and a `VAO`?**
> - **`VBO` (Vertex Buffer Object)**: Raw GPU memory array storing per-vertex data (`position`, `normal`, `texCoord`, `color`).
> - **`EBO` (Element Buffer Object)**: GPU array of triangle indices (`unsigned int`) allowing shared vertices to be reused across adjacent triangles.
> - **`VAO` (Vertex Array Object)**: State container that remembers the `glVertexAttribPointer` layout (strides and byte offsets) and bound `EBO`, so rendering only requires `glBindVertexArray(mVAO)` + `glDrawElements(...)`.

**Q3: Why must `glDepthMask(GL_FALSE)` be set when drawing the Sky Dome and Additive Particles?**
> - **Sky Dome**: Drawn first, centered on the camera eye. Disabling depth writes keeps all depth buffer values at `1.0` (far plane) so world buildings drawn afterward are never occluded by the sky sphere's radius.
> - **Additive Particles**: Semi-transparent sparks blend order-independently via `GL_SRC_ALPHA, GL_ONE`. If a front particle wrote to the depth buffer, particles slightly behind it would be discarded by `GL_DEPTH_TEST`, leaving rectangular hard-edged cutouts.

**Q4: How do decals avoid flickering ("Z-fighting") against walls and floors?**
> Coplanar polygons share identical floating-point depth values, causing precision-rounding flicker in the Z-buffer. `DecalSystem::addDecal()` pushes each decal quad `0.005m` outward along the surface hit normal ($\mathbf{p} + 0.005\,\mathbf{n}$), ensuring it consistently wins the depth test against the underlying wall.

**Q5: Why is normal transformation in the vertex shader written as `mat3(uModel) * aNormal` (and when would you need `transpose(inverse(mat3(uModel)))`)?**
> Normals are *directions*, not positions, so translation (`uModel`'s 4th column) must not affect them — taking the upper-left `3×3` matrix strips translation. Because all world/entity transforms in this engine use rigid rotations and uniform scales, `mat3(uModel)` preserves perpendicularity; under non-uniform scaling, the inverse-transpose matrix $(\mathbf{M}_{3\times3}^{-1})^T$ is required.

**Q6: How does the weapon reload animation move the magazine and slide smoothly along with the tilted gun body?**
> By **hierarchical matrix multiplication** (a 2-level scene graph): $\mathbf{M}_{\text{mag}} = \mathbf{M}_{\text{body}} \cdot \mathbf{T}_{\text{mag}} \cdot \mathbf{R}_{\text{mag}}$. The magazine's drop translation $(0, -0.34e^2, 0)$ is defined in the gun's *local* coordinate space and transformed into camera space by multiplying with $\mathbf{M}_{\text{body}}$.
