#ifndef LIT_HH
#define LIT_HH

// Programma di shading generico con illuminazione di Phong (dalla Tappa 03).
//
// Lo usano tutti gli oggetti opachi della scena: il prato oggi, poi binari, treno, case.
// Cosa cambia da un oggetto all'altro è descritto da un Material (colore o texture,
// riflesso speculare), mentre la luce (il sole) e la camera sono le stesse per tutti
// e si inviano una sola volta per frame.
//
// Il modello di illuminazione è quello dello shader shader_phong del Lab07, con due
// differenze: la luce è direzionale (il sole) invece che puntiforme, e il colore di base
// può venire da una texture.

#include "glad/gl.h"

#include <glm/glm.hpp>

#include <string>

#include "matrices.hh"
#include "mesh.hh"
#include "setup.hh"
#include "shaders.hh"
#include "texture.hh"



// Aspetto di una superficie
struct Material
{
    glm::vec3 color = {1.0f, 1.0f, 1.0f};    // colore di base (se non c'è una texture)
    const Texture* texture = nullptr;         // se presente, sostituisce "color"
    glm::vec3 specular = {0.0f, 0.0f, 0.0f}; // intensità del riflesso speculare (rgb)
    float shininess = 1.0f;                   // più è alto, più il riflesso è piccolo e netto
};



// Luce direzionale: tutti i raggi sono paralleli, come quelli di una sorgente all'infinito
struct DirectionalLight
{
    glm::vec3 to_light;  // direzione (unitaria) verso la sorgente
    glm::vec3 color;     // intensità della luce diretta (rgb)
    glm::vec3 ambient;   // intensità della luce ambiente (rgb)
};



class LitProgram
{
private:
    fcg::Shaders shaders;

    GLint model_loc;
    GLint vp_loc;
    GLint tr_inv_model_loc;
    GLint camera_pos_loc;
    GLint light_to_light_loc;
    GLint light_color_loc;
    GLint light_ambient_loc;
    GLint material_color_loc;
    GLint material_textured_loc;
    GLint material_specular_loc;
    GLint material_shininess_loc;
    GLint texture_loc;

public:
    LitProgram () :
        shaders (resources_dir + "shaders/lit.vert", resources_dir + "shaders/lit.frag")
    {
        GLuint p = shaders.program;
        model_loc              = glGetUniformLocation (p, "model");
        vp_loc                 = glGetUniformLocation (p, "vp");
        tr_inv_model_loc       = glGetUniformLocation (p, "tr_inv_model");
        camera_pos_loc         = glGetUniformLocation (p, "camera_pos");
        light_to_light_loc     = glGetUniformLocation (p, "light.to_light");
        light_color_loc        = glGetUniformLocation (p, "light.color");
        light_ambient_loc      = glGetUniformLocation (p, "light.ambient");
        material_color_loc     = glGetUniformLocation (p, "material.color");
        material_textured_loc  = glGetUniformLocation (p, "material.textured");
        material_specular_loc  = glGetUniformLocation (p, "material.specular");
        material_shininess_loc = glGetUniformLocation (p, "material.shininess");
        texture_loc            = glGetUniformLocation (p, "tex");

        // il campionatore legge sempre dall'unità di texture 0
        shaders.use ();
        glUniform1i (texture_loc, 0);
    }

    // da chiamare una volta per frame, prima di disegnare gli oggetti:
    // dati comuni a tutta la scena (camera e luce)
    void begin (const glm::mat4& vp, const glm::vec3& camera_pos, const DirectionalLight& light)
    {
        shaders.use ();
        glUniformMatrix4fv (vp_loc, 1, GL_FALSE, &vp[0][0]);
        glUniform3fv (camera_pos_loc, 1, &camera_pos[0]);
        glUniform3fv (light_to_light_loc, 1, &light.to_light[0]);
        glUniform3fv (light_color_loc, 1, &light.color[0]);
        glUniform3fv (light_ambient_loc, 1, &light.ambient[0]);
    }

    // disegna una mesh con la sua matrice di modello e il suo materiale
    void draw (const GPUMesh& mesh, const glm::mat4& model, const Material& material)
    {
        // le normali non si trasformano con la matrice di modello ma con la trasposta
        // della sua inversa (parte 3x3): così restano perpendicolari alla superficie
        // anche quando l'oggetto è scalato in modo diverso lungo gli assi
        glm::mat3 tr_inv_model = glm::transpose (glm::inverse (glm::mat3 (model)));

        glUniformMatrix4fv (model_loc, 1, GL_FALSE, &model[0][0]);
        glUniformMatrix3fv (tr_inv_model_loc, 1, GL_FALSE, &tr_inv_model[0][0]);

        glUniform3fv (material_color_loc, 1, &material.color[0]);
        glUniform3fv (material_specular_loc, 1, &material.specular[0]);
        glUniform1f (material_shininess_loc, material.shininess);
        glUniform1i (material_textured_loc, material.texture != nullptr);
        if (material.texture)
            material.texture->bind (0);

        mesh.draw ();
    }
};

#endif
