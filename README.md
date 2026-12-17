# Computer Graphics I

**Subin Kim · TU Darmstadt · Team coursework**

C++ · Qt 6 · OpenGL 2.1 · GLSL · CMake

How much time does a renderer spend sending geometry to the GPU? Our team built a mesh viewer, compared three ways to draw the same scene, and used GLSL to light a rotating Ford GT90.

## Selected results

With **49 teddy bears**, the team measured **73.0 ms** per draw in immediate mode, **20.9 ms** with vertex arrays and **1.0 ms** with vertex buffer objects (VBOs). Each bear has 91,262 triangles.

| Rendering method | 25 bears | 49 bears | How geometry reaches the GPU |
| --- | ---: | ---: | --- |
| Immediate mode | 37.1 ms | 73.0 ms | Submit each triangle corner with individual calls |
| Vertex arrays | 11.4 ms | 20.9 ms | Draw from arrays in application memory |
| VBOs | 0.7 ms | 1.0 ms | Reuse buffers stored on the GPU |

The [team benchmark](Exercise-02/README.md#task-3--performance) timed the draw loop between two `glFinish()` calls with VSync off. These one-second averages describe the original test machine. They exclude work outside the draw loop.

## Project guide

### 01 · [Triangle mesh viewer](Exercise-01/)

The [mesh loader](Exercise-01/trianglemesh.cpp) triangulates OBJ faces and converts LSA scanner measurements into 3D points. The viewer lets you compare two ways to smooth a surface. Area weighting gives larger triangles more influence. Angle weighting uses the angle each face occupies at a shared vertex.

**Try it.** Switch between the two normal calculations on the castle, then increase **Szenen** to see how drawing more copies affects frame rate. The [exercise report](Exercise-01/README.md) includes controls, measurements and model credits.

### 02 · [Rendering performance and shaders](Exercise-02/)

The [mesh renderer](Exercise-02/trianglemesh.cpp) draws the same geometry through three OpenGL paths. The [showroom](Exercise-02/openglview.cpp) uses a rotating platform and three coloured lights. The [studio shader](Exercise-02/Shader/Studio.frag) adds reflections and a shadow beneath the car. Compare it with the discrete lighting bands in the [toon shader](Exercise-02/Shader/Toon.frag).

![Red Ford GT90 on a circular showroom platform in an earlier lighting test](Exercise-02/screenshots/test1.png)

*An earlier render from [my Exercise 02 implementation](https://github.com/rubenhussong/tuda-gdv1-practical/commit/fb32659). The folders here contain the team versions built on the supplied course framework.*

## How to run

On Windows, install Visual Studio 2022 with C++ support, CMake and Qt 6 for MSVC. Open PowerShell in either exercise folder and adjust the Qt path to match your installation.

```powershell
$qt = 'C:/Qt/6.8.3/msvc2022_64'
$env:Path = "$qt/bin;$env:Path"
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 "-DCMAKE_PREFIX_PATH=$qt"
cmake --build build --config Release
Set-Location build
```

From `build`, run `./Release/uebung_01.exe` or `./Release/uebung_02.exe`. The programs resolve model and shader paths from this directory.

**Viewing tip.** Exercise 02 opens in **Performance scene**. The initial view can crop the bears. Drag down a short distance with the right mouse button to zoom out and use the left button to rotate. Select **Showroom** in the top-right menu for the car. See the [controls](Exercise-02/README.md#controls) for shader loading and camera movement.
