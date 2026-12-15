#ifndef CAMERA_HH
#define CAMERA_HH

// Camera libera in prima persona (dalla Camera del Lab07, 05_raw_mouse_input).
//
// Differenze rispetto al Lab07:
// - i piani di ritaglio sono fissi (0.1 m e 1000 m) invece di dipendere dalla distanza
//   dall'origine: il mondo ora è grande e si deve vedere tutto da qualunque punto;
// - movimento sul piano orizzontale con W/A/S/D e verticale con E/Q, come un osservatore
//   che cammina sopra il plastico, invece del solo avanzamento lungo la direzione di vista;
// - la vista si ruota trascinando con il tasto sinistro del mouse (o con le frecce),
//   invece che con il movimento "grezzo" del mouse a cursore bloccato del Lab07, che
//   richiedeva CoreGraphics su macOS e non funzionava sotto WSL;
// - lo zoom ha i suoi comandi (rotella) e non condivide più il flag "forward" del dolly;
// - la camera non scende sotto il terreno;
// - la camera non conosce gli shader: calcola solo le matrici, la scena le invia.
//
// Dalla Tappa 09 ci sono anche due camere agganciate al treno, che si alternano a quella
// libera con il tasto C: la cabina di guida e l'inseguimento. Il treno fornisce il loro
// sistema di riferimento nel mondo (follow); la vista ne è l'inversa.

#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>

#include "matrices.hh"



class Camera
{
public:
    glm::mat4 v;  // matrice di vista
    glm::mat4 vp; // proiezione * vista

    // camera attiva (dalla Tappa 09): libera, in cabina, all'inseguimento del treno
    enum class View { free, cab, chase };
    View view = View::free;

    // comandi di movimento attivi (true finché il tasto è premuto)
    struct Motion
    {
        bool forward = false;
        bool backward = false;
        bool left = false;
        bool right = false;
        bool up = false;
        bool down = false;
        bool turn_left = false;
        bool turn_right = false;
        bool look_up = false;
        bool look_down = false;
    };
    Motion motion;

private:
    /** Parametri intrinseci **/
    // distanza focale = lunghezza focale / metà del sensore (in mm, come nel Lab07)
    const float wide_fd = 24.0f / 18.0f;
    const float normal_fd = 50.0f / 18.0f;
    const float tele_fd = 135.0f / 18.0f;
    const float min_fd = 0.5f;
    const float max_fd = 20.0f;
    const float near_plane = 0.1f;   // metri
    const float far_plane = 1000.0f; // metri
    float fd; // distanza focale corrente
    float ar; // aspect ratio (larghezza / altezza)

    /** Parametri estrinseci **/
    // dalla Tappa 04 la camera parte più in alto e più indietro, guardando verso il basso,
    // così all'avvio si vede tutto il tracciato
    const glm::vec3 start_position = {13.0f, 4.5f, -36.0f}; // vicino al treno
    const float start_phi_deg = -43.0f;  // di tre quarti, verso il treno
    const float start_theta_deg = 7.0f;
    glm::vec3 position = start_position;
    float phi_deg = start_phi_deg;     // rotazione attorno all'asse verticale (destra/sinistra)
    float theta_deg = start_theta_deg; // inclinazione (positiva = sguardo verso il basso)

    /** Movimento **/
    const float move_speed = 15.0f;   // metri al secondo
    const float turn_speed = 60.0f;   // gradi al secondo (frecce)
    const float mouse_sensitivity = 0.2f; // gradi per pixel di trascinamento
    const float min_height = 0.5f;    // altezza minima dal terreno

    /** Camere del treno (Tappa 09) **/
    glm::mat4 cab_frame {1.0f};   // occhio del macchinista, nel mondo
    glm::mat4 chase_frame {1.0f}; // centro del treno, nel mondo
    const float chase_distance = 30.0f; // metri dal centro del treno (lungo 22,6 m)
    const float cab_tilt = 5.0f;        // sguardo iniziale appena verso il basso, sui binari
    const float chase_tilt = 15.0f;
    // rotazione della testa in cabina, o della camera attorno al treno; si azzera cambiando
    // camera, così la camera libera ritrova i suoi angoli
    float ride_phi_deg = 0.0f;
    float ride_theta_deg = 0.0f;
    glm::vec3 eye_position = start_position;

public:
    Camera (unsigned int width, unsigned int height)
    {
        fd = wide_fd;
        set_window_size (width, height);
    }

