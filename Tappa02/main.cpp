// Progetto Finale FCG - Tappa 02: il prato
//
// Il terreno piatto della Tappa 01 non è più una scacchiera calcolata nello shader:
// è ricoperto da una texture d'erba, ripetuta ogni 4 metri.
// Novità: classe Texture (texture.hh), coordinate uv nei vertici (mesh.hh),
// shader ground_textured.*

// glad: le funzioni OpenGL vanno definite una sola volta, qui.
// La macro si annulla subito, perché anche gli header del progetto includono glad/gl.h
// e la parte di implementazione di glad non è protetta contro le inclusioni multiple.
#define GLAD_GL_IMPLEMENTATION
#include "glad/gl.h"
#undef GLAD_GL_IMPLEMENTATION

#include <SFML/Window.hpp>
#include <glm/glm.hpp>

#include <algorithm>
#include <optional>
#include <string>

#include "matrices.hh"
#include "shaders.hh"
#include "setup.hh"
#include "camera.hh"
#include "mesh.hh"
#include "texture.hh"



// le risorse si cercano relativamente alla cartella da cui si lancia il programma (build/)
const std::string resources_dir = "../risorse/";



///////////
// Scena //
///////////

class Scene
{
public:
    Camera camera;

    const float ground_radius = 300.0f;        // raggio del terreno (un disco), in metri
    const float grass_tile_size = 4.0f;        // lato coperto da una copia della texture, in metri
    const glm::vec3 sky_color = {0.53f, 0.75f, 0.92f};

private:
    GPUMesh ground;
    Texture grass;

    GLint model_loc;
    GLint vp_loc;
    GLint grass_loc;

public:
    Scene (fcg::Shaders& shaders, unsigned int width, unsigned int height) :
        camera (width, height),
        ground (make_ground (ground_radius, grass_tile_size)),
        grass (resources_dir + "textures/grass004_color.jpg")
    {
        locations (shaders);
        glClearColor (sky_color.r, sky_color.g, sky_color.b, 1.0f);
    }

    void locations (fcg::Shaders& shaders)
    {
        model_loc = glGetUniformLocation (shaders.program, "model");
        vp_loc = glGetUniformLocation (shaders.program, "vp");
        grass_loc = glGetUniformLocation (shaders.program, "grass");
    }

