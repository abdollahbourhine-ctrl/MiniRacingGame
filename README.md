# Mini Racing Game — J3 · Point d'étape

![Follow camera](docs/follow-cam.png)

| Top view | Free camera |
|---|---|
| ![Top view](docs/top-view.png) | ![Free cam](docs/free-cam.png) |

> **Branches** — `main`: original grey prototype (J3). `colors`: same game with a flat-colour palette (red car, asphalt, red/white kerbs, orange cones, sky, grass). Same code, same controls.
Abdallah Bourhine · Salma Salahi · Brahim Flaiki

Playable prototype on the grey scene (no textures, no lighting yet).
OpenGL 3.3 core, C++17, GLFW + GLM (in `external/`).

## Build & run
Visual Studio: open the folder, x64-Debug (or Release), startup item `racing.exe`, F5.
Command line (Windows / Linux / macOS, needs CMake >= 3.16 and a C++17 compiler; on Linux install `libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev`):

    cmake -B build
    cmake --build build --config Release
    ./build/racing            # Windows: build\Release\racing.exe

No submodules: GLFW and GLM are vendored in `external/`, so a plain `git clone` is enough.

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

## Still to do (J4/J5)
Lighting (Phong), textures with mipmaps, fog/shadows, final models, sources & licences.
