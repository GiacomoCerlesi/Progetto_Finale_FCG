#version 410 core

// Terreno dalla Tappa 02: passa al fragment shader le coordinate della texture.

layout(location = 0) in vec3 pos;
layout(location = 1) in vec3 normal; // non ancora usata: servirà con la luce
layout(location = 2) in vec2 uv;

uniform mat4 model;
uniform mat4 vp;

out vec2 tex_coord;

void main()
{
    tex_coord = uv;
    gl_Position = vp * model * vec4 (pos, 1.0);
}
