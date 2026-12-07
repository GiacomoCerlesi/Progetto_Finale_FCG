// Progetto Finale FCG - Tappa 03: la luce
//
// Sottotappa 3/1: il sole compare nel cielo, come sfera dai bordi sfumati con un alone.
// Sottotappa 3/2: il sole diventa la sorgente di luce della scena. Luce direzionale con il
// modello di Phong (ambiente + diffusa + speculare), calcolato per ogni pixel da uno shader
// generico che useranno tutti gli oggetti opachi.
// Sottotappa 3/3: un cubo e una sfera di prova mostrano lato illuminato, lato in ombra
// e riflesso, per verificare che l'illuminazione sia corretta.
//
// Da questa tappa il codice è diviso per responsabilità:
//   main.cpp  avvio e ciclo principale
//   scene.hh  contenuto della scena e disegno
//   input.hh  tastiera e mouse
//   lit.hh    shader generico con illuminazione, materiali, luce direzionale
//   sun.hh    il sole (oggetto nel cielo e sorgente di luce)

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
            handle_event (*event, scene.camera, drag, running);

        // tempo trascorso dall'ultimo frame, limitato per evitare salti
        // dopo una pausa (es. finestra trascinata)
        float elapsed = std::min (clock.restart ().asSeconds (), 0.1f);
        scene.camera.move (elapsed);

        scene.draw ();
        window.display ();
    }

    return 0;
}
