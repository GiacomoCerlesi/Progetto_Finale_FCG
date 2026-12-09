#ifndef INPUT_HH
#define INPUT_HH

// Gestione dell'input: tastiera e mouse -> comandi della camera (dalla Tappa 03 in un file
// separato; il codice è quello delle tappe precedenti, prima contenuto in main.cpp).
// Dalla Tappa 08 anche i comandi di guida del treno.

#include "glad/gl.h"

#include <SFML/Window.hpp>

#include "camera.hh"
#include "train.hh"



// tasto di movimento -> comando della camera (nullptr se il tasto non muove la camera).
// Si usano gli scancode, cioè la posizione fisica del tasto: W/A/S/D funzionano
// allo stesso modo anche su tastiere con disposizione diversa.
inline bool* motion_flag (Camera::Motion& motion, sf::Keyboard::Scancode code)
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

// tasto di guida -> comando del treno (dalla Tappa 08), come motion_flag
inline bool* drive_flag (Train::Controls& controls, sf::Keyboard::Scancode code)
{
    switch (code) {
    case sf::Keyboard::Scancode::I: return &controls.accelerate;
    case sf::Keyboard::Scancode::K: return &controls.brake;
    default:                        return nullptr;
    }
}

inline void handle (const sf::Event::Resized& resized, Camera& camera)
{
    glViewport (0, 0, resized.size.x, resized.size.y);
    camera.set_window_size (resized.size.x, resized.size.y);
}

inline void handle (const sf::Event::KeyPressed& key, Camera& camera, Train& train,
                    bool& show_guides, bool& running)
{
    if (bool* flag = motion_flag (camera.motion, key.scancode)) {
        *flag = true;
        return;
    }
    if (bool* flag = drive_flag (train.controls, key.scancode)) {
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
    case sf::Keyboard::Scancode::G:   // dalla Tappa 04: guide del tracciato
        show_guides = !show_guides;
        return;
    case sf::Keyboard::Scancode::Space: // dalla Tappa 08: freno di emergenza
        train.emergency = true;
        return;
    case sf::Keyboard::Scancode::V:     // dalla Tappa 08: invertitore di marcia
        train.reverse ();
        return;
    default:
        return;
    }
}

inline void handle (const sf::Event::KeyReleased& key, Camera& camera, Train& train)
{
    if (bool* flag = motion_flag (camera.motion, key.scancode))
        *flag = false;
    if (bool* flag = drive_flag (train.controls, key.scancode))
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

inline void handle (const sf::Event::MouseButtonPressed& pressed, MouseDrag& drag)
{
    if (pressed.button == sf::Mouse::Button::Left) {
        drag.active = true;
        drag.last = pressed.position;
    }
}

inline void handle (const sf::Event::MouseButtonReleased& released, MouseDrag& drag)
{
    if (released.button == sf::Mouse::Button::Left)
        drag.active = false;
}

inline void handle (const sf::Event::MouseMoved& moved, Camera& camera, MouseDrag& drag)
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

inline void handle (const sf::Event::MouseWheelScrolled& wheel, Camera& camera)
{
    if (wheel.wheel == sf::Mouse::Wheel::Vertical)
        camera.zoom (wheel.delta);
}

// quando la finestra perde il focus non arrivano più i rilasci dei tasti:
// si fermano tutti i movimenti e il trascinamento
inline void handle (const sf::Event::FocusLost&, Camera& camera, Train& train, MouseDrag& drag)
{
    camera.stop_all_motion ();
    train.controls = {};
    drag.active = false;
}



// smista un evento di SFML al gestore corrispondente
inline void handle_event (const sf::Event& event, Camera& camera, Train& train, MouseDrag& drag,
                          bool& show_guides, bool& running)
{
    if (event.is<sf::Event::Closed> ())
        running = false;
    else if (const auto* resized = event.getIf<sf::Event::Resized> ())
        handle (*resized, camera);
    else if (const auto* key_pressed = event.getIf<sf::Event::KeyPressed> ())
        handle (*key_pressed, camera, train, show_guides, running);
    else if (const auto* key_released = event.getIf<sf::Event::KeyReleased> ())
        handle (*key_released, camera, train);
    else if (const auto* button_pressed = event.getIf<sf::Event::MouseButtonPressed> ())
        handle (*button_pressed, drag);
    else if (const auto* button_released = event.getIf<sf::Event::MouseButtonReleased> ())
        handle (*button_released, drag);
    else if (const auto* mouse_moved = event.getIf<sf::Event::MouseMoved> ())
        handle (*mouse_moved, camera, drag);
    else if (const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled> ())
        handle (*wheel, camera);
    else if (const auto* focus_lost = event.getIf<sf::Event::FocusLost> ())
        handle (*focus_lost, camera, train, drag);
}

#endif