    void draw ()
    {
        // il colore di sfondo è il cielo
        glClear (GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // la matrice vista-proiezione è la stessa per tutta la scena
        glUniformMatrix4fv (vp_loc, 1, GL_FALSE, &camera.vp[0][0]);

        // il terreno è già nella sua posizione: matrice di modello identità
        glm::mat4 mm = fcg::identity ();
        glUniformMatrix4fv (model_loc, 1, GL_FALSE, &mm[0][0]);

        // il sampler "grass" legge dall'unità di texture 0, a cui si collega il prato
        grass.bind (0);
        glUniform1i (grass_loc, 0);
        ground.draw ();
    }
};



////////////////////
// SFML Callbacks //
////////////////////

// tasto di movimento -> comando della camera (nullptr se il tasto non muove la camera).
// Si usano gli scancode, cioè la posizione fisica del tasto: W/A/S/D funzionano
// allo stesso modo anche su tastiere con disposizione diversa.
bool* motion_flag (Camera::Motion& motion, sf::Keyboard::Scancode code)
{
    switch (code) {
    case sf::Keyboard::Scancode::W: return &motion.forward;
    case sf::Keyboard::Scancode::S: return &motion.backward;
    case sf::Keyboard::Scancode::A: return &motion.left;
    case sf::Keyboard::Scancode::D: return &motion.right;
    case sf::Keyboard::Scancode::E: return &motion.up;
    case sf::Keyboard::Scancode::Q: return &motion.down;
    case sf::Keyboard::Scancode::Left:  return &motion.turn_left;
    case sf::Keyboard::Scancode::Right: return &motion.turn_right;
    case sf::Keyboard::Scancode::Up:    return &motion.look_up;
    case sf::Keyboard::Scancode::Down:  return &motion.look_down;
    default:                        return nullptr;
    }
}

void handle (const sf::Event::Resized& resized, Camera& camera)
{
    glViewport (0, 0, resized.size.x, resized.size.y);
    camera.set_window_size (resized.size.x, resized.size.y);
}

void handle (const sf::Event::KeyPressed& key, Camera& camera, bool& running)
{
    if (bool* flag = motion_flag (camera.motion, key.scancode)) {
        *flag = true;
        return;
    }

    switch (key.scancode) {
    case sf::Keyboard::Scancode::Escape:
        running = false;
        return;
    case sf::Keyboard::Scancode::Num1:
        camera.lens_wide ();
        return;
    case sf::Keyboard::Scancode::Num2:
        camera.lens_normal ();
        return;
    case sf::Keyboard::Scancode::Num3:
        camera.lens_tele ();
        return;
    case sf::Keyboard::Scancode::R:
        camera.reset_position ();
        return;
    default:
        return;
    }
}

void handle (const sf::Event::KeyReleased& key, Camera& camera)
{
    if (bool* flag = motion_flag (camera.motion, key.scancode))
        *flag = false;
}

// Rotazione della vista trascinando con il tasto sinistro del mouse.
// Si usa il normale evento MouseMoved: la rotazione è la differenza tra la posizione
// corrente del cursore e quella dell'evento precedente. Il cursore resta visibile e
// libero, quindi non servono il blocco del cursore né l'input "grezzo" del mouse.
struct MouseDrag
{
    bool active = false;
    sf::Vector2i last;  // posizione del cursore all'evento precedente
};

void handle (const sf::Event::MouseButtonPressed& pressed, MouseDrag& drag)
{
    if (pressed.button == sf::Mouse::Button::Left) {
        drag.active = true;
        drag.last = pressed.position;
    }
}

void handle (const sf::Event::MouseButtonReleased& released, MouseDrag& drag)
{
    if (released.button == sf::Mouse::Button::Left)
        drag.active = false;
}

void handle (const sf::Event::MouseMoved& moved, Camera& camera, MouseDrag& drag)
{
    if (!drag.active)
        return;
    // il rilascio può andare perso se avviene fuori dalla finestra: si ricontrolla il tasto
    if (!sf::Mouse::isButtonPressed (sf::Mouse::Button::Left)) {
        drag.active = false;
        return;
    }
    sf::Vector2i delta = moved.position - drag.last;
    drag.last = moved.position;
    camera.look ((float) delta.x, (float) delta.y);
}

void handle (const sf::Event::MouseWheelScrolled& wheel, Camera& camera)
{
    if (wheel.wheel == sf::Mouse::Wheel::Vertical)
        camera.zoom (wheel.delta);
}

// quando la finestra perde il focus non arrivano più i rilasci dei tasti:
// si fermano tutti i movimenti e il trascinamento
void handle (const sf::Event::FocusLost&, Camera& camera, MouseDrag& drag)
{
    camera.stop_all_motion ();
    drag.active = false;
}



//////////
// Main //
//////////

int main ()
{
    //// Startup ////

    Setup setup;
    sf::Window& window = *setup.window;

    fcg::Shaders shaders (resources_dir + "shaders/ground_textured.vert",
                          resources_dir + "shaders/ground_textured.frag");
    shaders.use ();

    sf::Vector2u size = window.getSize ();
    glViewport (0, 0, size.x, size.y);
    Scene scene (shaders, size.x, size.y);

    glEnable (GL_CULL_FACE);
    glCullFace (GL_BACK);
    glEnable (GL_DEPTH_TEST);


    //// Main Loop ////

    sf::Clock clock;
    MouseDrag drag;
    bool running = true;
    while (running)
    {
        while (const std::optional event = window.pollEvent ())
        {
            if (event->is<sf::Event::Closed> ())
                running = false;
            else if (const auto* resized = event->getIf<sf::Event::Resized> ())
                handle (*resized, scene.camera);
            else if (const auto* key_pressed = event->getIf<sf::Event::KeyPressed> ())
                handle (*key_pressed, scene.camera, running);
            else if (const auto* key_released = event->getIf<sf::Event::KeyReleased> ())
                handle (*key_released, scene.camera);
            else if (const auto* button_pressed = event->getIf<sf::Event::MouseButtonPressed> ())
                handle (*button_pressed, drag);
            else if (const auto* button_released = event->getIf<sf::Event::MouseButtonReleased> ())
                handle (*button_released, drag);
            else if (const auto* mouse_moved = event->getIf<sf::Event::MouseMoved> ())
                handle (*mouse_moved, scene.camera, drag);
            else if (const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled> ())
                handle (*wheel, scene.camera);
            else if (const auto* focus_lost = event->getIf<sf::Event::FocusLost> ())
                handle (*focus_lost, scene.camera, drag);
        }

        // tempo trascorso dall'ultimo frame, limitato per evitare salti
        // dopo una pausa (es. finestra trascinata)
        float elapsed = std::min (clock.restart ().asSeconds (), 0.1f);
        scene.camera.move (elapsed);

        scene.draw ();
        window.display ();
    }

    return 0;
}