    // posizione dell'occhio nel mondo: serve per disegnare il sole attorno alla camera
    // e, dalla sottotappa 3/2, per il riflesso speculare della luce
    glm::vec3 eye () const
    {
        return eye_position;
    }

    void set_window_size (unsigned int width, unsigned int height)
    {
        if (width == 0 || height == 0) // finestra ridotta a icona
            return;
        ar = (float) width / (float) height;
        update_matrices ();
    }


    // MOVIMENTO E ROTAZIONE CON LA TASTIERA

    void stop_all_motion ()
    {
        motion = Motion ();
    }

    // da chiamare una volta per frame, dopo follow: applica i comandi attivi. Sul treno la
    // camera si sposta con lui e i tasti di movimento non hanno effetto (W e S lì guidano il
    // treno, vedi input.hh).
    void move (float delta_time)
    {
        bool rotated = rotate (delta_time);
        bool translated = view == View::free && translate (delta_time);
        if (rotated || translated || view != View::free)
            update_matrices ();
    }

    // la camera libera torna al punto di partenza; quelle del treno guardano di nuovo avanti
    void reset_position ()
    {
        if (view == View::free) {
            position = start_position;
            phi_deg = start_phi_deg;
            theta_deg = start_theta_deg;
        } else {
            ride_phi_deg = 0.0f;
            ride_theta_deg = view == View::cab ? cab_tilt : chase_tilt;
        }
        update_matrices ();
    }


    // CAMERE DEL TRENO (dalla Tappa 09)

    // tasto C: libera -> cabina -> inseguimento -> libera
    void next_view ()
    {
        view = view == View::free ? View::cab : view == View::cab ? View::chase : View::free;
        if (view == View::free)
            update_matrices ();
        else
            reset_position ();
    }

    // sistemi di riferimento delle camere del treno in questo frame
    void follow (const glm::mat4& cab, const glm::mat4& chase)
    {
        cab_frame = cab;
        chase_frame = chase;
    }

private:
    // frecce sinistra/destra: gira attorno all'asse verticale
    // frecce su/giù: alza/abbassa lo sguardo
    bool rotate (float delta_time)
    {
        float turn = 0.0f;
        if (motion.turn_right) turn += 1.0f;
        if (motion.turn_left)  turn -= 1.0f;

        float tilt = 0.0f;
        if (motion.look_down) tilt += 1.0f;
        if (motion.look_up)   tilt -= 1.0f;

        if (turn == 0.0f && tilt == 0.0f) // nessun tasto, o tasti opposti
            return false;

        turn_view (turn * turn_speed * delta_time, tilt * turn_speed * delta_time);
        return true;
    }

    // ruota la camera attiva, ognuna con i suoi limiti: in cabina la testa si gira fino ai
    // finestrini laterali, all'inseguimento la camera fa tutto il giro del treno restando
    // sopra di lui
    void turn_view (float d_phi, float d_theta)
    {
        switch (view) {
        case View::free:
            phi_deg = std::fmod (phi_deg + d_phi, 360.0f);
            theta_deg = std::clamp (theta_deg + d_theta, -89.0f, 89.0f);
            break;
        case View::cab:
            ride_phi_deg = std::clamp (ride_phi_deg + d_phi, -120.0f, 120.0f);
            ride_theta_deg = std::clamp (ride_theta_deg + d_theta, -60.0f, 60.0f);
            break;
        case View::chase:
            ride_phi_deg = std::fmod (ride_phi_deg + d_phi, 360.0f);
            ride_theta_deg = std::clamp (ride_theta_deg + d_theta, 5.0f, 80.0f);
            break;
        }
    }

