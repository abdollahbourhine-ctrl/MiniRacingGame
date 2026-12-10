# Mini Racing Scene (OpenGL 3.3 Core / C++17)

Interactive 3D racing circuit diorama built with **OpenGL 3.3 Core** and **C++17** (ENSAD — Interactive Computer Graphics S5).

## Team
- Abdallah Bourhine
- Salma Salahi
- Brahim Flaiki

## Build & Run
All dependencies (`GLFW`, `GLAD`, `GLM`, `stb_image`, `Assimp`) are vendored in `external/`, so no internet access or external package manager is required.

### Visual Studio (Windows)
Open the project folder in Visual Studio, select `x64-Debug` or `x64-Release`, set startup item to `racing.exe`, and press **F5**.

### Command Line (Windows / Linux / macOS)
Requires CMake >= 3.16 and a C++17 compiler (on Linux install `libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev`).

```bash
cmake -B build
cmake --build build --config Release
./build/racing            # Windows: build\Release\racing.exe
```

## Project Layout
```
src/
  main.cpp             Window setup, input callbacks, main loop
  Scene.h/.cpp         Scene graph assembly, lighting, multi-pass rendering, interactions
  SceneNode.h/.cpp     Hierarchical scene graph nodes (parent -> child -> grandchild)
  Camera.h/.cpp        Follow, Free, Orbital, and Top cameras (delta-time movement)
  Car.h/.cpp           Arcade bicycle physics, collisions, lap logic, 3-level wheel hierarchy
  Track.h/.cpp         Oval circuit geometry, frames, obstacle colliders
  Mesh.h/.cpp          VAO/VBO/EBO meshes & procedural primitives with normals and UVs
  Model.h/.cpp         Assimp loader (.obj / .gltf) with materials and textures
  Shader.h/.cpp        GLSL loader & uniform helpers
  Texture.h/.cpp       stb_image loader with mipmaps (glGenerateMipmap) & cubemaps
  Skybox.h/.cpp        Cubemap skybox (A1)
  ShadowMap.h/.cpp     Directional depth shadow map + PCF (A8)
  PostProcessor.h/.cpp Offscreen FBO post-processing pipeline (A4)
  InstancedGrass.h/.cpp Instanced rendering of 1,800 grass tufts in 1 draw call (A6)
  HUD.h/.cpp           2D HUD overlay with bitmap font & FPS display
shaders/               External GLSL 330 core vertex & fragment shaders
assets/
  models/              Assimp OBJ/MTL models (grandstand, marshal_tower, pine_tree)
  textures/            Mipmapped diffuse/specular PNG textures & skybox cubemap faces
external/              Vendored GLFW, GLAD, GLM, stb_image, Assimp
```

## Controls (also printed in console with `H`)
| Key / Mouse | Action |
|---|---|
| `W` / `Up` | Accelerate car (`Z` on AZERTY) |
| `S` / `Down` | Brake / Reverse |
| `A` / `Left`, `D` / `Right` | Steer (`Q` / `D` on AZERTY) |
| `C` | Cycle camera: Follow -> Free -> Orbital -> Top View |
| `Free Camera` | `WASD` + Mouse look, `Space` / `Ctrl` up-down, `Shift` x3, Wheel = speed |
| `Orbital Camera` | Right-drag Mouse or Arrow keys to orbit, Wheel = zoom |
| `T` | Cycle Time of Day: Day -> Sunset -> Night |
| `L` | Toggle car headlights (SpotLights) & trackside lamps (PointLights) |
| `E` | Open / close animated start gate barrier arm |
| `Tab` or `Left Click` | Select object (highlighted via Stencil Selection Outline) |
| `F` | Toggle distance fog |
| `[` / `]` | Decrease / increase fog density |
| `O` | Toggle directional shadow mapping |
| `P` | Cycle post-processing effect: Normal -> Vignette -> Grayscale -> Edge Detection |
| `R` | Reset race & car position |
| `H` | Display full controls list in the console |
| `Esc` | Pause (`Esc` resume, `R` restart, `X` exit) |

## Implemented Requirements & Techniques
- **E1 Cohesive Scene**: Racing circuit with asphalt track, kerbs, safety barriers, start gate, lamp posts, cones, wooden crates, signs, grandstand, marshal tower, pine trees, and drivable car.
- **E2 Controllable Camera**: Follow, Free, Orbital, and Top cameras using keyboard & mouse with delta-time (`dt`) movement.
- **E3 Imported Models (Assimp)**: `grandstand.obj`, `marshal_tower.obj`, and `pine_tree.obj` loaded via Assimp.
- **E4 Textures & Mipmaps**: Diffuse and specular PNG textures loaded via `stb_image` with `glGenerateMipmap(GL_TEXTURE_2D)` and `GL_LINEAR_MIPMAP_LINEAR` filtering.
- **E5 Phong Lighting**: Directional sun/moon light, 6 trackside lamp point lights + 1 pulsing beacon, and 2 animated car headlight spotlights.
- **E6 Scene Graph (3-level animated hierarchies)**:
  - `CarChassisRoot` -> `FrontWheelSteer` -> `WheelSpinAxle` (steering + wheel spin compose).
  - `MarshalTowerRoot` -> `RadarTurretYaw` -> `RadarRotorSpin` (yaw scan + rotor spin compose).
- **E7 Interactions**: Time-of-day cycling (`T`), lights toggle (`L`), animated start gate (`E`), object selection (`Tab` / click).
- **E8 Documented Controls**: Full controls list here and printed to console via `H`.
- **Advanced Techniques**:
  - **A1 Skybox**: Cubemap drawn last with `GL_LEQUAL` and translation stripped from view matrix.
  - **A2 Fog**: Adjustable exponential-squared distance fog matched to time of day.
  - **A3 Sorted Transparency**: Semi-transparent glass panels, car cabin, and holographic sector arches sorted back-to-front by distance to camera.
  - **A4 Post-Processing**: Offscreen FBO (`GL_RGB` color + `GL_DEPTH24_STENCIL8`) with 4 switchable modes.
  - **A5 Stencil Selection Outline**: Stencil buffer mask + world-normal outline pass around selected objects.
  - **A6 Instancing**: 1,800 wind-animated grass tufts drawn in a single `glDrawElementsInstanced` call.
  - **A8 Directional Shadow Mapping**: 2048x2048 depth map with 3x3 PCF soft shadows.

## Credits & Licenses
- **GLFW 3** (zlib/libpng license) — https://www.glfw.org
- **GLAD** (MIT license) — https://glad.dav1d.de
- **GLM** (MIT license) — https://github.com/g-truc/glm
- **stb_image** (Public Domain / MIT) — https://github.com/nothings/stb
- **Assimp 5.2.5** (BSD 3-Clause license) — https://github.com/assimp/assimp
- **3D Models & Textures** (`assets/models/`, `assets/textures/`) — created for this project (CC0 / project original assets).
