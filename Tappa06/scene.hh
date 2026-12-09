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
//   modello glTF scaricato (model.hh), ferma a metà del rettilineo sud, dove andrà la stazione.
// I solidi di prova della sottotappa 3/3 sono stati tolti: avevano solo il compito di
// verificare l'illuminazione.

#include "glad/gl.h"

#include <glm/glm.hpp>

#include "camera.hh"
#include "flat.hh"
#include "lit.hh"
#include "matrices.hh"
#include "mesh.hh"
#include "model.hh"
#include "railway.hh"
#include "setup.hh"
#include "sun.hh"
#include "texture.hh"
#include "track.hh"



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
    Model train;
    float train_s = 0.0f; // posizione sul tracciato, in metri di lunghezza d'arco
    GPUMesh track_line;
    GPUMesh marker;

    // il prato riflette pochissimo: l'erba è un materiale opaco
    Material grass_material;
    Material marker_material;
    // pietrisco: opaco, con un riflesso appena accennato
    Material ballast_material;
    // legno delle traversine: opaco
    Material sleeper_material;
    // acciaio delle rotaie: scuro, con un riflesso netto
    Material rail_material;

public:
    Scene (unsigned int width, unsigned int height) :
        camera (width, height),
        grass (resources_dir + "textures/grass004_color.jpg"),
        ground (make_ground (ground_radius, grass_tile_size)),
        rocks (resources_dir + "textures/rocks006_color.jpg"),
        wood (resources_dir + "textures/wood062_color.jpg"),
        // pietrisco ripetuto circa ogni 1,5 m; una copia del legno lunga quanto una traversina
        railway (track, 1.5f, 2.6f),
        train (resources_dir + "models/aln663/scene.gltf"),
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

        // a metà del rettilineo sud: il tracciato parte dall'estremità est (s = 0) e il
        // rettilineo sud è a tre quarti del giro
        train_s = 0.75f * track.length ();

        glClearColor (sky_color.r, sky_color.g, sky_color.b, 1.0f);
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

        // il treno: il suo sistema di riferimento è quello del binario nel punto in cui si
        // trova, alla quota della cima delle rotaie (radice del grafo della scena).
        // Il modello ha la cabina anteriore verso -z e le ruote a quota min_y: va girato di
        // 180 gradi attorno a y (la marcia è verso +z) e alzato fino a poggiare sulle rotaie.
        glm::mat4 on_track = fcg::translation (0.0f, -train.min_y, 0.0f) * fcg::rotation_y (180.0f);
        train.draw (lit, track_frame (track, train_s, railway.profile.rail_top ()) * on_track);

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
    }
};

#endif
