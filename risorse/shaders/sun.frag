#version 410 core

uniform vec3 camera_pos;
uniform vec3 color;
uniform float intensity; // opacità massima
uniform float softness;  // ampiezza della sfumatura, tra 0 e 1

in vec3 world_pos;
in vec3 world_normal;

out vec4 fragment_color;

void main()
{
    vec3 n = normalize (world_normal);
    vec3 view_dir = normalize (camera_pos - world_pos);
    float facing = max (dot (n, view_dir), 0.0);

    float alpha = intensity * smoothstep (0.0, softness, facing);
    fragment_color = vec4 (color, alpha);
}
