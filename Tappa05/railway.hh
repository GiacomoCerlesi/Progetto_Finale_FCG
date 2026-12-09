#ifndef RAILWAY_HH
#define RAILWAY_HH

// Il binario (dalla Tappa 05): massicciata, traversine e rotaie lungo il tracciato.
// Tutte le misure sono in metri e in scala reale, come la massicciata della Tappa 04
// (le rotaie hanno lo scartamento normale europeo, 1,435 m).
//
//   sezione trasversale (vista nella direzione di marcia), quote dal prato:
//
//                    rotaia             rotaia
//                     _I_                _I_          <- 0,65  cima delle rotaie
//         +==========================================+  <- 0,50  cima della traversina
//        /|              traversina (2,6 m)          |\  <- 0,35  cima della massicciata
//       / +------------------------------------------+ \ <- 0,30  base della traversina
//      /                   massicciata                  \    (pietrisco)
//   --+--------------------------------------------------+-- <- 0  prato
//
// La massicciata, le rotaie e le traversine sono tutte geometria FISSA: si calcolano una
// volta sola all'avvio, già nelle coordinate del mondo, e si disegnano con la matrice di
// modello identità.

#include <glm/glm.hpp>

#include <cmath>
#include <vector>

#include "mesh.hh"
#include "track.hh"



struct RailwayProfile
{
    // massicciata (Tappa 04): trapezio
    float ballast_top_half_width = 1.7f;    // metà della larghezza in cima (3,4 m)
    float ballast_bottom_half_width = 2.4f; // metà della larghezza alla base (4,8 m)
    float ballast_height = 0.35f;           // altezza sopra il prato
    float ballast_bury = 0.05f;             // quanto la base scende sotto il prato

    // traversine
    float sleeper_length = 2.6f;   // trasversale al binario
    float sleeper_width = 0.24f;   // nella direzione di marcia
    float sleeper_height = 0.20f;
    float sleeper_sink = 0.05f;    // quanto la traversina affonda nel pietrisco
    float sleeper_spacing = 0.6f;  // distanza (circa) tra due traversine consecutive

    // rotaie
    float gauge = 1.435f;          // scartamento: distanza tra i bordi interni dei funghi
    float rail_height = 0.15f;

    float sleeper_top () const
    {
        return ballast_height - sleeper_sink + sleeper_height;
    }

    float rail_top () const
    {
        return sleeper_top () + rail_height;
    }
};



// Sezione della massicciata: il trapezio della Tappa 04, da sinistra a destra passando per
// la cima. La base parte poco sotto il prato, così tra massicciata e prato non resta
// nessuna fessura.
inline std::vector<glm::vec2> ballast_section (const RailwayProfile& p)
{
    return {
        {-p.ballast_bottom_half_width, -p.ballast_bury},
        {-p.ballast_top_half_width,     p.ballast_height},
        { p.ballast_top_half_width,     p.ballast_height},
        { p.ballast_bottom_half_width, -p.ballast_bury},
    };
}



// Sezione di una rotaia: un doppio T semplificato (piede largo che poggia sulla
// traversina, anima sottile, fungo su cui corrono le ruote), con le proporzioni di una
// rotaia vera (alta 15 cm, fungo largo 7 cm, piede largo 15 cm).
// "center" è lo spostamento laterale dell'asse della rotaia. La sezione è chiusa (l'ultimo
// punto ripete il primo): anche il lato inferiore del piede diventa una faccia, così la
// rotaia non è "vuota" se la si guarda da sotto.
//
//            +-----+              <- fungo
//            +-+ +-+
//              | |                <- anima
//        +-----+ +-----+          <- piede
//        +-------------+
inline std::vector<glm::vec2> rail_section (const RailwayProfile& p, float center)
{
    const float h = p.rail_height;
    const float base = p.sleeper_top ();
    // metà larghezza e quota (dalla base della rotaia) dei punti di metà sinistra,
    // dal basso verso l'alto; la metà destra è simmetrica
    const glm::vec2 left[6] = {
        {0.075f, 0.00f},       // piede, spigolo in basso
        {0.075f, 0.02f},       // piede, spigolo in alto
        {0.010f, 0.02f},       // attacco dell'anima
        {0.010f, h - 0.04f},   // attacco del fungo
        {0.035f, h - 0.04f},   // fungo, spigolo in basso
        {0.035f, h},           // fungo, spigolo in alto
    };
    std::vector<glm::vec2> section;
    for (int j = 0; j < 6; ++j)             // metà sinistra, salendo
        section.push_back ({center - left[j].x, base + left[j].y});
    for (int j = 5; j >= 0; --j)            // metà destra, scendendo
        section.push_back ({center + left[j].x, base + left[j].y});
    section.push_back (section.front ());   // chiude il contorno (faccia inferiore)
    return section;
}



