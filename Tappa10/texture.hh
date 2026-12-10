#ifndef TEXTURE_HH
#define TEXTURE_HH

// Texture 2D caricata da un file immagine (PNG, JPG, ...).
//
// La lettura del file è affidata a sf::Image di SFML, già usata dal progetto:
// restituisce i pixel come RGBA, 8 bit per canale.
// La texture è pensata per essere ripetuta su superfici grandi (GL_REPEAT) e usa
// le mipmap con filtro trilineare, così in lontananza non tremola.

#include "glad/gl.h"

#include <SFML/Graphics/Image.hpp>

#include <cstdlib>
#include <iostream>
#include <string>



class Texture
{
private:
    GLuint id = 0;

public:
    explicit Texture (const std::string& file)
    {
        sf::Image image;
        if (!image.loadFromFile (file)) {
            std::cerr << "Failure: cannot load texture " << file << std::endl;
            exit (1);
        }

        // SFML memorizza le righe dall'alto verso il basso, OpenGL si aspetta la prima
        // riga in basso (v = 0): si ribalta l'immagine
        image.flipVertically ();
        sf::Vector2u size = image.getSize ();

        glGenTextures (1, &id);
        glBindTexture (GL_TEXTURE_2D, id);

        // le righe RGBA (4 byte per pixel) sono sempre allineate a 4 byte,
        // ma lo si dice esplicitamente per non dipendere dallo stato di OpenGL
        glPixelStorei (GL_UNPACK_ALIGNMENT, 4);
        glTexImage2D (GL_TEXTURE_2D, 0, GL_RGBA8,
                      (GLsizei) size.x, (GLsizei) size.y, 0,
                      GL_RGBA, GL_UNSIGNED_BYTE, image.getPixelsPtr ());

        // ripetizione della texture oltre l'intervallo [0, 1] delle coordinate uv
        glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

        // filtro trilineare: interpolazione tra i pixel e tra due livelli di mipmap
        glGenerateMipmap (GL_TEXTURE_2D);
        glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        glBindTexture (GL_TEXTURE_2D, 0);
    }

    ~Texture ()
    {
        glDeleteTextures (1, &id);
    }

    // una copia cancellerebbe due volte la stessa texture della GPU
    Texture (const Texture&) = delete;
    Texture& operator= (const Texture&) = delete;

    // collega la texture all'unità di texture indicata (0, 1, ...)
    void bind (GLuint unit) const
    {
        glActiveTexture (GL_TEXTURE0 + unit);
        glBindTexture (GL_TEXTURE_2D, id);
    }
};

#endif
