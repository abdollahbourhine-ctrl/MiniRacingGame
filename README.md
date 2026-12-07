# Mini Racing Game

![Follow camera](docs/follow-cam.png)

| Top view | Free camera |
|---|---|
| ![Top view](docs/top-view.png) | ![Free cam](docs/free-cam.png) |

Abdallah Bourhine · Salma Salahi · Brahim Flaiki

Playable racing game with flat colours (no textures, no lighting yet).
OpenGL 3.3 core, C++17, GLFW + GLM (in `external/`).

## Build & run
Visual Studio: open the folder, x64-Debug (or Release), startup item `racing.exe`, F5.
Command line (Windows / Linux / macOS, needs CMake >= 3.16 and a C++17 compiler; on Linux install `libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev`):

    cmake -B build
    cmake --build build --config Release
    ./build/racing            # Windows: build\Release\racing.exe

No submodules: GLFW and GLM are vendored in `external/`, so a plain `git clone` is enough.

## Versions (git tags)
| Tag | Content |
|---|---|
| `J1`, `J2` | TODO (team): earlier milestones, to be added from the team's older archives |
| `J3` | Playable prototype: drivable car, collisions, laps, HUD (grey scene) |
| `J4-wip` | J3 + colour pass (`src/colors.h`), work in progress: lighting and textures still to do |
| `J5` | TODO (team): final hand-in |

Check out any version with `git checkout J3` (and `git checkout main` to come back).

## Project layout
    src/main.cpp   game: rendering, physics, collisions, laps, HUD
    src/colors.h   every colour of the game (edit this file to restyle it)
    src/gl_min.h   minimal OpenGL 3.3 loader (via GLFW)
    external/      GLFW + GLM (vendored)
    docs/          screenshots

## Controls
| Key | Action |
|---|---|
| W / Up | accelerate (Z on AZERTY) |
| S / Down | brake / reverse |
| A / Left, D / Right | steer (Q / D on AZERTY) |
| C | camera: follow → free → top view |
| R | reset / restart the race |
| Esc | pause (Esc resume, R restart, X exit) |
| Free camera | WASD + mouse, Space / Ctrl up-down, Shift x3, wheel = speed |

## What's new in J3
- Drivable car: arcade physics (bicycle model), speed-dependent steering, drag, reverse.
- Hierarchical animation: wheels roll with the speed, front wheels follow the steering.
- Smoothed third-person follow camera (+ free camera and fixed top view kept from J2).
- Collisions: track walls (distance to the centre line) and obstacles (cones, crates, gate poles).
- Race logic: 3-2-1-GO countdown, start/finish line, 5 laps with halfway checkpoint (no shortcut cheating), chronometer, best lap, finish screen, reset.
- 2D HUD drawn in the app (own bitmap font): time, lap, best lap, speed + bar.
- All movement uses delta time.

## Still to do
Lighting (Phong), textures with mipmaps, fog/shadows, shaders as files in `shaders/`, an `assets/` folder, an H-key help screen.

## Credits and sources
- GLFW 3 (zlib/libpng licence) - https://www.glfw.org
- GLM (MIT licence) - https://github.com/g-truc/glm
- OpenGL 3.3 reference - https://docs.gl
- TODO (team): add every tutorial / course / book actually used.

## AI use (declared)
The colour pass (`src/colors.h` and the edits in `src/main.cpp` that use it) and the first draft of the report were written with the help of Claude (Anthropic).
They are in their own commits so they can be reviewed or removed. TODO (team): state who wrote the rest of the code.
