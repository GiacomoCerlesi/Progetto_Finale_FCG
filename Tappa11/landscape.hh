#ifndef LANDSCAPE_HH
#define LANDSCAPE_HH

// Il paesaggio (dalla Tappa 11): attorno alla stazione un piccolo quartiere di otto condomini
// con i marciapiedi, due strade che lo collegano al bordo del prato e, nel resto del prato,
// campi coltivati.
//
// Tutto è descritto nel sistema di riferimento della stazione (track_frame: x verso l'esterno
// del tracciato, z nel verso di marcia) e costruito una volta all'avvio con i vertici già nel
// mondo: una mesh per ogni texture, quindi una chiamata di disegno per texture.
//
// Ogni oggetto è un parallelepipedo (append_box), che ripete la texture in metri su ogni
// faccia. Per i condomini è una sola fotografia di facciata ripetuta su tutta la superficie,
// con v verso l'alto sulle pareti: i piani partono da terra.
//
//   pianta (vista dall'alto), nel sistema della stazione:
//
//        z (verso di marcia)
//        ^                                    |      [B]
//        |                          [A]       |  strada
//        |   [binario] [stazione]             +--------------> fino al bordo
//        |                          [A]       |      [B]
//        +---------------------------------------------------> x: distanza dal binario
//            0          1,65 ... 14,4  30-42  54-61  73-87       (verso l'esterno)
//
// I campi riempiono il resto del prato, lontano da binario, quartiere e strade.

#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

#include "lit.hh"
#include "matrices.hh"
#include "mesh.hh"
#include "texture.hh"
#include "track.hh"



class Landscape
{
public:
    GPUMesh sidewalks; // i marciapiedi attorno ai condomini, già nel mondo

