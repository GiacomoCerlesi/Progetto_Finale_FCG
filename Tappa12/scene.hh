#ifndef SCENE_HH
#define SCENE_HH

// La scena: cosa c'è nel mondo e come si disegna.
//
// Contenuto:
// - il prato, illuminato dal sole (Tappa 03);
// - il sole nel cielo, che è anche la sorgente di luce (Tappa 03);
// - dalla sottotappa 4/1, il tracciato: la curva a fagiolo disegnata come linea guida sul
//   prato, e i suoi punti di controllo segnati da piccole sfere;
// - dalla sottotappa 4/2, la massicciata di pietrisco lungo la curva. Linea guida e punti
//   di controllo diventano "guide" che si mostrano e nascondono con il tasto G.
// - dalla Tappa 05, il binario: sulla massicciata poggiano le traversine di legno e sulle
//   traversine le due rotaie d'acciaio (railway.hh);
// - dalla Tappa 06, il treno: un'automotrice diesel ispirata all'ALn 663, letta da un
//   modello glTF scaricato (model.hh);
// - dalla Tappa 07, il treno percorre il tracciato (train.hh), partendo da metà del
//   rettilineo sud, dove andrà la stazione; dalla Tappa 08 è guidato dall'utente, con la
//   velocità scritta in basso a sinistra (stb_easy_font);
// - dalla Tappa 09, le camere del treno: dalla cabina di guida e all'inseguimento;
// - dalla Tappa 10, la stazione (station.hh) a metà del rettilineo sud: dalla sottotappa
//   10/1 la banchina di calcestruzzo, dalla 10/2 il fabbricato viaggiatori (modello glTF),
//   dalla 10/3 la linea gialla e il cartello con il nome, dalla 10/4 le porte del treno;
// - dalla Tappa 11, il paesaggio: otto condomini con i marciapiedi dietro la stazione, due
//   strade, i campi coltivati e gli alberi (landscape.hh).
// - dalla Tappa 12, il banco di manovra nelle due cabine del treno, con il tachimetro (cab.hh);
//   dalla sottotappa 12/2 il suono del treno: motore, freni e tromba (sound.hh).
// I solidi di prova della sottotappa 3/3 sono stati tolti: avevano solo il compito di
// verificare l'illuminazione.

#include "glad/gl.h"

#include <stb_easy_font.h>

#include <glm/glm.hpp>

#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "cab.hh"
#include "camera.hh"
#include "flat.hh"
#include "landscape.hh"
#include "lit.hh"
#include "matrices.hh"
#include "mesh.hh"
#include "model.hh"
#include "railway.hh"
#include "setup.hh"
#include "sound.hh"
#include "station.hh"
#include "sun.hh"
#include "texture.hh"
#include "track.hh"
#include "train.hh"



class Scene
{
public:
    Camera camera;

    const float ground_radius = 300.0f; // raggio del terreno (un disco), in metri
    const float grass_tile_size = 4.0f; // lato coperto da una copia della texture, in metri
    const glm::vec3 sky_color = {0.53f, 0.75f, 0.92f};

    const glm::vec3 track_line_color = {1.00f, 0.95f, 0.20f}; // giallo: ben visibile sul verde
    const float marker_radius = 0.8f;                         // sfere sui punti di controllo

    // guide del tracciato (linea e punti di controllo): nascoste all'avvio, tasto G
    bool show_guides = false;

private:
    LitProgram lit;
    FlatProgram flat;
    Sun sun;

    Texture grass;
    GPUMesh ground;

    Track track;
    Texture rocks;
    Texture wood;
    Railway railway;
    Texture concrete;
    Texture station_sign;
    Station station;
    Landscape landscape;
public:
    Train train; // pubblico come camera: riceve i comandi di guida (dalla Tappa 08)
    TrainSound sound; // pubblico: riceve tromba e muto dall'input (dalla 12/2)
private:
    DriverDesk desk; // banco di manovra (dalla Tappa 12)
    GPUMesh track_line;
    GPUMesh marker;

    // scritta della velocità: si ricostruisce solo quando il testo cambia
    std::string speed_text;
    std::unique_ptr<GPUMesh> speed_mesh;
    const glm::vec3 speed_text_color = {1.0f, 1.0f, 1.0f};

