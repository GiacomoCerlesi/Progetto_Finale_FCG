#version 410 core

in vec2 tex_coord;

uniform sampler2D grass; // unità di texture 0

out vec4 fragment_color;

void main()
{
    fragment_color = vec4 (texture (grass, tex_coord).rgb, 1.0);
}