    // "s": posizione della stazione sul tracciato; "ground_radius": raggio del prato;
    // "sidewalk_tile": metri coperti da una copia della texture dei marciapiedi
    Landscape (const Track& track, float s, float ground_radius, const std::string& textures_dir,
               float sidewalk_tile) :
        sidewalks (make_sidewalks (track, s, sidewalk_tile))
    {
        const glm::mat4 frame = track_frame (track, s, 0.0f);

        // Condomini. Facciate di ambientCG: ogni immagine contiene 6 piani (12 la 022A); con
        // 3 m a piano, una copia della texture copre 18 m (36 m), in larghezza come in altezza.
        const struct { const char* file; float tile; } facades[] = {
            {"facade018a_color.jpg", 18.0f}, {"facade020a_color.jpg", 18.0f}, {"facade022a_color.jpg", 36.0f}};
        for (int f = 0; f < 3; ++f) {
            Builder b;
            for (const Block& k : blocks)
                if (k.facade == f)
                    b.box (frame * fcg::translation (k.x, 0.5f * k.height, k.z),
                           {k.depth, k.height, k.length}, facades[f].tile);
            add (textures_dir + facades[f].file, b);
        }

        // Il centro del prato nel sistema della stazione: serve a trovare dove le strade
        // incontrano il bordo e quali campi ci stanno dentro.
        const glm::mat4 to_station = glm::inverse (frame); // dal mondo al sistema della stazione
        const glm::vec3 center = glm::vec3 (to_station * glm::vec4 (0.0f, 0.0f, 0.0f, 1.0f));
        const float r = ground_radius - 1.0f;
        // metà della corda del bordo alla distanza d dal centro
        auto half_chord = [r] (float d) { return std::sqrt (r * r - d * d); };

        // Strade, larghe quanto una copia della texture (una carreggiata a due corsie, con le
        // linee lungo v): la via tra le due file di condomini attraversa tutto il prato, la
        // traversa parte dal suo bordo e arriva al bordo del prato. La traversa è ruotata di
        // 90°, così anche le sue linee seguono la strada.
        const float street_half = half_chord (street_x - center.x);
        const float cross_begin = street_x + 0.5f * road_width;
        const float cross_end = center.x + half_chord (cross_z - center.z);
        const Rect street = {street_x - 0.5f * road_width, street_x + 0.5f * road_width,
                             center.z - street_half, center.z + street_half};
        const Rect cross = {cross_begin, cross_end, cross_z - 0.5f * road_width, cross_z + 0.5f * road_width};
        {
            Builder b;
            b.box (frame * fcg::translation (street_x, 0.5f * flat_height, center.z),
                   {road_width, flat_height, 2.0f * street_half}, road_width);
            b.box (frame * fcg::translation (0.5f * (cross_begin + cross_end), 0.5f * flat_height, cross_z)
                       * fcg::rotation_y (90.0f),
                   {road_width, flat_height, cross_end - cross_begin}, road_width);
            add (textures_dir + "road007_color.jpg", b);
        }

        // Campi: una griglia di rettangoli separati da strisce di prato. Un campo resta solo se
        // è tutto dentro il prato e lontano da binario, quartiere (stazione compresa) e strade.
        // Il tipo viene da una formula fissa sugli indici di riga e colonna: terra arata,
        // stoppie o, una volta su cinque, niente (resta il prato). La disposizione sembra
        // casuale ma è sempre la stessa.
        Rect town = {0.0f, 0.0f, 0.0f, 0.0f};
        for (const Block& k : blocks) {
            town.x1 = std::max (town.x1, k.x + 0.5f * k.depth + sidewalk_width);
            town.z0 = std::min (town.z0, k.z - 0.5f * k.length - sidewalk_width);
            town.z1 = std::max (town.z1, k.z + 0.5f * k.length + sidewalk_width);
        }
        const Rect zones[] = {town, street, cross};

        std::vector<glm::vec2> rails; // punti del binario ogni 2 m, nel sistema della stazione
        for (float t = 0.0f; t < track.length (); t += 2.0f) {
            glm::vec3 p = glm::vec3 (to_station * glm::vec4 (track.position (t), 1.0f));
            rails.push_back ({p.x, p.z});
        }

        Builder fields[2]; // terra arata, stoppie
        const int n = (int) (2.0f * ground_radius / (field_width + field_gap)) + 1;
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j) {
                const int kind = (i * 7 + j * 11 + i * j * 3) % 5;
                if (kind == 4)
                    continue;
                const float x0 = center.x - ground_radius + i * (field_width + field_gap);
                const float z0 = center.z - ground_radius + j * (field_length + field_gap);
                const Rect field = {x0, x0 + field_width, z0, z0 + field_length};
                if (!inside (field, center, r) || field.near (rails, field_margin))
                    continue;
                if (std::any_of (std::begin (zones), std::end (zones),
                                 [&] (const Rect& z) { return field.overlaps (z, field_margin); }))
                    continue;
                fields[kind % 2].box (frame * fcg::translation (x0 + 0.5f * field_width, 0.5f * flat_height,
                                                                z0 + 0.5f * field_length),
                                      {field_width, flat_height, field_length}, field_tile);
            }
        add (textures_dir + "ground048_color.jpg", fields[0]);
        add (textures_dir + "ground104_color.jpg", fields[1]);
    }

    void draw (LitProgram& lit) const
    {
        for (size_t i = 0; i < meshes.size (); ++i)
            lit.draw (*meshes[i], fcg::identity (), materials[i]);
    }

