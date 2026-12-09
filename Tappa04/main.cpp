// Progetto Finale FCG - Tappa 04: il tracciato
//
// Sottotappa 4/1: la curva chiusa a forma di fagiolo su cui correrà il treno. È una spline
// di Catmull-Rom chiusa, interrogata per lunghezza d'arco (metri percorsi), disegnata come
// linea guida gialla sul prato; i suoi punti di controllo sono segnati da sfere arancioni.
// I solidi di prova della Tappa 03 sono stati tolti.
// Sottotappa 4/2: la massicciata, un letto di pietrisco a sezione trapezoidale che segue la
// curva, con una texture di ghiaia. Linea guida e punti di controllo diventano guide che si
// mostrano e nascondono con il tasto G.

// Dalla Tappa 03 il codice è diviso per responsabilità:
//   main.cpp  avvio e ciclo principale
//   scene.hh  contenuto della scena e disegno
//   input.hh  tastiera e mouse
//   lit.hh    shader generico con illuminazione, materiali, luce direzionale
//   sun.hh    il sole (oggetto nel cielo e sorgente di luce)
//   flat.hh   shader a tinta unita, per gli elementi di aiuto (dalla Tappa 04)
//   track.hh  il tracciato: curva, lunghezza d'arco, linea guida (dalla Tappa 04)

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
            handle_event (*event, scene.camera, drag, scene.show_guides, running);

        // tempo trascorso dall'ultimo frame, limitato per evitare salti
        // dopo una pausa (es. finestra trascinata)
        float elapsed = std::min (clock.restart ().asSeconds (), 0.1f);
        scene.camera.move (elapsed);

        scene.draw ();
        window.display ();
    }

    return 0;
}
