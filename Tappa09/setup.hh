#ifndef SETUP_HH
#define SETUP_HH

// Creazione della finestra SFML e del contesto OpenGL 4.1 core (dal Lab07).

#include "glad/gl.h"

#include <SFML/Window.hpp>

#include <cstdlib>
#include <iostream>
#include <string>



// le risorse (shader, texture) si cercano relativamente alla cartella da cui si lancia
// il programma, cioè build/
inline const std::string resources_dir = "../risorse/";



class Setup
{
public:
    static const unsigned int window_width = 1280;
    static const unsigned int window_height = 720;

    sf::Window* window;

    Setup ()
    {
        sf::ContextSettings settings;
        settings.depthBits = 24;
        settings.stencilBits = 8;
        settings.antiAliasingLevel = 4;
        settings.attributeFlags = sf::ContextSettings::Attribute::Core;
        settings.majorVersion = 4;
        settings.minorVersion = 1;

        window = new sf::Window (
                                 sf::VideoMode ({window_width, window_height}),
                                 "Progetto Finale FCG - Tappa 09: le camere del treno",
                                 sf::Style::Default,
                                 sf::State::Windowed,
                                 settings
                                 );
        window->setVerticalSyncEnabled (true);

        if (!window->setActive (true)) {
            std::cerr << "Failure: error during SFML OpenGL Activation." << std::endl;
            exit (1);
        }
        sf::ContextSettings gotten = window->getSettings ();
        std::cout << "SFML GL version: " << gotten.majorVersion << "." << gotten.minorVersion << std::endl;

        int version = gladLoadGL (sf::Context::getFunction);
        if (!version) {
            std::cerr << "Failure: error during glad loading." << std::endl;
            exit (1);
        }
        std::cout << "GLAD GL version: " << GLAD_VERSION_MAJOR (version) << "." << GLAD_VERSION_MINOR (version) << std::endl;
    }

    ~Setup ()
    {
        delete window;
    }

    // la finestra non va copiata: la distruggerebbero due oggetti
    Setup (const Setup&) = delete;
    Setup& operator= (const Setup&) = delete;
};

#endif
