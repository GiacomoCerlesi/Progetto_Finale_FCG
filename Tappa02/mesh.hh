#ifndef MESH_HH
#define MESH_HH

// Mesh sulla GPU (dalla classe GPUMesh del Lab07).
// Differenza: i vertici non arrivano da un file .off ma sono generati nel codice,
// quindi il costruttore riceve direttamente gli array di vertici e indici.
//
// Formato dei vertici: 8 float per vertice
//   attributo 0: posizione            (x, y, z)
//   attributo 1: normale              (nx, ny, nz)
//   attributo 2: coordinate texture   (u, v)      <- aggiunto nella Tappa 02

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
        send_arrays (vertices, indices);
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
    void send_arrays (const std::vector<float>& vertices, const std::vector<unsigned int>& indices)
    {
        glGenBuffers (1, &vbo);
        glBindBuffer (GL_ARRAY_BUFFER, vbo);
        glBufferData (GL_ARRAY_BUFFER,
                      vertices.size () * sizeof (float),
                      vertices.data (),
                      GL_STATIC_DRAW);

        glGenVertexArrays (1, &vao);
        glBindVertexArray (vao);

        const GLsizei stride = 8 * sizeof (float);

        // Attributo 0: posizione
        glVertexAttribPointer (0, 3, GL_FLOAT, GL_FALSE, stride, (void*) 0);
        glEnableVertexAttribArray (0);

        // Attributo 1: normale
        glVertexAttribPointer (1, 3, GL_FLOAT, GL_FALSE, stride, (void*) (3 * sizeof (float)));
        glEnableVertexAttribArray (1);

        // Attributo 2: coordinate texture
        glVertexAttribPointer (2, 2, GL_FLOAT, GL_FALSE, stride, (void*) (6 * sizeof (float)));
        glEnableVertexAttribArray (2);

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
// Le coordinate uv valgono (x, -z) / tile_size: una copia della texture copre un quadrato
// di tile_size metri e, grazie a GL_REPEAT, si ripete su tutto il terreno.
inline GPUMesh make_ground (float radius, float tile_size, unsigned int segments = 128)
{
    // centro: posizione, normale verso l'alto, uv
    std::vector<float> vertices = {0.0f, 0.0f, 0.0f,   0.0f, 1.0f, 0.0f,   0.0f, 0.0f};
    std::vector<unsigned int> indices;
    for (unsigned int i = 0; i < segments; ++i) {
        float a = 6.2831853f * (float) i / (float) segments;
        float x = radius * std::cos (a);
        float z = radius * std::sin (a);
        vertices.insert (vertices.end (), {x, 0.0f, z,   0.0f, 1.0f, 0.0f,
                                           x / tile_size, -z / tile_size});
        indices.insert (indices.end (), {0, 1 + (i + 1) % segments, 1 + i});
    }
    return GPUMesh (vertices, indices);
}

#endif
