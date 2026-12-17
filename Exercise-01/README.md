# P1 – Triangle Meshes

Loading and rendering triangle meshes with Qt 6 and legacy OpenGL (immediate mode).

- **Task 1:** OBJ loader (vertices and faces; polygons are split into triangles,
  `v/vt/vn` indices are supported)
- **Task 2:** LSA loader (laser scanner angles are converted to 3D points)
- **Task 3:** Rendering in immediate mode
- **Task 4:** Vertex normals, weighted by triangle area or by angle
- **Task 5:** Performance test with a configurable grid of scenes

## Build and run

Always build in **Release** mode.

```bash
cd Exercise-01
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=<path to Qt 6>
cmake --build build -j
cd build && ./uebung_01
```

On macOS with Homebrew, `<path to Qt 6>` is `"$(brew --prefix qt)"`.

Start the program from inside `build/`, because the models are loaded from
`../Modelle/`.

## Controls

In addition to the controls of the framework:

- **"Szenen"** spin box (scenes): number of scenes rendered in a grid (1–25).
  The camera and the light are moved automatically so that all scenes are
  visible.
- **"Ansicht zurücksetzen"** (reset view) fits the camera to the current number
  of scenes.

## Written answers

### Task 4a – Area weighting

The vertex normals are weighted by triangle area because the cross products are
not normalized before being added to the vertex normals. The magnitude of the
cross product equals the area of the parallelogram spanned by the two edge
vectors, which again equals twice the triangle's area. So larger triangles
contribute proportionally more to the summed vertex normal, which is only
normalized at the end.

### Task 5 – Performance

When I render the scene four times on my computer, the frame rate drops to
10–12. (With two scenes, the frame rate is about 22.) Four scenes correspond to
approximately 660,000 triangles. So my computer can render about 7 million
triangles per second. If I want to achieve a frame rate of at least 30, I could
render about 233,000 triangles per frame. That's about 1.5 of the scenes.

## Third-party models

The following models in `Modelle/` are not part of the course framework. Only
their geometry is used; materials and textures are not rendered.

- **"Chinese Fireball Dragon"** by [LunaEagle](https://sketchfab.com/LunaEagle)
  on [Sketchfab](https://sketchfab.com/3d-models/chinese-fireball-dragon-0d01201bcf9842328e1ba2c803133c1e), licensed under
  [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
  File: `chinese-fireball-dragon.obj`
- **"Hrusov Castle"** by [R0m1R](https://sketchfab.com/R0m1R) on [Sketchfab](https://sketchfab.com/3d-models/hrusov-castle-993f6d456a434490b7ad3b9456b97a19),
  licensed under [CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/).
  File: `hrusov-castle.obj`
