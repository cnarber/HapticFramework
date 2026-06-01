# HapticCollisionProgram

A C++/Qt framework for building haptic training and simulation applications using force-feedback devices. It combines OpenHaptics-driven haptic rendering, OpenGL-based 3D graphics, SOLID collision detection, and a trajectory recording/guidance system into a reusable widget library.

## Overview

`QHapticWidget` is the central Qt widget. Subclass it to build your own haptic scene: load 3D models, define collidable and interactive objects, specify target zones with event responses, and record or replay trajectories with accuracy measurement. The library handles the rendering loop, shadow mapping, haptic callback scheduling, and collision response internally.

## Features

- **Haptic device integration** — reads position, force, and gimbal state from any OpenHaptics-compatible device (e.g., Phantom Omni / Touch)
- **Object hierarchy** for progressive capability:
  - `GObject` — renderable 3D object (display list or OBJ model, texture, transform)
  - `HObject` — adds haptic surface properties (stiffness, damping, friction, snap distance)
  - `CollisionObject` — adds SOLID-based proximity/collision detection and force response
  - `InteractiveObject` — adds grab/release and moveable behaviour
  - `FunctionalObject` — adds kinematic constraints (ball, axial, hinge) and lock-on targets
  - `TargetZone` — zone that fires configurable events (color change, model swap, object lock) on collision or alignment
- **Scene managers** — `ObjectScene` owns collidable objects and drives their haptic/graphic update loop; `TrajectoryScene` manages target and current trajectories
- **Trajectory guidance** — record a target path, then guide users along it with force feedback using incremental, bounding-sphere, or interpolated-sphere tracking modes
- **Accuracy measurement** — positional and acceleration accuracy computed against a loaded target trajectory; supports manual, automatic, and continuous update modes
- **Shadow mapping** — real-time shadow pass using depth textures; can be toggled and resolution-adjusted at runtime
- **OBJ model loading** — via the bundled GLM library; models support smooth shading, single texture, and multi-texture display modes

## Dependencies

| Library | Purpose |
|---|---|
| Qt 4/5 (QtGui, QGLWidget) | Widget framework and OpenGL context |
| OpenGL + GLUT | 3D rendering |
| GLEW | OpenGL extension loading (bundled in `glm.h`) |
| OpenHaptics (HD, HL, HDU, HLU) | Haptic device SDK |
| SOLID | Collision detection |

## Project Structure

```
QHaptics/
  QHUtilities.h/cpp     — common includes and utility functions
  GObject.h/cpp         — base graphical object
  HObject.h/cpp         — haptic surface properties
  CollisionObject.h/cpp — collision detection and force response
  InteractiveObject.h/cpp — moveable/grabbable objects
  FunctionalObject.h/cpp  — constrained, lock-on objects
  TargetZone.h/cpp        — event-driven target zones
  ObjectScene.h/cpp       — scene manager for objects
  Trajectory.h/cpp        — single trajectory (record, playback, force)
  TrajPoint.h/cpp         — individual trajectory sample point
  TrajectoryScene.h/cpp   — manager for target/current/previous trajectories
  QHapticWidget.h/cpp     — top-level Qt widget
  glm.h/cpp               — OBJ model loader
  star.obj / star.mtl     — sample model asset
main.cpp                  — application entry point
```

## Getting Started

1. Subclass `QHapticWidget` and override the virtual methods you need:

```cpp
class MyHapticApp : public QHapticWidget {
protected:
    void initializeHaptic() override;   // set up haptic workspace
    void initializeGL() override;        // load models and textures
    void paintNonShadowedScene() override; // draw your scene
};
```

2. Populate `objScene` with `CollisionObject` or `FunctionalObject` instances, and configure `trajScene` to load a target trajectory file.

3. Use `setGuidanceMode(true)` to enable force-guided training or `setTrainingOrCollection(false)` for free collection.

4. Call `calcAccuracy()` or enable auto-accuracy via `toggleAutoAcc(true)` to measure performance against the target trajectory.

## Trajectory File Format

Target trajectories are saved and loaded as CSV-like text files. Use `browseForTargetLoadFile()` / `browseForTargetSaveFile()` (Qt slots) or call `trajScene.loadTargetTraj(filename)` / `trajScene.writeCapturedData(filename)` directly.

## Platform

Currently targets **Windows** (uses `<windows.h>` and assumes OpenHaptics Windows SDK paths). Porting to Linux requires replacing the Windows headers and adjusting the OpenHaptics and SOLID include/library paths.