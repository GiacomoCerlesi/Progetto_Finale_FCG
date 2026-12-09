#ifndef SCENE_HH
#define SCENE_HH

// La scena: cosa c'è nel mondo e come si disegna.
//
// Contenuto:
// - il prato, illuminato dal sole (Tappa 03);
// - il sole nel cielo, che è anche la sorgente di luce (Tappa 03);
// - dalla sottotappa 4/1, il tracciato: la curva a fagiolo disegnata come linea guida sul
//   prato, e i suoi punti di controllo segnati da piccole sfere.
// I solidi di prova della sottotappa 3/3 sono stati tolti: avevano solo il compito di
// verificare l'illuminazione.

#include "glad/gl.h"

#include <glm/glm.hpp>

#include "camera.hh"
#include "flat.hh"
#include "lit.hh"
#include "matrices.hh"
#include "mesh.hh"
#include "setup.hh"
#include "sun.hh"
#include "texture.hh"
#include "track.hh"



class Scene
{
public:
    Camera camera;

    const float ground_radius = 300.0f; // raggio del terreno (un disco), in metri
    const float grass_tile_size = 4.0f; // lato coperto da una copia della texture, in metri
    const glm::vec3 sky_color = {0.53f, 0.75f, 0.92f};

    const glm::vec3 track_line_color = {1.00f, 0.95f, 0.20f}; // giallo: ben visibile sul verde
    const float marker_radius = 0.8f;                         // sfere sui punti di controllo

private:
    LitProgram lit;
    FlatProgram flat;
    Sun sun;

    Texture grass;
    GPUMesh ground;

    Track track;
    GPUMesh track_line;
    GPUMesh marker;

    // il prato riflette pochissimo: l'erba è un materiale opaco
    Material grass_material;
    Material marker_material;

public:
    Scene (unsigned int width, unsigned int height) :
        camera (width, height),
        grass (resources_dir + "textures/grass004_color.jpg"),
        ground (make_ground (ground_radius, grass_tile_size)),
        track_line (make_track_line (track)),
        marker (make_sphere ())
    {
        grass_material.texture = &grass;
        grass_material.specular = {0.05f, 0.05f, 0.05f};
        grass_material.shininess = 8.0f;

        marker_material.color = {0.90f, 0.45f, 0.10f}; // arancione
        marker_material.specular = {0.30f, 0.30f, 0.30f};
        marker_material.shininess = 32.0f;

        glClearColor (sky_color.r, sky_color.g, sky_color.b, 1.0f);
    }

    void draw ()
    {
        // il colore di sfondo è il cielo
        glClear (GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        const glm::vec3 eye = camera.eye ();

        // 1) oggetti opachi, illuminati dal sole: camera e luce si inviano una volta sola
        lit.begin (camera.vp, eye, sun.light ());

        // il terreno è già nella sua posizione: matrice di modello identità
        lit.draw (ground, fcg::identity (), grass_material);

        // una sfera appoggiata sul prato per ogni punto di controllo del tracciato
        for (const glm::vec2& p : track.control_points ()) {
            glm::mat4 model = fcg::translation (p.x, marker_radius, p.y)
                            * fcg::scaling (marker_radius);
            lit.draw (marker, model, marker_material);
        }

        // 2) la linea guida del tracciato, a tinta unita (i suoi vertici sono già nel mondo)
        flat.begin (camera.vp);
        flat.draw (track_line, fcg::identity (), track_line_color);

        // 3) il sole, per ultimo perché è semitrasparente
        sun.draw (camera.vp, eye);
    }
};

#endif
