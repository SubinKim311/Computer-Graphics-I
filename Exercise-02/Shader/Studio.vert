varying vec3 position; // eye space
varying vec3 normal;   // eye space
varying vec3 local;    // object space, used to colour parts of the turntable and the car

void main() {
    position = vec3(gl_ModelViewMatrix * gl_Vertex);
    normal = gl_NormalMatrix * gl_Normal;
    local = gl_Vertex.xyz;
    gl_Position = ftransform();
}