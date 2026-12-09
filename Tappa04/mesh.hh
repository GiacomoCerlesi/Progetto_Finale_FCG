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
//
// Dalla Tappa 03: generatori di un cubo e di una sfera (make_box, make_sphere).
// Dalla Tappa 04: il tipo di primitiva è un parametro (triangoli, oppure linee per il
// tracciato), con GL_TRIANGLES come valore predefinito.

#include "glad/gl.h"

#include <glm/glm.hpp>

#include <cmath>
#include <vector>



class GPUMesh
{
private:
    GLuint vbo = 0;
    GLuint ebo = 0;
    GLuint vao = 0;
    GLsizei index_count = 0;
    GLenum mode = GL_TRIANGLES; // tipo di primitiva: GL_TRIANGLES, GL_LINE_LOOP, ...

public:
    GPUMesh (const std::vector<float>& vertices, const std::vector<unsigned int>& indices,
             GLenum primitive_mode = GL_TRIANGLES)
    {
        index_count = (GLsizei) indices.size ();
        mode = primitive_mode;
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
        glDrawElements (mode, index_count, GL_UNSIGNED_INT, 0);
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



// Cubo di lato 1 centrato nell'origine (si porta alla dimensione voluta con la matrice
// di modello). Ogni faccia ha i suoi 4 vertici: in uno spigolo si incontrano tre facce con
// normali diverse, quindi i vertici non si possono condividere tra facce.
inline GPUMesh make_box ()
{
    // per ogni faccia: la normale n e un asse u sul piano della faccia;
    // il secondo asse è v = n x u, così (u, v, n) è una terna destrorsa e i vertici
    // presi nell'ordine (-u-v), (+u-v), (+u+v), (-u+v) sono antiorari visti da fuori
    const glm::vec3 faces[6][2] = {
        {{ 1, 0, 0}, { 0, 0,-1}},
        {{-1, 0, 0}, { 0, 0, 1}},
        {{ 0, 1, 0}, { 1, 0, 0}},
        {{ 0,-1, 0}, { 1, 0, 0}},
        {{ 0, 0, 1}, { 1, 0, 0}},
        {{ 0, 0,-1}, {-1, 0, 0}},
    };
    const float corners[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};

    std::vector<float> vertices;
    std::vector<unsigned int> indices;
    for (const auto& face : faces) {
        glm::vec3 n = face[0];
        glm::vec3 u = face[1];
        glm::vec3 v = glm::cross (n, u);
        unsigned int first = (unsigned int) (vertices.size () / 8);
        for (const auto& c : corners) {
            glm::vec3 p = 0.5f * (n + c[0] * u + c[1] * v);
            float tex_u = (c[0] + 1.0f) * 0.5f;
            float tex_v = (c[1] + 1.0f) * 0.5f;
            vertices.insert (vertices.end (), {p.x, p.y, p.z, n.x, n.y, n.z, tex_u, tex_v});
        }
        indices.insert (indices.end (), {first, first + 1, first + 2,
                                         first, first + 2, first + 3});
    }
    return GPUMesh (vertices, indices);
}



// Sfera di raggio 1 centrata nell'origine, divisa in "paralleli" (stacks) e "meridiani"
// (slices), come le coordinate geografiche.
// In ogni punto della sfera unitaria la normale coincide con la posizione.
// I vertici sul meridiano di partenza sono duplicati (u = 0 e u = 1), così le
// coordinate uv non saltano da 1 a 0 a metà di un triangolo.
inline GPUMesh make_sphere (unsigned int stacks = 24, unsigned int slices = 48)
{
    const float pi = 3.14159265358979f;
    std::vector<float> vertices;
    for (unsigned int i = 0; i <= stacks; ++i) {
        float theta = pi * (float) i / (float) stacks;          // 0 al polo nord, pi al polo sud
        for (unsigned int j = 0; j <= slices; ++j) {
            float phi = 2.0f * pi * (float) j / (float) slices; // giro attorno all'asse y
            glm::vec3 p = {std::sin (theta) * std::sin (phi),
                           std::cos (theta),
                           std::sin (theta) * std::cos (phi)};
            float tex_u = (float) j / (float) slices;
            float tex_v = 1.0f - (float) i / (float) stacks;
            vertices.insert (vertices.end (), {p.x, p.y, p.z, p.x, p.y, p.z, tex_u, tex_v});
        }
    }

    // ogni "riquadro" tra due paralleli e due meridiani diventa due triangoli,
    // antiorari visti da fuori: a = in alto a sinistra, b = in basso a sinistra,
    // c = in basso a destra, d = in alto a destra
    std::vector<unsigned int> indices;
    const unsigned int row = slices + 1;
    for (unsigned int i = 0; i < stacks; ++i) {
        for (unsigned int j = 0; j < slices; ++j) {
            unsigned int a = i * row + j;
            unsigned int b = a + row;
            unsigned int c = b + 1;
            unsigned int d = a + 1;
            indices.insert (indices.end (), {a, b, c, a, c, d});
        }
    }
    return GPUMesh (vertices, indices);
}

#endif
