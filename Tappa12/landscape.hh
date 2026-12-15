#ifndef LANDSCAPE_HH
#define LANDSCAPE_HH

// Il paesaggio (dalla Tappa 11): attorno alla stazione un piccolo quartiere di otto condomini
// con i marciapiedi, due strade che lo collegano al bordo del prato, nel resto del prato
// campi coltivati e, negli spazi liberi, alberi: filari lungo le strade e boschetti.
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
// I campi riempiono il resto del prato, lontano da binario, quartiere e strade. Gli alberi sono
// abeti essenziali, come quelli dei primi simulatori di guida: un tronco (append_box) e una
// chioma a cono di poche facce (append_cone).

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

        // le zone già occupate, per gli alberi: stazione, condomini con i marciapiedi, strade e campi
        std::vector<Rect> taken = {station_area, street, cross};
        for (const Block& k : blocks)
            taken.push_back ({k.x - 0.5f * k.depth - sidewalk_width, k.x + 0.5f * k.depth + sidewalk_width,
                              k.z - 0.5f * k.length - sidewalk_width, k.z + 0.5f * k.length + sidewalk_width});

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
                taken.push_back (field);
            }
        add (textures_dir + "ground048_color.jpg", fields[0]);
        add (textures_dir + "ground104_color.jpg", fields[1]);

        // Alberi. Un punto è libero se sta dentro il prato, lontano dal binario e a più di
        // "margin" dalle zone occupate, alberi già piantati compresi.
        auto is_free = [&] (glm::vec2 p, float margin) {
            const Rect spot = {p.x, p.x, p.y, p.y};
            return glm::length (p - glm::vec2 (center.x, center.z)) < r - margin
                && !spot.near (rails, tree_rail_margin)
                && std::none_of (taken.begin (), taken.end (),
                                 [&] (const Rect& q) { return spot.overlaps (q, margin); });
        };
        std::vector<glm::vec2> spots;
        auto plant = [&] (glm::vec2 p) {
            if (is_free (p, tree_margin)) {
                spots.push_back (p);
                taken.push_back ({p.x, p.x, p.y, p.y});
            }
        };
        // filari sui due lati di ogni strada; quelli della traversa partono un passo dopo la
        // via, così all'incrocio non si sovrappongono
        for (float side : {-1.0f, 1.0f}) {
            const float offset = side * (0.5f * road_width + row_offset);
            for (float z = street.z0; z <= street.z1; z += row_step)
                plant ({street_x + offset, z});
            for (float x = cross_begin + row_step; x <= cross_end; x += row_step)
                plant ({x, cross_z + offset});
        }
        // boschetti negli spazi rimasti vuoti: i centri stanno su una griglia, uno su tre è
        // saltato perché i boschetti non sembrino in fila. Gli alberi di un boschetto sono
        // disposti a spirale con passo angolare aureo, che riempie il cerchio in modo uniforme
        // senza sovrapporli.
        const int m = (int) (2.0f * ground_radius / grove_step) + 1;
        for (int c = 0; c < m * m; ++c) {
            if (hash01 ((unsigned int) c + 5000u) < 1.0f / 3.0f)
                continue;
            const glm::vec2 g = glm::vec2 (center.x, center.z) - ground_radius
                              + grove_step * glm::vec2 ((float) (c % m), (float) (c / m));
            if (!is_free (g, grove_radius))
                continue;
            for (int i = 0; i < grove_size; ++i) {
                const float ai = golden_angle * (float) i;
                plant (g + grove_spacing * std::sqrt ((float) i) * glm::vec2 (std::cos (ai), std::sin (ai)));
            }
        }
        // ogni albero ha altezza e rotazione proprie, da un numero pseudo-casuale fisso
        Builder canopies, trunks;
        for (size_t k = 0; k < spots.size (); ++k) {
            const float scale = 0.8f + 0.5f * hash01 ((unsigned int) k);
            const glm::mat4 place = frame * fcg::translation (spots[k].x, 0.0f, spots[k].y)
                                  * fcg::rotation_y (360.0f * hash01 ((unsigned int) k + 1000u))
                                  * fcg::scaling (scale);
            trunks.box (place * fcg::translation (0.0f, 0.5f * trunk_height, 0.0f),
                        {trunk_width, trunk_height, trunk_width}, 1.0f);
            canopies.cone (place * fcg::translation (0.0f, canopy_base, 0.0f), canopy_radius, canopy_height,
                           canopy_sides, 2.0f);
        }
        add (textures_dir + "bark014_color.jpg", trunks);
        add (textures_dir + "moss004_color.jpg", canopies);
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

    // Un abete, in metri, prima della scala casuale (0,8-1,3): tronco quadrato e chioma a cono
    // di 8 facce che parte poco sotto la cima del tronco.
    static constexpr float trunk_width = 0.35f;
    static constexpr float trunk_height = 2.0f;
    static constexpr float canopy_base = 1.6f;
    static constexpr float canopy_radius = 2.0f;
    static constexpr float canopy_height = 7.5f;
    static constexpr int canopy_sides = 8;

    static constexpr float tree_margin = 3.0f;       // da strade, campi, condomini e altri alberi
    static constexpr float tree_rail_margin = 8.0f;  // dal binario
    static constexpr float row_offset = 3.5f;        // filari: distanza dal bordo della strada
    static constexpr float row_step = 15.0f;         // filari: distanza tra due alberi
    static constexpr float grove_step = 40.0f;       // boschetti: passo della griglia dei centri
    static constexpr float grove_radius = 12.0f;     // boschetti: spazio libero attorno al centro
    static constexpr int grove_size = 9;             // boschetti: alberi per boschetto
    static constexpr float grove_spacing = 3.2f;     // boschetti: passo della spirale
    static constexpr float golden_angle = 2.39996323f; // 137,5° in radianti

    // numero pseudo-casuale in [0, 1) da un intero, uguale su ogni sistema
    static float hash01 (unsigned int k)
    {
        k *= 2654435761u;
        k ^= k >> 16;
        return (float) (k % 10000u) / 10000.0f;
    }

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

    // la stazione nel suo sistema di riferimento: banchina ed edificio viaggiatori
    static constexpr Rect station_area = {0.0f, 15.0f, -20.0f, 20.0f};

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
        void cone (const glm::mat4& place, float radius, float height, int sides, float tile)
        {
            append_cone (vertices, indices, place, radius, height, sides, tile);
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
