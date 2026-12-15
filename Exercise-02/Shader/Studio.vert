#version 120
varying vec3 p,n,local;
void main(){
    p=(gl_ModelViewMatrix*gl_Vertex).xyz;
    n=gl_NormalMatrix*gl_Normal;
    local=gl_Vertex.xyz;
    gl_Position=ftransform();
}
