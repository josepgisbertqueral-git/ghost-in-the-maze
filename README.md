# Ghost in the Maze

Interactive 3D maze game built with **C++17**, **OpenGL 3.3 Core**, **GLSL**, and **Qt** (`QOpenGLWidget`) for Computer Graphics / Interaction Design (INDI) at UPC (EPSEVG).

## Overview

The player navigates a 20×10 3D maze to collect 10 rotating coins while avoiding a pursuing ghost. The scene renders textured geometry and `.obj` 3D models via Assimp with custom vertex and fragment shaders, dynamic lighting, and interactive camera controls.

## Features

- **3D Scene & Model Loading:** Loads `.obj` models (player, ghost, coins, maze walls, and towers) with textures and normal mapping via Assimp and GLM.
- **Dynamic Lighting:** Adjustable sun elevation and color selector in day mode, automatic or manual night mode, player flashlight, ghost spotlight, and per-coin point lights.
- **Camera Modes:** Third-person orbit camera (mouse drag + zoom) and first-person camera mode, plus an overview minimap viewport.
- **Qt GUI Integration:** Bidirectional synchronization between keyboard/mouse controls and Qt UI widgets (camera mode, night mode, coin rotation, sun angle/color, zoom, and Euler angles).

## Project Structure

- `INDI-Projecte-2026/` — Qt project (`GhostInTheMaze.pro`), OpenGL widget (`MyGLWidget`, `BL2GLWidget`), Qt UI (`MyForm`), maze layout (`laberint/laberint.txt`), and GLSL shaders (`shaders/`).
- `Clase_Model/` — `.obj` model loader helper.
- `Modelos_obj/` — 3D meshes, materials, textures, and normal maps.
- `assimp/` — Bundled Assimp, GLM, and `stb_image` headers/libraries used by the course build configuration.

## Controls

- **Movement:** Arrow / movement keys to navigate the maze
- **`C`:** Toggle first-person / third-person camera
- **`N`:** Toggle day / night mode
- **`O` / `P`:** Adjust sun elevation
- **`+` / `-`:** Zoom in / out
- **Mouse drag:** Orbit camera (`psi` / `theta`)

## Build

Requires Qt 5/6 with OpenGL support and a C++17 compiler (originally built with Qt Creator / `qmake` on Linux):

```bash
cd INDI-Projecte-2026
qmake GhostInTheMaze.pro
make
./GhostInTheMaze
```
