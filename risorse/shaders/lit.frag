#version 410 core

// Shader generico con illuminazione (dalla Tappa 03): fragment shader.
//
// Modello di Phong calcolato per ogni frammento (pixel):
//   colore = ambiente + diffusa + speculare
// - ambiente:  luce che arriva da tutte le direzioni (il cielo), anche nelle zone in ombra;
// - diffusa:   legge di Lambert, proporzionale al coseno tra normale e direzione della luce;
// - speculare: il riflesso del sole, visibile quando la direzione di vista è vicina
//              a quella del raggio riflesso.
// La luce è direzionale (il sole): la direzione verso la sorgente è la stessa in ogni punto.

struct Light {
    vec3 to_light;  // direzione (unitaria) verso il sole
    vec3 color;     // intensità della luce diretta
    vec3 ambient;   // intensità della luce ambiente
};
uniform Light light;

struct Material {
    vec3 color;      // colore di base, usato se la superficie non ha texture
    bool textured;   // true: il colore di base viene dalla texture
    vec3 specular;   // intensità del riflesso
    float shininess; // esponente del riflesso
};
uniform Material material;

uniform sampler2D tex;     // unità di texture 0
uniform vec3 camera_pos;

in vec3 world_pos;
in vec3 world_normal;
in vec2 tex_coord;

out vec4 fragment_color;

void main()
{
    // l'interpolazione tra i vertici accorcia le normali: vanno rinormalizzate
    vec3 n = normalize (world_normal);
    vec3 l = light.to_light;

    vec3 base = material.textured ? texture (tex, tex_coord).rgb : material.color;

    // Ambiente
    vec3 ambient = base * light.ambient;

    // Diffusa (Lambert): le facce rivolte dalla parte opposta al sole non ricevono luce diretta
    float diff = max (dot (n, l), 0.0);
    vec3 diffuse = base * diff * light.color;

    // Speculare (Phong): raggio riflesso confrontato con la direzione verso l'osservatore.
    // Solo sulle facce illuminate, altrimenti comparirebbe un riflesso anche sul lato in ombra.
    vec3 specular = vec3 (0.0);
    if (diff > 0.0) {
        vec3 view_dir = normalize (camera_pos - world_pos);
        vec3 reflect_dir = reflect (-l, n);
        float spec = pow (max (dot (view_dir, reflect_dir), 0.0), material.shininess);
        specular = material.specular * spec * light.color;
    }

    fragment_color = vec4 (ambient + diffuse + specular, 1.0);
}