private:
    // Un condominio, in metri: centro della pianta, profondità (lungo x), lunghezza (lungo z,
    // parallela ai binari), altezza (5-8 piani) e facciata. Due file di quattro, sfalsate di
    // mezzo passo; la prima comincia 16 m dietro l'edificio della stazione.
    struct Block { float x, z, depth, length, height; int facade; };
    static constexpr Block blocks[] = {
        {36.0f, -72.0f, 12.0f, 20.0f, 18.0f, 0},
        {36.0f, -24.0f, 12.0f, 24.0f, 15.0f, 1},
        {36.0f,  24.0f, 12.0f, 20.0f, 21.0f, 2},
        {36.0f,  72.0f, 12.0f, 22.0f, 18.0f, 1},
        {80.0f, -48.0f, 14.0f, 22.0f, 24.0f, 2},
        {80.0f,   0.0f, 14.0f, 18.0f, 18.0f, 0},
        {80.0f,  48.0f, 14.0f, 20.0f, 15.0f, 1},
        {80.0f,  96.0f, 14.0f, 20.0f, 21.0f, 0},
    };
    static constexpr float sidewalk_width = 4.0f;   // attorno a ogni condominio
    static constexpr float sidewalk_height = 0.15f; // un gradino: sopra il prato senza z-fighting

    static constexpr float road_width = 7.5f;   // una copia di Road007: due corsie
    static constexpr float street_x = 57.5f;    // la via tra le due file di condomini
    static constexpr float cross_z = -24.0f;    // la traversa, tra due condomini della seconda fila
    static constexpr float flat_height = 0.10f; // spessore di strade e campi sopra il prato

    static constexpr float field_width = 30.0f;  // lungo x
    static constexpr float field_length = 45.0f; // lungo z
    static constexpr float field_gap = 3.0f;     // striscia di prato tra due campi
    static constexpr float field_margin = 12.0f; // distanza minima da binario, quartiere e strade
    static constexpr float field_tile = 2.0f;

    // Un rettangolo della pianta, nel sistema della stazione
    struct Rect
    {
        float x0, x1, z0, z1;

        bool overlaps (const Rect& o, float margin) const
        {
            return x0 - margin < o.x1 && x1 + margin > o.x0 && z0 - margin < o.z1 && z1 + margin > o.z0;
        }
        bool near (const std::vector<glm::vec2>& points, float margin) const
        {
            return std::any_of (points.begin (), points.end (), [&] (const glm::vec2& p) {
                return p.x > x0 - margin && p.x < x1 + margin && p.y > z0 - margin && p.y < z1 + margin; });
        }
    };

    // il rettangolo sta tutto nel cerchio se ci stanno i suoi quattro angoli
    static bool inside (const Rect& q, glm::vec3 center, float r)
    {
        for (float x : {q.x0, q.x1})
            for (float z : {q.z0, q.z1})
                if (glm::length (glm::vec2 (x - center.x, z - center.z)) > r)
                    return false;
        return true;
    }

    // vertici e indici di una mesh in costruzione
    struct Builder
    {
        std::vector<float> vertices;
        std::vector<unsigned int> indices;

        void box (const glm::mat4& place, glm::vec3 size, float tile)
        {
            append_box (vertices, indices, place, size, tile);
        }
    };

    // una mesh con la sua texture: superfici opache, quasi senza riflessi
    void add (const std::string& texture_file, const Builder& b)
    {
        meshes.push_back (std::make_unique<GPUMesh> (b.vertices, b.indices));
        textures.push_back (std::make_unique<Texture> (texture_file));
        Material m;
        m.texture = textures.back ().get ();
        m.specular = {0.05f, 0.05f, 0.05f};
        m.shininess = 16.0f;
        materials.push_back (m);
    }

    static GPUMesh make_sidewalks (const Track& track, float s, float tile)
    {
        Builder b;
        const glm::mat4 frame = track_frame (track, s, 0.0f);
        for (const Block& k : blocks)
            b.box (frame * fcg::translation (k.x, 0.5f * sidewalk_height, k.z),
                   {k.depth + 2.0f * sidewalk_width, sidewalk_height, k.length + 2.0f * sidewalk_width}, tile);
        return GPUMesh (b.vertices, b.indices);
    }

    // GPUMesh e Texture non si copiano né si spostano: nei vettori stanno dietro puntatori
    std::vector<std::unique_ptr<Texture>> textures;
    std::vector<std::unique_ptr<GPUMesh>> meshes;
    std::vector<Material> materials;
};

#endif