    // il prato riflette pochissimo: l'erba è un materiale opaco
    Material grass_material;
    Material marker_material;
    // pietrisco: opaco, con un riflesso appena accennato
    Material ballast_material;
    // legno delle traversine: opaco
    Material sleeper_material;
    // acciaio delle rotaie: scuro, con un riflesso netto
    Material rail_material;
    // calcestruzzo della banchina: opaco
    Material platform_material;
    // vernice della linea gialla e del cartello: opache
    Material safety_line_material;
    Material sign_material;

public:
    Scene (unsigned int width, unsigned int height) :
        camera (width, height),
        grass (resources_dir + "textures/grass004_color.jpg"),
        ground (make_ground (ground_radius, grass_tile_size)),
        rocks (resources_dir + "textures/rocks006_color.jpg"),
        wood (resources_dir + "textures/wood062_color.jpg"),
        // pietrisco ripetuto circa ogni 1,5 m; una copia del legno lunga quanto una traversina
        railway (track, 1.5f, 2.6f),
        concrete (resources_dir + "textures/concrete034_color.jpg"),
        station_sign (resources_dir + "textures/cartello_castellarquato.png"),
        // a metà del rettilineo sud: il tracciato parte dall'estremità est (s = 0) e il
        // rettilineo sud è a tre quarti del giro. Una copia del calcestruzzo ogni 2 m.
        station (track, 0.75f * track.length (), railway.profile.rail_top (), 2.0f,
                 resources_dir + "models/fermata/scene.gltf"),
        landscape (track, station.s, ground_radius, resources_dir + "textures/", 2.0f),
        train (resources_dir + "models/aln663/scene.gltf", track),
        sound (resources_dir + "sounds/"),
        desk (resources_dir + "textures/"),
        // la linea guida corre sull'asse del binario, appena sopra le traversine
        track_line (make_track_line (track, 0.5f, railway.profile.sleeper_top () + 0.05f)),
        marker (make_sphere ())
    {
        grass_material.texture = &grass;
        grass_material.specular = {0.05f, 0.05f, 0.05f};
        grass_material.shininess = 8.0f;

        marker_material.color = {0.90f, 0.45f, 0.10f}; // arancione
        marker_material.specular = {0.30f, 0.30f, 0.30f};
        marker_material.shininess = 32.0f;

        ballast_material.texture = &rocks;
        ballast_material.specular = {0.08f, 0.08f, 0.08f};
        ballast_material.shininess = 16.0f;

        sleeper_material.texture = &wood;
        sleeper_material.specular = {0.05f, 0.05f, 0.05f};
        sleeper_material.shininess = 8.0f;

        rail_material.color = {0.36f, 0.33f, 0.31f};    // acciaio un po' arrugginito
        rail_material.specular = {0.60f, 0.60f, 0.60f};
        rail_material.shininess = 64.0f;

        platform_material.texture = &concrete;
        platform_material.specular = {0.08f, 0.08f, 0.08f};
        platform_material.shininess = 16.0f;

        safety_line_material.color = {0.95f, 0.78f, 0.10f};
        sign_material.texture = &station_sign;

        // il treno parte fermo in stazione, centrato sulla banchina, dove può aprire le porte
        train.s = station.s;
        train.platform_begin = station.s - 0.5f * station.platform_length;
        train.platform_end = station.s + 0.5f * station.platform_length;

        glClearColor (sky_color.r, sky_color.g, sky_color.b, 1.0f);
    }

    // avanza di un frame: treno e camera (dalla Tappa 07). Il treno va aggiornato prima:
    // altrimenti le camere del treno resterebbero indietro di un frame (35 cm a 75 km/h) e la
    // cabina tremolerebbe attorno all'occhio (Tappa 09).
    void update (float dt)
    {
        train.update (dt, track, railway.profile.rail_top ());
        camera.follow (train.cab (), train.middle ());
        camera.move (dt);
        sound.update (dt, train, camera); // dopo treno e camera: posizioni di questo frame
    }

