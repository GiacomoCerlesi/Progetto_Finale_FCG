#ifndef STATION_HH
#define STATION_HH

// La stazione (dalla Tappa 10): una fermata di campagna a metà del rettilineo sud, dove il
// treno parte fermo. Sta sul lato esterno del tracciato, cioè a sinistra nel verso di marcia:
// lo stesso lato del posto di guida (Tappa 09).
//
// Sottotappa 10/1: la banchina, un parallelepipedo di calcestruzzo lungo il binario, con le
// misure delle banchine italiane: 55 cm sopra il piano del ferro (la cima delle rotaie) e il
// bordo a 1,65 m dall'asse del binario. Il treno è largo 2,9 m: tra fiancata e banchina
// restano circa 20 cm.
//
// Sottotappa 10/2: il fabbricato viaggiatori, dal modello "Fermata Galdo" (vedi la relazione).
// Del modello carico solo l'edificio: terreno, recinzione e annessi restano fuori. La banchina
// è alta 1,20 m sul prato, quindi l'edificio poggia su un basamento di calcestruzzo alla stessa
// quota, attaccato al bordo interno della banchina: la porta è al livello di chi scende dal
// treno. Il basamento fa parte della stessa mesh della banchina.
//
//   sezione trasversale (vista nel verso di marcia), quote dal prato:
//
//           banchina (4 m)
//   +---------------------------+                              <- 1,20  rotaie + 0,55
//   |                           |       _I_     _I_            <- 0,65  cima delle rotaie
//   |                           |  ____/___________\____       massicciata
//  -+---------------------------+--------------------------    <- 0     prato
//                               |<- 1,65 m ->|
//                                            asse del binario

#include <glm/glm.hpp>

#include <string>
#include <vector>

#include "matrices.hh"
#include "mesh.hh"
#include "model.hh"
#include "track.hh"



struct Station
{
    const float s;                        // posizione del centro della stazione sul tracciato
    const float platform_length = 40.0f;  // poco meno di due volte il treno (22,6 m)
    const float platform_width = 4.0f;
    const float platform_edge = 1.65f;    // distanza del bordo dall'asse del binario
    const float platform_above_rail = 0.55f;

    // Fabbricato viaggiatori (10/2), misure lette dal modello, in metri. Nel file l'edificio
    // è ruotato di 8 gradi rispetto agli assi (le sue pareti sono a 82 gradi): prima di tutto
    // lo raddrizzo con R_y(8). Raddrizzato, il corpo va da x = 0,61 a 13,27 e da z = -4,62
    // (lo zoccolo della facciata con la porta, quella sul binario) a 3,62.
    const float building_rotation = 8.0f; // gradi
    const float building_center_x = 6.94f;
    const float building_front_z = -4.62f;
    const float building_length = 12.66f;
    const float building_depth = 8.24f;
    const float plinth_margin = 0.5f; // basamento più largo dell'edificio, sui tre lati liberi

    GPUMesh platform; // banchina e basamento dell'edificio
    Model building;
    glm::mat4 building_place;

    // "tile": metri coperti da una copia della texture
    Station (const Track& track, float s, float rail_top, float tile, const std::string& building_file) :
        s (s),
        platform (make_platform (track, rail_top, tile)),
        building (building_file, {"galdo_bake:terreno", "galdo_bake:recinzione", "galdo_bake:forno"})
    {
        // Nel sistema del binario (x a sinistra, z nel verso di marcia) l'edificio, una volta
        // raddrizzato, va girato di 90 gradi: la sua -z (la facciata) deve guardare il binario,
        // cioè verso -x, e il lato lungo diventa parallelo ai binari. Quindi: raddrizzo, centro
        // lungo x, giro, porto la facciata sul bordo interno della banchina, alla sua quota
        // (1 cm sopra il basamento, perché il pavimento dell'edificio non si sovrapponga alla
        // sua cima).
        float back = platform_edge + platform_width;
        building_place = track_frame (track, s, platform_top (rail_top) + 0.01f)
                       * fcg::translation (back - building_front_z, 0.0f, 0.0f)
                       * fcg::rotation_y (90.0f)
                       * fcg::translation (-building_center_x, 0.0f, 0.0f)
                       * fcg::rotation_y (building_rotation);
    }

private:
    float platform_top (float rail_top) const
    {
        return rail_top + platform_above_rail;
    }

    // Il rettilineo è dritto, quindi basta un parallelepipedo nel sistema di riferimento del
    // binario (track_frame: x a sinistra, y in alto, z nel verso di marcia). Come la
    // massicciata, la base scende 5 cm sotto il prato, così al bordo non resta una fessura.
    // Il basamento (10/2) è un secondo parallelepipedo, subito dietro la banchina.
    GPUMesh make_platform (const Track& track, float rail_top, float tile) const
    {
        const float bury = 0.05f;
        const float height = platform_top (rail_top) + bury;
        const glm::mat4 frame = track_frame (track, s, 0.5f * (platform_top (rail_top) - bury));
        const float back = platform_edge + platform_width;
        const float plinth_depth = building_depth + plinth_margin;

        std::vector<float> vertices;
        std::vector<unsigned int> indices;
        append_box (vertices, indices, frame * fcg::translation (back - 0.5f * platform_width, 0.0f, 0.0f),
                    {platform_width, height, platform_length}, tile);
        append_box (vertices, indices, frame * fcg::translation (back + 0.5f * plinth_depth, 0.0f, 0.0f),
                    {plinth_depth, height, building_length + 2.0f * plinth_margin}, tile);
        return GPUMesh (vertices, indices);
    }
};

#endif
