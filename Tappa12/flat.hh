#ifndef FLAT_HH
#define FLAT_HH

// Programma di shading "a tinta unita" (dalla Tappa 04): disegna una mesh con un solo
// colore, senza luce e senza texture.
// Serve per gli elementi di aiuto, come la linea guida del tracciato: una linea non ha una
// superficie, quindi non ha una normale con cui calcolare l'illuminazione.

#include "glad/gl.h"

#include <glm/glm.hpp>

#include "mesh.hh"
#include "setup.hh"
#include "shaders.hh"



class FlatProgram
{
private:
    fcg::Shaders shaders;

    GLint model_loc;
    GLint vp_loc;
    GLint color_loc;

public:
    FlatProgram () :
        shaders (resources_dir + "shaders/flat.vert", resources_dir + "shaders/flat.frag")
    {
        model_loc = glGetUniformLocation (shaders.program, "model");
        vp_loc    = glGetUniformLocation (shaders.program, "vp");
        color_loc = glGetUniformLocation (shaders.program, "color");
    }

    // da chiamare una volta per frame, prima di disegnare
    void begin (const glm::mat4& vp)
    {
        shaders.use ();
        glUniformMatrix4fv (vp_loc, 1, GL_FALSE, &vp[0][0]);
    }

    void draw (const GPUMesh& mesh, const glm::mat4& model, const glm::vec3& color)
    {
        glUniformMatrix4fv (model_loc, 1, GL_FALSE, &model[0][0]);
        glUniform3fv (color_loc, 1, &color[0]);
        mesh.draw ();
    }
};

#endif
