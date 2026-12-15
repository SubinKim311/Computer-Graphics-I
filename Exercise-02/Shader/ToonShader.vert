#version 120

// Variables passed to the fragment shader
varying vec3 vNormal;
varying vec3 vPosition;
varying vec4 vColor;

void main()
{
    // Transform vertex position to eye space
    vPosition = vec3(gl_ModelViewMatrix * gl_Vertex);

    // Transform normal vector to eye space
    vNormal = normalize(gl_NormalMatrix * gl_Normal);

    // Pass the original vertex color
    vColor = gl_Color;

    // Calculate the final vertex position
    gl_Position = ftransform();
}