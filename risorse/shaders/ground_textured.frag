#version 410 core

// Terreno dalla Tappa 02: il colore viene dalla texture del prato.
// Le coordinate uv superano l'intervallo [0, 1]: la texture si ripete (GL_REPEAT).

in vec2 tex_coord;

uniform sampler2D grass; // unità di texture 0

out vec4 fragment_color;

void main()
{
    fragment_color = vec4 (texture (grass, tex_coord).rgb, 1.0);
}
