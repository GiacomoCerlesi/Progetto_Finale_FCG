#version 410 core

// Dal Lab07 (shader_phong.vert): vedi RELAZIONE.md, sezione 15.

layout(location = 0) in vec3 pos;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;

uniform mat4 model;
uniform mat4 vp;
uniform mat3 tr_inv_model; // trasposta dell'inversa della parte 3x3 di model

out vec3 world_pos;
out vec3 world_normal;
out vec2 tex_coord;

void main()
{
    vec4 p = model * vec4 (pos, 1.0);
    gl_Position = vp * p;

    world_pos = p.xyz;
    world_normal = tr_inv_model * normal; // si normalizza nel fragment shader
    tex_coord = uv;
}