    // W/A/S/D: avanti, indietro, sinistra, destra sul piano orizzontale; E/Q: su e giù
    bool translate (float delta_time)
    {
        // direzioni orizzontali ricavate dall'angolo phi
        float phi_rad = glm::radians (phi_deg);
        glm::vec3 forward_dir = {std::sin (phi_rad), 0.0f, -std::cos (phi_rad)};
        glm::vec3 right_dir = {std::cos (phi_rad), 0.0f, std::sin (phi_rad)};

        glm::vec3 direction = {0.0f, 0.0f, 0.0f};
        if (motion.forward)  direction += forward_dir;
        if (motion.backward) direction -= forward_dir;
        if (motion.right)    direction += right_dir;
        if (motion.left)     direction -= right_dir;
        if (motion.up)       direction.y += 1.0f;
        if (motion.down)     direction.y -= 1.0f;

        if (glm::length (direction) < 0.001f) // nessun tasto, o tasti opposti
            return false;

        // normalizzata: in diagonale non si va più veloci
        position += glm::normalize (direction) * move_speed * delta_time;
        position.y = std::max (position.y, min_height);
        return true;
    }

public:
    // ROTAZIONE CON IL MOUSE

    // spostamento del cursore durante il trascinamento, in pixel:
    // a destra si gira a destra, verso l'alto si alza lo sguardo
    void look (float dx, float dy)
    {
        turn_view (dx * mouse_sensitivity, dy * mouse_sensitivity);
        update_matrices ();
    }


    // OBIETTIVI E ZOOM

    void lens_wide ()   { fd = wide_fd;   update_matrices (); }
    void lens_normal () { fd = normal_fd; update_matrices (); }
    void lens_tele ()   { fd = tele_fd;   update_matrices (); }

    // steps > 0 avvicina, steps < 0 allontana (uno scatto della rotella = 10%)
    void zoom (float steps)
    {
        fd *= std::pow (1.1f, steps);
        fd = std::clamp (fd, min_fd, max_fd);
        update_matrices ();
    }


private:
    void update_matrices ()
    {
        if (view == View::free) {
            const glm::vec3 cp = position;

            // vista: prima si porta la camera nell'origine, poi si ruota il mondo
            glm::mat4 ry = fcg::rotation_y (phi_deg);
            glm::mat4 rx = fcg::rotation_x (theta_deg);
            glm::mat4 t = fcg::translation (-cp.x, -cp.y, -cp.z);
            v = rx * ry * t;
        } else {
            // Sul treno (Tappa 09) la traslazione è sostituita dall'inversa del sistema di
            // riferimento dato dal treno, che porta il mondo nelle coordinate della cabina o
            // del centro del treno; poi si ruota come sopra. All'inseguimento, infine, la
            // camera arretra di chase_distance lungo il suo asse: ruotando, gira attorno al
            // centro del treno guardandolo sempre.
            bool cab = view == View::cab;
            v = fcg::translation (0.0f, 0.0f, cab ? 0.0f : -chase_distance)
              * fcg::rotation_x (ride_theta_deg) * fcg::rotation_y (ride_phi_deg)
              * glm::inverse (cab ? cab_frame : chase_frame);
        }
        eye_position = glm::vec3 (glm::inverse (v)[3]); // l'origine della camera nel mondo

        // proiezione prospettica (come nel Lab07, con piani di ritaglio fissi)
        float n = near_plane;
        float f = far_plane;
        float a = (f + n) / (n - f);       // coefficiente 3a colonna
        float b = 2.0f * f * n / (n - f);  // coefficiente 4a colonna

        glm::mat4 pr = glm::mat4(
                                 fd,   0.0f,    0.0f,  0.0f,  // 1a colonna
                                 0.0f, fd * ar, 0.0f,  0.0f,  // 2a colonna
                                 0.0f, 0.0f,    a,    -1.0f,  // 3a colonna
                                 0.0f, 0.0f,    b,     0.0f   // 4a colonna
                                 );

        vp = pr * v;
    }
};

#endif
