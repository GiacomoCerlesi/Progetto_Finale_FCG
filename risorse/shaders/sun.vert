#version 410 core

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
