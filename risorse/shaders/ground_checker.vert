#version 410 core

// Terreno della Tappa 01: passa al fragment shader la posizione nel mondo.

layout(location = 0) in vec3 pos;
layout(location = 1) in vec3 normal; // non ancora usata: servirà con la luce

uniform mat4 model;
uniform mat4 vp;

out vec3 world_pos;

void main()
{
    vec4 p = model * vec4 (pos, 1.0); // coordinate del mondo
    world_pos = p.xyz;
    gl_Position = vp * p;
}
