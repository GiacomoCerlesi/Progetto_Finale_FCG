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

#include <vector>

#include "matrices.hh"
#include "mesh.hh"
#include "track.hh"



struct Station
{
    const float s;                        // posizione del centro della stazione sul tracciato
    const float platform_length = 40.0f;  // poco meno di due volte il treno (22,6 m)
    const float platform_width = 4.0f;
    const float platform_edge = 1.65f;    // distanza del bordo dall'asse del binario
    const float platform_above_rail = 0.55f;
    GPUMesh platform;

    // "tile": metri coperti da una copia della texture
    Station (const Track& track, float s, float rail_top, float tile) :
        s (s),
        platform (make_platform (track, rail_top, tile))
    {
    }

private:
    // Il rettilineo è dritto, quindi basta un parallelepipedo nel sistema di riferimento del
    // binario (track_frame: x a sinistra, y in alto, z nel verso di marcia). Come la
    // massicciata, la base scende 5 cm sotto il prato, così al bordo non resta una fessura.
    GPUMesh make_platform (const Track& track, float rail_top, float tile) const
    {
        const float bury = 0.05f;
        const float top = rail_top + platform_above_rail;
        const glm::vec3 size = {platform_width, top + bury, platform_length};
        glm::mat4 place = track_frame (track, s, 0.5f * (top - bury))
                        * fcg::translation (platform_edge + 0.5f * platform_width, 0.0f, 0.0f);

        std::vector<float> vertices;
        std::vector<unsigned int> indices;
        append_box (vertices, indices, place, size, tile);
        return GPUMesh (vertices, indices);
    }
};

#endif
