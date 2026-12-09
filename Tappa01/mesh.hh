#ifndef MESH_HH
#define MESH_HH

// Mesh sulla GPU (dalla classe GPUMesh del Lab07).
// Differenza: i vertici non arrivano da un file .off ma sono generati nel codice,
// quindi il costruttore riceve direttamente gli array di vertici e indici.
//
// Formato dei vertici (come nel Lab07): 6 float per vertice
//   attributo 0: posizione (x, y, z)
//   attributo 1: normale   (nx, ny, nz)

#include "glad/gl.h"

#include <cmath>
#include <vector>



class GPUMesh
{
private:
    GLuint vbo = 0;
    GLuint ebo = 0;
    GLuint vao = 0;
    GLsizei index_count = 0;

public:
    GPUMesh (const std::vector<float>& vertices, const std::vector<unsigned int>& indices)
    {
        index_count = (GLsizei) indices.size ();
        send_arrays_2a3f (vertices, indices);
    }

    ~GPUMesh ()
    {
        glDeleteVertexArrays (1, &vao);
        glDeleteBuffers (1, &vbo);
        glDeleteBuffers (1, &ebo);
    }

    // una copia cancellerebbe due volte gli stessi buffer della GPU
    GPUMesh (const GPUMesh&) = delete;
    GPUMesh& operator= (const GPUMesh&) = delete;

    void draw () const
    {
        glBindVertexArray (vao);
        glDrawElements (GL_TRIANGLES, index_count, GL_UNSIGNED_INT, 0);
    }

private:
    void send_arrays_2a3f (const std::vector<float>& vertices, const std::vector<unsigned int>& indices)
    {
        glGenBuffers (1, &vbo);
        glBindBuffer (GL_ARRAY_BUFFER, vbo);
        glBufferData (GL_ARRAY_BUFFER,
                      vertices.size () * sizeof (float),
                      vertices.data (),
                      GL_STATIC_DRAW);

        glGenVertexArrays (1, &vao);
        glBindVertexArray (vao);

        // Attributo 0: posizione
        glVertexAttribPointer (0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof (float), (void*) 0);
        glEnableVertexAttribArray (0);

        // Attributo 1: normale
        glVertexAttribPointer (1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof (float), (void*) (3 * sizeof (float)));
        glEnableVertexAttribArray (1);

        // il buffer degli indici va collegato DOPO il VAO, così il VAO lo ricorda
        glGenBuffers (1, &ebo);
        glBindBuffer (GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData (GL_ELEMENT_ARRAY_BUFFER,
                      indices.size () * sizeof (unsigned int),
                      indices.data (),
                      GL_STATIC_DRAW);

        glBindVertexArray (0);
    }
};



// Terreno piatto (dalla revisione della Tappa 01: prima era un quadrato di 200 x 200 m):
// un disco di raggio "radius" metri sul piano y = 0, centrato nell'origine. Con un disco
// il bordo del mondo è alla stessa distanza in ogni direzione e non si vedono gli angoli.
// Il cerchio è approssimato da un poligono di "segments" lati: è un "ventaglio" di
// triangoli che hanno tutti un vertice nel centro. Con 128 lati e 300 m di raggio il
// poligono si scosta dal cerchio vero di meno di 10 cm.
// I triangoli sono in senso antiorario visti dall'alto, così il back-face culling
// non li scarta quando la camera è sopra il terreno: per questo ogni triangolo prende i
// due vertici del bordo con l'angolo decrescente (centro, punto i+1, punto i).
inline GPUMesh make_ground (float radius, unsigned int segments = 128)
{
    std::vector<float> vertices = {0.0f, 0.0f, 0.0f,   0.0f, 1.0f, 0.0f}; // centro
    std::vector<unsigned int> indices;
    for (unsigned int i = 0; i < segments; ++i) {
        float a = 6.2831853f * (float) i / (float) segments;
        // posizione sul bordo, normale verso l'alto
        vertices.insert (vertices.end (), {radius * std::cos (a), 0.0f, radius * std::sin (a),
                                           0.0f, 1.0f, 0.0f});
        indices.insert (indices.end (), {0, 1 + (i + 1) % segments, 1 + i});
    }
    return GPUMesh (vertices, indices);
}

#endif
