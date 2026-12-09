// Progetto Finale FCG - Tappa 06: il treno
//
// Sul binario arriva il treno: un'automotrice diesel ispirata all'ALn 663, scaricata come
// modello glTF (risorse/models/aln663) e letta con la libreria cgltf. Il modello ha 45 mesh
// e 9 materiali con texture, organizzati in un grafo della scena (cassa, carrelli, ruote,
// porte). È fermo a metà del rettilineo sud, appoggiato sulle rotaie, e la camera parte lì
// vicino.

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
