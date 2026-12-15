# Computer Graphics I

**Subin Kim** · TU Darmstadt · Winter semester 2026/27

![Ford GT90 showroom lighting test](Exercise-02/screenshots/test1.png)

*Exercise 02 — Ford GT90 showroom lighting test using GLSL.*

## Exercises

| Project | Topics | Implementation |
| --- | --- | --- |
| [01 · Triangle meshes](Exercise-01/) | OBJ and LSA loading, area-weighted and angle-weighted normals | [Mesh processing](Exercise-01/trianglemesh.cpp) |
| [02 · GPU rendering](Exercise-02/) | Vertex buffers, indexed drawing, toon shading and showroom lighting | [Shaders](Exercise-02/Shader/) |

This private archive contains my working copies of team coursework built on the supplied Qt 6 and OpenGL framework. It includes course models and development renders. The shared repository holds the team submission history.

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
