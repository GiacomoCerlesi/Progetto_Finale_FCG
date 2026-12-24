#ifndef MESH_HH
#define MESH_HH

// Mesh sulla GPU (dalla classe GPUMesh del Lab07).
// Differenza: i vertici non arrivano da un file .off ma sono generati nel codice,
// quindi il costruttore riceve direttamente gli array di vertici e indici.
//
// Formato dei vertici: 8 float per vertice
//   attributo 0: posizione            (x, y, z)
//   attributo 1: normale              (nx, ny, nz)  <- aggiunto nella Tappa 03
//   attributo 2: coordinate texture   (u, v)        <- aggiunto nella Tappa 02
//
// Dalla Tappa 03: generatori di un cubo e di una sfera (make_box, make_sphere).
// Dalla Tappa 05: make_box diventa append_box, che aggiunge un parallelepipedo già
// posizionato a una mesh esistente (per le traversine).
// Dalla Tappa 04: il tipo di primitiva è un parametro (triangoli, oppure linee per il
// tracciato), con GL_TRIANGLES come valore predefinito.
// Dalla Tappa 11: append_cone, un cono a facce piane (la chioma degli alberi).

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
    GLenum mode = GL_TRIANGLES; // tipo di primitiva: GL_TRIANGLES, GL_LINE_STRIP, ...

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



// Parallelepipedo (dalla Tappa 05; nella Tappa 03 era make_box, il cubo di prova).
// Invece di creare una mesh a sé, AGGIUNGE i suoi vertici e indici a due array esistenti:
// così molti parallelepipedi (le traversine) finiscono in un'unica mesh, che si disegna con
// una sola chiamata.
// - "size": le dimensioni lungo i tre assi locali (x, y, z);
// - "place": rotazione + traslazione che porta il parallelepipedo nel mondo. Siccome non
//   contiene scale, le normali si trasformano con la sua stessa parte 3x3 (per una
//   rotazione l'inversa trasposta coincide con la matrice);
// - "tile": metri coperti da una copia della texture; "uv_offset": spostamento delle
//   coordinate texture, per non dare a tutti i parallelepipedi lo stesso disegno.
// Ogni faccia ha i suoi 4 vertici: in uno spigolo si incontrano tre facce con normali
// diverse, quindi i vertici non si possono condividere tra facce.
inline void append_box (std::vector<float>& vertices, std::vector<unsigned int>& indices,
                        const glm::mat4& place, glm::vec3 size,
                        float tile = 1.0f, glm::vec2 uv_offset = {0.0f, 0.0f})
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
    const glm::mat3 rotation = glm::mat3 (place);

    for (const auto& face : faces) {
        glm::vec3 n = face[0];
        glm::vec3 u = face[1];
        glm::vec3 v = glm::cross (n, u);
        // lunghezza dei due lati della faccia, in metri
        float u_size = glm::dot (glm::abs (u), size);
        float v_size = glm::dot (glm::abs (v), size);
        glm::vec3 world_n = rotation * n;
        unsigned int first = (unsigned int) (vertices.size () / 8);
        for (const auto& c : corners) {
            glm::vec3 local = 0.5f * (n + c[0] * u + c[1] * v) * size;
            glm::vec3 p = glm::vec3 (place * glm::vec4 (local, 1.0f));
            float tex_u = uv_offset.x + (c[0] + 1.0f) * 0.5f * u_size / tile;
            float tex_v = uv_offset.y + (c[1] + 1.0f) * 0.5f * v_size / tile;
            vertices.insert (vertices.end (), {p.x, p.y, p.z,
                                               world_n.x, world_n.y, world_n.z,
                                               tex_u, tex_v});
        }
        indices.insert (indices.end (), {first, first + 1, first + 2,
                                         first, first + 2, first + 3});
    }
}

// Aggiunge un cono di "sides" facce: base di raggio "radius" a y = 0 e punta a y = height, nel
// sistema di "place". Come nel parallelepipedo, ogni faccia laterale ha i suoi vertici e la sua
// normale: con poche facce il cono resta sfaccettato, come gli alberi dei primi simulatori. La
// base è piana, quindi i suoi vertici, tutti con la stessa normale, sono condivisi. Le normali
// si calcolano dai vertici già nel mondo, così sono giuste per qualunque "place". La texture si
// ripete in metri: u lungo il lato della base, v verso la punta.
inline void append_cone (std::vector<float>& vertices, std::vector<unsigned int>& indices,
                         const glm::mat4& place, float radius, float height, int sides, float tile = 1.0f)
{
    const float pi = 3.14159265358979f;
    auto world = [&] (glm::vec3 p) { return glm::vec3 (place * glm::vec4 (p, 1.0f)); };
    auto add_vertex = [&] (glm::vec3 w, glm::vec3 n, glm::vec2 uv) {
        vertices.insert (vertices.end (), {w.x, w.y, w.z, n.x, n.y, n.z, uv.x / tile, uv.y / tile});
    };
    // i punti della base girano da +x verso -z: visto da fuori, (b[i], b[i+1], punta) è antiorario
    auto base = [&] (int i) {
        const float a = 2.0f * pi * (float) i / (float) sides;
        return glm::vec3 (radius * std::cos (a), 0.0f, -radius * std::sin (a));
    };
    const glm::vec3 apex = world ({0.0f, height, 0.0f});
    const float edge = 2.0f * radius * std::sin (pi / (float) sides); // lato della base
    const float inner = radius * std::cos (pi / (float) sides);       // dal centro a metà di un lato
    const float slant = std::sqrt (height * height + inner * inner);  // altezza di una faccia

    for (int i = 0; i < sides; ++i) {
        const glm::vec3 b0 = world (base (i)), b1 = world (base (i + 1));
        const glm::vec3 n = glm::normalize (glm::cross (b1 - b0, apex - b0));
        const unsigned int first = (unsigned int) (vertices.size () / 8);
        add_vertex (b0, n, {0.0f, 0.0f});
        add_vertex (b1, n, {edge, 0.0f});
        add_vertex (apex, n, {0.5f * edge, slant});
        indices.insert (indices.end (), {first, first + 1, first + 2});
    }

    // la base, rivolta verso il basso (si vede guardando l'albero da sotto): un ventaglio di
    // triangoli attorno al centro, con i vertici condivisi
    const glm::vec3 center = world (glm::vec3 (0.0f));
    const glm::vec3 down = glm::normalize (glm::cross (world (base (1)) - center, world (base (0)) - center));
    const unsigned int first = (unsigned int) (vertices.size () / 8);
    add_vertex (center, down, {0.0f, 0.0f});
    for (int i = 0; i < sides; ++i) {
        const glm::vec3 b = base (i);
        add_vertex (world (b), down, {b.x, b.z});
        const unsigned int next = (unsigned int) ((i + 1) % sides);
        indices.insert (indices.end (), {first, first + 1 + next, first + 1 + (unsigned int) i});
    }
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
