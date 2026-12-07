#ifndef SCENE_HH
#define SCENE_HH

// La scena: cosa c'è nel mondo e come si disegna (dalla Tappa 03 in un file separato).
//
// Contenuto:
// - il prato della Tappa 02, dalla sottotappa 3/2 illuminato dal sole con lo shader
//   generico (lit.hh);
// - il sole nel cielo, che è anche la sorgente di luce.

#include "glad/gl.h"

#include <glm/glm.hpp>

#include "camera.hh"
#include "lit.hh"
#include "matrices.hh"
#include "mesh.hh"
#include "setup.hh"
#include "sun.hh"
#include "texture.hh"



class Scene
{
public:
    Camera camera;

    const float ground_size = 200.0f;   // lato del terreno, in metri
    const float grass_tile_size = 4.0f; // lato coperto da una copia della texture, in metri
    const glm::vec3 sky_color = {0.53f, 0.75f, 0.92f};

private:
    LitProgram lit;
    Sun sun;

    Texture grass;
    GPUMesh ground;

    // il prato riflette pochissimo: l'erba è un materiale opaco
    Material grass_material;

public:
    Scene (unsigned int width, unsigned int height) :
        camera (width, height),
        grass (resources_dir + "textures/grass004_color.jpg"),
        ground (make_ground (ground_size, grass_tile_size))
    {
        grass_material.texture = &grass;
        grass_material.specular = {0.05f, 0.05f, 0.05f};
        grass_material.shininess = 8.0f;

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

        // 2) il sole, per ultimo perché è semitrasparente
        sun.draw (camera.vp, eye);
    }
};

#endif
