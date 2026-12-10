// Progetto Finale FCG - Tappa 10: la stazione
//
// Una fermata di campagna a metà del rettilineo sud, dove il treno parte fermo.
// Sottotappa 10/1: la banchina; 10/2: il fabbricato viaggiatori, da un modello glTF;
// 10/3: la linea gialla e il cartello con il nome; 10/4: le porte del treno (tasto O).
// Camere e guida sono quelle delle Tappe 08 e 09.

// Dalla Tappa 03 il codice è diviso per responsabilità:
//   main.cpp  avvio e ciclo principale
//   scene.hh  contenuto della scena e disegno
//   input.hh  tastiera e mouse
//   lit.hh    shader generico con illuminazione, materiali, luce direzionale
//   sun.hh    il sole (oggetto nel cielo e sorgente di luce)
//   flat.hh   shader a tinta unita, per gli elementi di aiuto (dalla Tappa 04)
//   track.hh  il tracciato: curva, lunghezza d'arco, linea guida, estrusione (dalla Tappa 04)
//   railway.hh  massicciata, traversine e rotaie (dalla Tappa 05)
//   model.hh    modelli 3D letti da file glTF (dalla Tappa 06)
//   train.hh    il treno in movimento (dalla Tappa 07)
//   station.hh  la stazione (dalla Tappa 10)

// glad: le funzioni OpenGL vanno definite una sola volta, qui.
// La macro si annulla subito, perché anche gli header del progetto includono glad/gl.h
// e la parte di implementazione di glad non è protetta contro le inclusioni multiple.
#define GLAD_GL_IMPLEMENTATION
#include "glad/gl.h"
#undef GLAD_GL_IMPLEMENTATION

#include <SFML/Window.hpp>

#include <algorithm>
#include <optional>

#include "input.hh"
#include "scene.hh"
#include "setup.hh"



int main ()
{
    //// Avvio ////

    Setup setup;
    sf::Window& window = *setup.window;

    sf::Vector2u size = window.getSize ();
    glViewport (0, 0, size.x, size.y);
    Scene scene (size.x, size.y);

    glEnable (GL_CULL_FACE);
    glCullFace (GL_BACK);
    glEnable (GL_DEPTH_TEST);


    //// Ciclo principale ////

    sf::Clock clock;
    MouseDrag drag;
    bool running = true;
    while (running)
    {
        while (const std::optional event = window.pollEvent ())
            handle_event (*event, scene.camera, scene.train, drag, scene.show_guides, running);

        // tempo trascorso dall'ultimo frame, limitato per evitare salti
        // dopo una pausa (es. finestra trascinata)
        float elapsed = std::min (clock.restart ().asSeconds (), 0.1f);
        scene.update (elapsed);

        scene.draw ();
        window.display ();
    }

    return 0;
}
