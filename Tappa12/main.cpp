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
            handle_event (*event, scene.camera, scene.train, scene.sound, drag, scene.show_guides, running);

        // tempo trascorso dall'ultimo frame, limitato per evitare salti
        // dopo una pausa (es. finestra trascinata)
        float elapsed = std::min (clock.restart ().asSeconds (), 0.1f);
        scene.update (elapsed);

        scene.draw ();
        window.display ();
    }

    return 0;
}
