#version 410 core

// Tinta unita (dalla Tappa 04): fragment shader. Ogni pixel ha lo stesso colore.

uniform vec3 color;

out vec4 fragment_color;

void main()
{
    fragment_color = vec4 (color, 1.0);
}
