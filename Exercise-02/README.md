# P2 – Vertex Arrays, VBOs and Shaders

Rendering triangle meshes with vertex arrays and vertex buffer objects, a
performance comparison, a toon shader and an animated showroom scene with
multiple lights (Qt 6, legacy OpenGL 2.1).

- **Task 1:** Rendering with vertex arrays (`TriangleMesh::drawArray`)
- **Task 2:** Rendering with VBOs (`TriangleMesh::createAllVBOs`,
  `rewriteAllVBOs`, `drawVBO`)
- **Task 3:** Performance study of immediate mode, vertex arrays and VBOs, with
  a draw time measurement in the status bar
- **Task 4:** Toon shader (`Shader/Toon.vert`, `Shader/Toon.frag`)
- **Task 5:** Showroom scene: a car on a rotating turntable, lit by three
  coloured point lights (`Shader/Studio.vert`, `Shader/Studio.frag`). The
  studio shader also adds details that are not separate meshes (wheels,
  windows, a shadow below the car, a groove and an LED ring on the turntable)
  and fake reflections on the car paint.

## Build and run

Always build in **Release** mode.

```bash
cd Exercise-02
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=<path to Qt 6>
cmake --build build -j
cd build && ./uebung_02
```

On macOS with Homebrew, `<path to Qt 6>` is `"$(brew --prefix qt)"`.

Start the program from inside `build/`, because models and shaders are loaded
from `../Modelle/` and `../Shader/`.

## Controls

In addition to the controls of the framework:

- **Scene drop-down** (top right): switches between the performance scene
  (grid of teddies) and the showroom scene.
- **Status bar:** besides FPS and triangle count, it shows the average time
  needed to draw the grid of the performance scene.
- **Shader drop-down in the showroom:** if a loaded shader (e.g. the toon
  shader) is selected, it is used for the car. Room and turntable always use
  the studio shader.
- **Mouse in the showroom:** left drag rotates the turntable (horizontal) and
  tilts the camera (vertical), right drag zooms, middle drag pans.
  "Ansicht zurücksetzen" resets the showroom camera.
- **"Pause turntable"** (only visible in the showroom) stops the turntable.
- **"Lichtbewegung"** (light movement) lets the white key light circle around
  the car in the showroom.
- The grid size spin box is disabled in the showroom, because it only applies
  to the performance scene.

The toon shader is loaded at runtime with "Neuen Shader laden" (first
`Toon.vert`, then `Toon.frag`). The studio shader is loaded automatically and
does not have to be loaded by hand.

## Written answers

### Task 3 – Performance

Teddy model with 91,262 triangles per mesh, VSync off. The draw time is
measured with a `QElapsedTimer` between two `glFinish()` calls and averaged
over one second.

| Mode         | gridSize 2 (25 teddies) | gridSize 3 (49 teddies) |
|--------------|-------------------------|-------------------------|
| Immediate    | 26 FPS, 37.1 ms         | 13 FPS, 73.0 ms         |
| Vertex array | 80 FPS, 11.4 ms         | 46 FPS, 20.9 ms         |
| VBO          | 730 FPS, 0.7 ms         | 570 FPS, 1.0 ms         |

Immediate mode is the slowest because every single corner of every triangle is
sent to the graphics card with its own function call. Vertex arrays hand over
the whole mesh at once, which saves most of these calls, but the mesh data is
still copied to the graphics card again in every frame. VBOs copy the mesh data
to the graphics card only once, when the model is loaded. After that, drawing
only tells the graphics card to use the data it already has. That is why VBOs
are by far the fastest, and why their time hardly grows with more teddies.

The `glFinish()` calls are necessary because OpenGL works asynchronously:
without them, the FPS counter showed about 2700 FPS in VBO mode with
gridSize 2, although the GPU had not finished drawing. On the other hand, they
slow down the whole program, because the CPU has to wait for the GPU in every
frame. This does not affect the comparison, because it applies to all three
modes.

### Task 5 – Lights

#### How many light sources can we use, and why?

The fixed-function pipeline and
the built-in GLSL array `gl_LightSource[]` offer `GL_MAX_LIGHTS` lights. The
OpenGL specification guarantees at least 8, and macOS provides exactly 8. The
studio shader uses three of them. With our own uniform arrays instead of
`gl_LightSource[]`, more lights are possible; the limit is then the number of
uniform components a shader may use.

#### How do multiple lights affect performance?

The fragment shader loops over all lights for every fragment. The work 
therefore grows linearly with the number of lights: 
number of fragments × number of lights.

#### Lighting effects

The showroom uses a white key light that can circle around the car, a blue fill 
light from the right and an orange back light. On the car you can see from 
which side each light comes. The light strips on the back wall glow on their 
own and flicker slightly over time (`time` uniform); they are decoration, not
light sources. The light intensity decreases with the squared distance to the 
light.

The car paint additionally shows fake reflections. Where the reflected view
ray points sideways or upwards (towards the light strips), the paint gets
brighter, and it shines more at grazing angles (a Fresnel-like effect). The
key light only moves when "Lichtbewegung" is checked.

## Earlier development renders

These Ford GT90 images come from [my earlier implementation](https://github.com/rubenhussong/tuda-gdv1-practical/commit/fb32659). The team version above uses a revised showroom.

| Dark bodywork | Brighter highlights | Windows and wheels |
| --- | --- | --- |
| ![Dark red car](screenshots/test4.png) | ![Bright red car](screenshots/test14.png) | ![Windows and wheels](screenshots/test1.png) |
