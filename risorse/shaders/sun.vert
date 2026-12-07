#version 410 core

// Sole (dalla Tappa 03): vertex shader.
// La sfera del sole è solo traslata e scalata in modo uniforme, quindi le normali si
// possono trasformare con la parte 3x3 della matrice di modello.

layout(location = 0) in vec3 pos;
layout(location = 1) in vec3 normal;

uniform mat4 model;
uniform mat4 vp;

out vec3 world_pos;
out vec3 world_normal;

void main()
{
    vec4 p = model * vec4 (pos, 1.0);
    gl_Position = vp * p;

    world_pos = p.xyz;
    world_normal = mat3 (model) * normal;
}
