#version 410 core

in vec3 world_pos;

out vec4 fragment_color;

const float square_size = 10.0; // lato di un riquadro, in metri
const vec3 green_light = vec3 (0.42, 0.62, 0.30);
const vec3 green_dark  = vec3 (0.36, 0.55, 0.26);

void main()
{
    vec2 cell = floor (world_pos.xz / square_size);
    float checker = mod (cell.x + cell.y, 2.0); // 0 o 1, alternato
    fragment_color = vec4 (mix (green_dark, green_light, checker), 1.0);
}
