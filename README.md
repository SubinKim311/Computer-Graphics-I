# Computer Graphics I

**Subin Kim** · TU Darmstadt · Winter semester 2026/27

## Exercises

| Project | Topics | Implementation |
| --- | --- | --- |
| [01 · Triangle meshes](Exercise-01/) | OBJ and LSA loading, area-weighted and angle-weighted normals | [Mesh processing](Exercise-01/trianglemesh.cpp) |
| [02 · GPU rendering](Exercise-02/) | Vertex buffers, indexed drawing, toon shading and showroom lighting | [Shaders](Exercise-02/Shader/) |

### [Exercise 01 · Triangle meshes](Exercise-01/)

Our team built a viewer that loads OBJ meshes and LSA scanner measurements and renders them in OpenGL immediate mode. Compare area-weighted and angle-weighted normals on the same model, then increase **Szenen** from 1 to 25 to test rendering performance.

[Team report and controls](Exercise-01/README.md) · [Mesh implementation](Exercise-01/trianglemesh.cpp)

### [Exercise 02 · GPU rendering](Exercise-02/)

Our team compared immediate mode, vertex arrays and vertex buffer objects (VBOs) by measuring draw time for a grid of teddy bears. In the showroom, switch between toon and studio shading to see how three coloured lights affect a rotating car.

[Team report and controls](Exercise-02/README.md) · [Mesh implementation](Exercise-02/trianglemesh.cpp) · [GLSL shaders](Exercise-02/Shader/)

Both projects use the supplied Qt 6 and OpenGL framework. The shared team repository holds the submission history.

## Build and run on Windows

Open PowerShell in either exercise folder. These commands use Visual Studio 2022 and the Qt installation on my development machine.

```powershell
$qt = 'C:/Qt/6.8.3/msvc2022_64'
$env:Path = "$qt/bin;$env:Path"
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 "-DCMAKE_PREFIX_PATH=$qt"
cmake --build build --config Release
Set-Location build
```

From inside the build directory, run `./Release/uebung_01.exe` or `./Release/uebung_02.exe`. The programs locate models and shaders relative to the working directory.
