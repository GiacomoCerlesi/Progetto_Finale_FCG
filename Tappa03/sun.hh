#ifndef SUN_HH
#define SUN_HH

// Il sole (dalla Tappa 03): è insieme un oggetto visibile nel cielo (sottotappa 3/1) e la
// sorgente di luce della scena (sottotappa 3/2).
//
// Come oggetto è una sfera emissiva (ha un colore proprio, non è illuminata da nulla) dai
// bordi sfumati, circondata da un alone. La sua posizione nel cielo è data da una
// direzione, ricavata da due angoli come in astronomia: l'elevazione sopra l'orizzonte e
// l'azimut. Il sole vero è così lontano da sembrare all'infinito: per imitarlo la sfera
// viene disegnata sempre alla stessa distanza dalla camera, in quella direzione.
//
// Come sorgente è una luce direzionale: per la stessa ragione i suoi raggi arrivano
// paralleli, e la direzione della luce è la stessa in ogni punto del plastico. È la stessa
// direzione in cui si vede il sole, così luce e sfera sono sempre coerenti.

#include "glad/gl.h"

#include <glm/glm.hpp>

#include <cmath>

#include "lit.hh"
#include "matrices.hh"
#include "mesh.hh"
#include "setup.hh"
#include "shaders.hh"



class Sun
{
public:
    /** Posizione nel cielo **/
    const float elevation_deg = 35.0f; // altezza sopra l'orizzonte
    const float azimuth_deg = 60.0f;   // 0° = verso +z, 90° = verso +x

    /** Sorgente di luce (dalla sottotappa 3/2) **/
    const glm::vec3 light_color = {1.00f, 0.96f, 0.88f};   // luce diretta, leggermente calda
    const glm::vec3 ambient_color = {0.32f, 0.36f, 0.42f}; // luce del cielo, leggermente azzurra

    /** Aspetto **/
    const float distance = 600.0f;         // dalla camera, in metri (entro il piano lontano di 1000 m)
    const float angular_radius_deg = 2.5f; // raggio apparente (il sole vero è circa 0,27°)
    const float halo_scale = 3.5f;         // raggio dell'alone rispetto a quello del disco
    const glm::vec3 disc_color = {1.00f, 0.98f, 0.90f}; // bianco appena caldo
    const glm::vec3 halo_color = {1.00f, 0.99f, 0.93f}; // il cielo vicino al sole si schiarisce

private:
    GPUMesh sphere;
    fcg::Shaders shaders;

    GLint model_loc;
    GLint vp_loc;
    GLint camera_pos_loc;
    GLint color_loc;
    GLint intensity_loc;
    GLint softness_loc;

public:
    Sun () :
        sphere (make_sphere ()),
        shaders (resources_dir + "shaders/sun.vert", resources_dir + "shaders/sun.frag")
    {
        GLuint p = shaders.program;
        model_loc      = glGetUniformLocation (p, "model");
        vp_loc         = glGetUniformLocation (p, "vp");
        camera_pos_loc = glGetUniformLocation (p, "camera_pos");
        color_loc      = glGetUniformLocation (p, "color");
        intensity_loc  = glGetUniformLocation (p, "intensity");
        softness_loc   = glGetUniformLocation (p, "softness");
    }

    // direzione (unitaria) dal plastico verso il sole, da elevazione e azimut
    glm::vec3 direction () const
    {
        float el = glm::radians (elevation_deg);
        float az = glm::radians (azimuth_deg);
        return {std::cos (el) * std::sin (az),
                std::sin (el),
                std::cos (el) * std::cos (az)};
    }

    // il sole come sorgente di luce direzionale
    DirectionalLight light () const
    {
        return {direction (), light_color, ambient_color};
    }

    // Da disegnare DOPO gli oggetti opachi, perché è semitrasparente.
    // Blending "classico": il colore del sole si mescola con quello già presente (il cielo)
    // in proporzione all'opacità alpha. Prima l'alone, poi il disco sopra di esso.
    // Il sole non scrive la profondità, così il disco non viene scartato dove c'è già
    // l'alone; il test di profondità resta attivo, così un oggetto davanti al sole lo nasconde.
    void draw (const glm::mat4& vp, const glm::vec3& camera_pos)
    {
        glm::vec3 center = camera_pos + direction () * distance;
        float radius = distance * std::tan (glm::radians (angular_radius_deg));

        shaders.use ();
        glUniformMatrix4fv (vp_loc, 1, GL_FALSE, &vp[0][0]);
        glUniform3fv (camera_pos_loc, 1, &camera_pos[0]);

        glEnable (GL_BLEND);
        glBlendFunc (GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask (GL_FALSE);

        // alone: sfera più grande e semitrasparente, che sfuma dal centro fino al bordo
        draw_sphere (center, radius * halo_scale, halo_color, 0.6f, 1.0f);
        // disco: pieno, con solo il bordo sfumato
        draw_sphere (center, radius, disc_color, 1.0f, 0.6f);

        glDepthMask (GL_TRUE);
        glDisable (GL_BLEND);
    }

private:
    void draw_sphere (glm::vec3 center, float radius, glm::vec3 color, float intensity, float softness)
    {
        glm::mat4 model = fcg::translation (center) * fcg::scaling (radius);
        glUniformMatrix4fv (model_loc, 1, GL_FALSE, &model[0][0]);
        glUniform3fv (color_loc, 1, &color[0]);
        glUniform1f (intensity_loc, intensity);
        glUniform1f (softness_loc, softness);
        sphere.draw (); 
    }
};

#endif
