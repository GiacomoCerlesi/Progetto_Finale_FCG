#ifndef SCENE_HH
#define SCENE_HH

// La scena: cosa c'è nel mondo e come si disegna (dalla Tappa 03 in un file separato).
//
// Contenuto:
// - il prato della Tappa 02, disegnato come prima (senza illuminazione);
// - il sole nel cielo, per ora solo come oggetto visibile.

#include "glad/gl.h"

#include <glm/glm.hpp>

#include "camera.hh"
#include "matrices.hh"
#include "mesh.hh"
#include "setup.hh"
#include "shaders.hh"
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
    // terreno: stesso shader e stessa texture della Tappa 02
    fcg::Shaders ground_shaders;
    GPUMesh ground;
    Texture grass;

    GLint model_loc;
    GLint vp_loc;
    GLint grass_loc;

    Sun sun;

public:
    Scene (unsigned int width, unsigned int height) :
        camera (width, height),
        ground_shaders (resources_dir + "shaders/ground_textured.vert",
                        resources_dir + "shaders/ground_textured.frag"),
        ground (make_ground (ground_size, grass_tile_size)),
        grass (resources_dir + "textures/grass004_color.jpg")
    {
        model_loc = glGetUniformLocation (ground_shaders.program, "model");
        vp_loc = glGetUniformLocation (ground_shaders.program, "vp");
        grass_loc = glGetUniformLocation (ground_shaders.program, "grass");

        glClearColor (sky_color.r, sky_color.g, sky_color.b, 1.0f);
    }

    void draw ()
    {
        // il colore di sfondo è il cielo
        glClear (GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // 1) il prato, opaco
        ground_shaders.use ();
        glUniformMatrix4fv (vp_loc, 1, GL_FALSE, &camera.vp[0][0]);

        // il terreno è già nella sua posizione: matrice di modello identità
        glm::mat4 mm = fcg::identity ();
        glUniformMatrix4fv (model_loc, 1, GL_FALSE, &mm[0][0]);

        // il sampler "grass" legge dall'unità di texture 0, a cui si collega il prato
        grass.bind (0);
        glUniform1i (grass_loc, 0);
        ground.draw ();

        // 2) il sole, per ultimo perché è semitrasparente
        sun.draw (camera.vp, camera.eye ());
    }
};

#endif
