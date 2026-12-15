# 01 · Triangle meshes

This local working copy uses the course framework for OBJ and LSA files. It may differ from the team submission.

## From measurements to a surface

[TriangleMesh](trianglemesh.cpp) reads vertex coordinates from OBJ files and converts LSA scanner measurements into 3D points. Triangle indices connect those points into a surface.

At a shared vertex, several faces contribute to the shading normal. Area weighting gives larger faces more influence. Angle weighting uses the corner angle at that vertex, so subdividing a flat region has less effect on its contribution.

## Try it

[Build the viewer](../README.md#build-and-run-on-windows) and compare the dolphin with the balloon. Look at the transition between adjacent triangles as you change the normal weighting.

[View setup](openglview.cpp) · [Next exercise](../Exercise-02/)
