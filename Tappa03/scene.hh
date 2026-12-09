#ifndef SCENE_HH
#define SCENE_HH

// La scena: cosa c'è nel mondo e come si disegna (dalla Tappa 03 in un file separato).
//
// Contenuto:
// - il prato della Tappa 02, dalla sottotappa 3/2 illuminato dal sole con lo shader
//   generico (lit.hh);
// - il sole nel cielo, che è anche la sorgente di luce;
// - dalla sottotappa 3/3, due solidi di prova (un cubo e una sfera), che servono solo a
//   verificare l'illuminazione: sul terreno piatto la luce è uniforme e non si vedrebbero
//   né il lato in ombra né il riflesso. Verranno tolti quando arriveranno i binari e il treno.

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

    const float ground_radius = 300.0f; // raggio del terreno (un disco), in metri
    const float grass_tile_size = 4.0f; // lato coperto da una copia della texture, in metri
    const glm::vec3 sky_color = {0.53f, 0.75f, 0.92f};

private:
    LitProgram lit;
    Sun sun;

    Texture grass;
    GPUMesh ground;
    GPUMesh box;
    GPUMesh sphere;

    // il prato riflette pochissimo: l'erba è un materiale opaco
    Material grass_material;
    // il cubo ha un riflesso ampio e debole, la sfera uno piccolo e netto (superficie lucida)
    Material box_material;
    Material sphere_material;

public:
    Scene (unsigned int width, unsigned int height) :
        camera (width, height),
        grass (resources_dir + "textures/grass004_color.jpg"),
        ground (make_ground (ground_radius, grass_tile_size)),
        box (make_box ()),
        sphere (make_sphere ())
    {
        grass_material.texture = &grass;
        grass_material.specular = {0.05f, 0.05f, 0.05f};
        grass_material.shininess = 8.0f;

        box_material.color = {0.75f, 0.35f, 0.25f};
        box_material.specular = {0.20f, 0.20f, 0.20f};
        box_material.shininess = 16.0f;

        sphere_material.color = {0.25f, 0.45f, 0.80f};
        sphere_material.specular = {0.60f, 0.60f, 0.60f};
        sphere_material.shininess = 64.0f;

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

        // cubo di 3 m appoggiato sul prato e ruotato di 30°, così due facce
        // laterali ricevono la luce con angoli diversi
        glm::mat4 box_model = fcg::translation (-4.0f, 1.5f, 40.0f)
                            * fcg::rotation_y (30.0f)
                            * fcg::scaling (3.0f);
        lit.draw (box, box_model, box_material);

        // sfera di raggio 1,5 m appoggiata sul prato
        glm::mat4 sphere_model = fcg::translation (4.0f, 1.5f, 40.0f)
                               * fcg::scaling (1.5f);
        lit.draw (sphere, sphere_model, sphere_material);

        // 2) il sole, per ultimo perché è semitrasparente
        sun.draw (camera.vp, eye);
    }
};

#endif
