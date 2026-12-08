#version 410 core

// Tinta unita (dalla Tappa 04): vertex shader. Trasforma solo la posizione.

layout(location = 0) in vec3 pos;

uniform mat4 model;
uniform mat4 vp;

void main()
{
    gl_Position = vp * model * vec4 (pos, 1.0);
}
