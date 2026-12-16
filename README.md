# UrbanFlow

UrbanFlow is a small interactive 3D city and traffic simulation built with C++17 and OpenGL 3.3. The current MVP presents a four-way urban intersection and demonstrates the graphics and simulation foundations for the larger project.

## MVP scene

- A four-way road intersection with lane markings, stop bars, sidewalks, and crosswalks.
- City blocks with varied building heights, rooftop details, and windows.
- Eight animated vehicles that queue at red lights and show brake lights when stopping.
- Directional lighting and depth-based 3D rendering.
- Orbit, pan, and zoom camera controls, plus perspective and orthographic projections.
- An on-screen status panel and a viewing-window-to-viewport map inset.
- A toggleable 3D viewing-area boundary, simulation pause, and guided camera tour.

## Controls

| Input | Action |
| --- | --- |
| W / A / S / D | Move the camera target across the scene |
| Left mouse drag | Orbit the camera |
| Mouse wheel | Zoom |
| O | Orthographic projection |
| P | Perspective projection |
| V | Toggle the viewing boundary |
| Space | Pause or resume traffic |
| G | Start or stop the guided tour |
| R | Reset camera, traffic, signals, and pause state |
| Escape | Exit |

## Build

The checked-in CMake presets target the MSYS2 UCRT64 toolchain and Ninja. With CMake, Ninja, OpenGL, GLFW, GLM, and the configured compiler installed:

```powershell
cmake --preset debug
cmake --build --preset debug
```

Run `build/debug/bin/UrbanFlow.exe`. The build copies the GLSL shaders alongside the executable.

## Project layout

- `src/main.cpp` creates the OpenGL context, handles input, and manages the camera and render loop.
- `src/graphics` contains shader and GPU mesh resource management.
- `src/scene/CityScene.cpp` builds and updates the intersection, buildings, signals, and vehicles.
- `include/urbanflow` contains public component interfaces.
- `shaders` contains the lit 3D vertex and fragment shaders.
- `docs` contains requirements and architecture notes for the broader project.

The current scene is deliberately built from reusable box geometry so the roads, buildings, and vehicles remain easy to modify as the simulation grows.