    void draw ()
    {
        // il colore di sfondo è il cielo
        glClear (GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        const glm::vec3 eye = camera.eye ();

        // 1) oggetti opachi, illuminati dal sole: camera e luce si inviano una volta sola
        lit.begin (camera.vp, eye, sun.light ());

        // il terreno è già nella sua posizione: matrice di modello identità
        lit.draw (ground, fcg::identity (), grass_material);

        // il binario: i vertici di massicciata, traversine e rotaie sono già nel mondo
        lit.draw (railway.ballast, fcg::identity (), ballast_material);
        lit.draw (railway.sleepers, fcg::identity (), sleeper_material);
        lit.draw (railway.left_rail, fcg::identity (), rail_material);
        lit.draw (railway.right_rail, fcg::identity (), rail_material);

        // la stazione: la banchina con il basamento è già nel mondo, l'edificio è un modello
        // (Tappa 10)
        lit.draw (station.platform, fcg::identity (), platform_material);
        lit.draw (station.safety_line, fcg::identity (), safety_line_material);
        station.building.draw (lit, station.building_place);
        lit.draw (station.sign, fcg::identity (), sign_material);

        // il paesaggio: i marciapiedi sono nel calcestruzzo della banchina (Tappa 11)
        lit.draw (landscape.sidewalks, fcg::identity (), platform_material);
        landscape.draw (lit);

        // il banco di manovra nelle due cabine (Tappa 12), prima del treno: i vetri del treno
        // si mescolano con quello che è già disegnato, quindi da fuori il banco si vede dietro
        // il parabrezza. Il tachimetro segna la velocità solo nella cabina da cui si guida.
        desk.draw (lit, train.driving_cab (), train.speed * 3.6f);
        desk.draw (lit, train.rear_cab (), 0.0f);

        train.draw (lit);

        if (show_guides) {
            // una sfera appoggiata sulle rotaie per ogni punto di controllo
            const float marker_y = railway.profile.rail_top () + marker_radius;
            for (const glm::vec2& p : track.control_points ()) {
                glm::mat4 model = fcg::translation (p.x, marker_y, p.y)
                                * fcg::scaling (marker_radius);
                lit.draw (marker, model, marker_material);
            }
        }

        // 2) la linea guida del tracciato, a tinta unita
        if (show_guides) {
            flat.begin (camera.vp);
            flat.draw (track_line, fcg::identity (), track_line_color);
        }

        // 3) il sole, per ultimo perché è semitrasparente
        sun.draw (camera.vp, eye);

        // 4) la velocità, sopra a tutto
        draw_speed ();
    }

private:
    // Scritta in basso a sinistra, per esempio "62 km/h   limite 75   AVANTI".
    // stb_easy_font trasforma il testo in rettangolini (4 vertici ciascuno, in pixel, con la
    // y verso il basso), che diventano due triangoli e si disegnano con lo shader flat.
    void draw_speed ()
    {
        char text[64];
        std::snprintf (text, sizeof text, "%d km/h   limite %d   %s",
                       (int) std::lround (train.speed * 3.6f), (int) std::lround (train.limit * 3.6f),
                       train.direction > 0.0f ? "AVANTI" : "INDIETRO");

        if (text != speed_text) {
            speed_text = text;
            std::vector<char> buffer (64 * 270); // circa 270 byte per carattere (stb)
            int quads = stb_easy_font_print (0.0f, 0.0f, text, nullptr, buffer.data (), (int) buffer.size ());
            std::vector<float> vertices;
            std::vector<unsigned int> indices;
            for (int v = 0; v < 4 * quads; ++v) {
                float p[2];
                std::memcpy (p, &buffer[16 * v], sizeof p); // x, y; poi z e il colore, non usati
                vertices.insert (vertices.end (), {p[0], p[1], 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f});
            }
            // con la y verso il basso i rettangoli di stb sono orari: si invertono, così
            // restano visibili con l'eliminazione delle facce posteriori
            for (unsigned int q = 0; q < (unsigned int) quads; ++q)
                indices.insert (indices.end (), {4 * q, 4 * q + 2, 4 * q + 1, 4 * q, 4 * q + 3, 4 * q + 2});
            speed_mesh = std::make_unique<GPUMesh> (vertices, indices);
        }

        // proiezione ortografica in pixel, con l'origine in alto a sinistra come stb:
        // x da [0, larghezza] a [-1, 1], y da [0, altezza] a [1, -1]
        GLint viewport[4];
        glGetIntegerv (GL_VIEWPORT, viewport);
        float width = (float) viewport[2], height = (float) viewport[3];
        glm::mat4 pixels = fcg::translation (-1.0f, 1.0f, 0.0f) * fcg::scaling (2.0f / width, -2.0f / height, 1.0f);

        const float scale = 3.0f, margin = 20.0f; // un "pixel" di stb diventa 3 pixel
        glm::mat4 model = fcg::translation (margin, height - margin - scale * stb_easy_font_height (text), 0.0f)
                        * fcg::scaling (scale);

        glDisable (GL_DEPTH_TEST); // la scritta sta sopra la scena
        flat.begin (pixels);
        flat.draw (*speed_mesh, model, speed_text_color);
        glEnable (GL_DEPTH_TEST);
    }
};

#endif
