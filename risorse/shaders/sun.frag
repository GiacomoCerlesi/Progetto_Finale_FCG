#version 410 core

// Sole (dalla Tappa 03): fragment shader.
//
// Il sole non è illuminato: emette luce, quindi ha un colore proprio.
// Per sfumarne il bordo si usa il coseno tra la normale e la direzione verso l'osservatore
// ("facing"): vale 1 al centro del disco visto dalla camera e scende a 0 sul contorno della
// sfera. L'opacità passa in modo graduale (smoothstep) da 0 sul contorno al valore pieno
// quando facing raggiunge "softness":
//   - softness piccola (disco): pieno quasi ovunque, sfumato solo vicino al bordo;
//   - softness = 1 (alone): sfuma con continuità dal centro fino al bordo.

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
