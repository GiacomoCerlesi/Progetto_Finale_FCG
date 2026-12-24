#version 410 core

layout(location = 0) in vec3 pos;

uniform mat4 model;
uniform mat4 vp;

out vec3 world_pos;

void main()
{
    vec4 p = model * vec4 (pos, 1.0); // coordinate del mondo
    world_pos = p.xyz;
    gl_Position = vp * p;
}
