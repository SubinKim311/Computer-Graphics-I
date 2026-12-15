# 02 · GPU rendering and shaders

[My Exercise 2 commit](https://github.com/rubenhussong/tuda-gdv1-practical/commit/fb32659) · Subin Kim · p2-subin

## Showroom lighting tests

| Dark bodywork | Brighter highlights | Windows and wheels |
| --- | --- | --- |
| ![Dark red car](screenshots/test4.png) | ![Bright red car](screenshots/test14.png) | ![Car with dark glazing and detailed wheels](screenshots/test1.png) |

These are saved development renders of the Ford GT90. Compare the roof and wheel arches to see how the material changes affect the silhouette.

## Implementation

- [Mesh buffers](trianglemesh.cpp) store positions, normals and triangle indices separately. Indexed drawing lets adjacent triangles reuse the same vertices.
- [Toon shading](Shader/ToonShader.frag) maps diffuse lighting into four brightness levels. A smooth change in surface orientation becomes a visible band of color.
- [Showroom](openglview.cpp) loads the car and stage geometry. The [studio shader](Shader/Studio.frag) varies the lighting by material and adds a soft shadow beneath the car.

[Build and run](../README.md#build-and-run-on-windows) · [Previous exercise](../Exercise-01/)