// Le traversine: un parallelepipedo ogni "sleeper_spacing" metri, perpendicolare alla
// direzione di marcia, tutti riuniti in un'unica mesh.
// Per ogni traversina la matrice "place" ha come colonne gli assi del sistema locale del
// tracciato in quel punto (sinistra, alto, direzione di marcia) e come ultima colonna il
// centro della traversina: è una rotazione seguita da una traslazione.
// x = sinistra e non destra: con le colonne (destra, alto, avanti) il determinante sarebbe
// -1, cioè una riflessione (destra x alto = indietro), che specchia gli oggetti e inverte
// l'ordine dei loro vertici. Con (sinistra, alto, avanti) la terna è destrorsa:
// sinistra x alto = avanti.
// Come per la texture della massicciata, il passo è ritoccato perché nel giro ci stia un
// numero intero di traversine: altrimenti nel punto di chiusura due traversine sarebbero
// troppo vicine o troppo lontane.
inline GPUMesh make_sleepers (const Track& track, const RailwayProfile& p, float tile)
{
    const float length = track.length ();
    const int count = std::max (1, (int) std::round (length / p.sleeper_spacing));
    const float center_y = p.ballast_height - p.sleeper_sink + 0.5f * p.sleeper_height;
    const glm::vec3 size = {p.sleeper_length, p.sleeper_height, p.sleeper_width};

    std::vector<float> vertices;
    std::vector<unsigned int> indices;
    for (int k = 0; k < count; ++k) {
        float s = length * (float) k / (float) count;
        glm::vec3 c = track.position (s);
        glm::vec3 t = track.tangent (s);
        glm::vec3 left = {t.z, 0.0f, -t.x};
        glm::mat4 place (glm::vec4 (left, 0.0f),
                         glm::vec4 (0.0f, 1.0f, 0.0f, 0.0f),
                         glm::vec4 (t, 0.0f),
                         glm::vec4 (c.x, center_y, c.z, 1.0f));
        // ogni traversina prende un pezzo diverso della texture: la parte frazionaria di
        // k * 0,618 (sezione aurea) si sparpaglia in [0, 1) senza ripetersi a breve distanza
        float offset = std::fmod ((float) k * 0.618f, 1.0f);
        append_box (vertices, indices, place, size, tile, {0.0f, offset});
    }
    return GPUMesh (vertices, indices);
}



// Le quattro mesh del binario, costruite una volta sola a partire dal tracciato.
struct Railway
{
    RailwayProfile profile;
    GPUMesh ballast;
    GPUMesh sleepers;
    GPUMesh left_rail;
    GPUMesh right_rail;

    // "rail_step" più fitto della massicciata: la rotaia è sottile e sul suo fungo lucido
    // un poligono troppo lungo si noterebbe nelle curve
    Railway (const Track& track, float ballast_tile, float wood_tile, float rail_step = 0.25f) :
        ballast (make_sweep (track, ballast_section (profile), 0.5f, ballast_tile)),
        sleepers (make_sleepers (track, profile, wood_tile)),
        left_rail (make_sweep (track, rail_section (profile, -rail_axis (profile)), rail_step)),
        right_rail (make_sweep (track, rail_section (profile, rail_axis (profile)), rail_step))
    {
    }

private:
    // distanza dell'asse di una rotaia dall'asse del binario: mezzo scartamento più mezzo
    // fungo, perché lo scartamento si misura tra i bordi interni dei funghi
    static float rail_axis (const RailwayProfile& p)
    {
        return 0.5f * p.gauge + 0.035f;
    }
};

#endif
