#ifndef SOUND_HH
#define SOUND_HH

// Il suono del treno (dalla sottotappa 12/2), con il modulo audio di SFML.
//
// Tre suoni, registrazioni CC0 di Freesound preparate per il progetto (risorse/sounds/):
// - il motore diesel, in loop: al minimo quando non c'è trazione, su di giri quando c'è;
// - lo stridio dei freni, in loop finché si frena con il freno di servizio o di emergenza;
// - la tromba, un colpo a ogni pressione del tasto T.
//
// Audio 3D: l'ascoltatore è la camera e i suoni stanno sul treno, quindi si sentono più piano
// da lontano e arrivano dalla direzione giusta. Le posizioni sono quelle che la scena calcola
// già per il disegno: l'occhio e la matrice di vista della camera, le matrici del treno. SFML
// colloca nello spazio solo i suoni mono: per questo i file sono mono.
//
// I suoni li riproduce SFML in un suo thread. A ogni frame cambiano solo volume, tono e
// posizione: il costo per il disegno è trascurabile.

#include <SFML/Audio.hpp>

#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

#include "camera.hh"
#include "train.hh"



class TrainSound
{
private:
    // i buffer vanno dichiarati prima dei suoni, che li usano: i membri si costruiscono
    // nell'ordine in cui sono dichiarati
    sf::SoundBuffer engine_buffer;
    sf::SoundBuffer brake_buffer;
    sf::SoundBuffer horn_buffer;
    sf::Sound engine;
    sf::Sound brake;
    sf::Sound horn;

    // Motore. La registrazione è al minimo: i giri si rendono alzando il tono, fino al 35 % in
    // più a piena trazione, e un po' il volume. "rpm" va da 0 (minimo) a 1 (piena trazione) e
    // segue il comando con un ritardo, come un motore vero: sale in circa 1,5 s, scende in 2,5.
    float rpm = 0.0f;
    const float rpm_rise_time = 1.5f;
    const float rpm_fall_time = 2.5f;
    const float max_pitch_rise = 0.35f;

    // Freni: livello da 0 a 1, più forte con l'emergenza; si smorza negli ultimi 5 m/s prima
    // dell'arresto e cambia in 0,3 s, così il suono non parte e non si ferma di colpo
    float brake_level = 0.0f;
    const float service_brake_level = 0.7f;
    const float fade_speed = 5.0f;   // m/s (18 km/h)
    const float brake_time = 0.3f;

    // dove stanno i suoni, nel sistema del modello del treno (la cabina anteriore guarda
    // verso -z): motore e freni al centro, sotto il pavimento; la tromba sul muso
    const glm::vec3 engine_spot = {0.0f, -1.0f, 0.0f};
    const glm::vec3 horn_spot = {0.0f, 1.0f, -11.3f};

    bool muted = false;

public:
    explicit TrainSound (const std::string& sounds_dir) :
        engine_buffer (load (sounds_dir + "motore.wav")),
        brake_buffer (load (sounds_dir + "freno.wav")),
        horn_buffer (load (sounds_dir + "tromba.wav")),
        engine (engine_buffer),
        brake (brake_buffer),
        horn (horn_buffer)
    {
        // Attenuazione: volume pieno entro la distanza minima, poi cala come
        // min / (min + (d - min)). Il motore si sente pieno dalla cabina (10 m dal centro) e a
        // 300 m scende al 4 %; la tromba, più forte, arriva più lontano.
        for (sf::Sound* s : {&engine, &brake}) {
            s->setMinDistance (12.0f);
            s->setAttenuation (1.0f);
        }
        horn.setMinDistance (25.0f);
        horn.setAttenuation (1.0f);

        engine.setLooping (true);
        brake.setLooping (true);
        engine.setVolume (70.0f);
        engine.play (); // il motore è sempre acceso, anche a treno fermo
    }

    // i suoni conservano l'indirizzo dei buffer: una copia li lascerebbe a quelli dell'originale
    TrainSound (const TrainSound&) = delete;
    TrainSound& operator= (const TrainSound&) = delete;

    // tasto T: un colpo di tromba; se il precedente non è finito, ricomincia
    void sound_horn ()
    {
        horn.stop ();
        horn.play ();
    }

    // tasto M: toglie e rimette tutto l'audio
    void toggle_mute ()
    {
        muted = !muted;
        sf::Listener::setGlobalVolume (muted ? 0.0f : 100.0f);
    }

    // a ogni frame, dopo che treno e camera sono stati aggiornati
    void update (float dt, const Train& train, const Camera& camera)
    {
        // l'ascoltatore: l'occhio della camera, con la direzione di vista e l'alto della
        // camera. La matrice di vista porta il mondo nel sistema della camera, quindi le righe
        // della sua parte 3x3 sono gli assi della camera nel mondo; la camera guarda verso -z.
        const glm::mat4& v = camera.v;
        sf::Listener::setPosition (to_sf (camera.eye ()));
        sf::Listener::setDirection ({-v[0][2], -v[1][2], -v[2][2]});
        sf::Listener::setUpVector ({v[0][1], v[1][1], v[2][1]});

        // motore: il ritardo è esponenziale, 1 - e^(-dt/tau), e dà lo stesso risultato con
        // qualunque frequenza dei frame
        float target = train.pulling ? 1.0f : 0.0f;
        float tau = target > rpm ? rpm_rise_time : rpm_fall_time;
        rpm += (target - rpm) * (1.0f - std::exp (-dt / tau));
        engine.setPitch (1.0f + max_pitch_rise * rpm);
        engine.setVolume (70.0f + 30.0f * rpm);
        engine.setPosition (place (train.driving_cab (), engine_spot));

        // freni: con il freno di servizio o con l'emergenza, finché il treno si muove
        float wanted = train.emergency ? 1.0f : train.controls.brake ? service_brake_level : 0.0f;
        wanted *= std::min (train.speed / fade_speed, 1.0f);
        brake_level += (wanted - brake_level) * (1.0f - std::exp (-dt / brake_time));
        if (brake_level > 0.01f) {
            brake.setVolume (100.0f * brake_level);
            brake.setPosition (place (train.driving_cab (), engine_spot));
            if (brake.getStatus () != sf::Sound::Status::Playing)
                brake.play ();
        }
        else if (brake.getStatus () == sf::Sound::Status::Playing)
            brake.pause (); // alla prossima frenata riprende da dove era: nessun salto

        // la tromba suona dal muso della cabina da cui si guida, e lo segue
        horn.setPosition (place (train.driving_cab (), horn_spot));
    }

private:
    static sf::SoundBuffer load (const std::string& file)
    {
        sf::SoundBuffer buffer;
        if (!buffer.loadFromFile (file)) {
            std::cerr << "Failure: cannot load sound " << file << std::endl;
            exit (1);
        }
        return buffer;
    }

    static sf::Vector3f to_sf (glm::vec3 p) { return {p.x, p.y, p.z}; }

    // un punto del treno, dato nel sistema del modello, portato nel mondo
    static sf::Vector3f place (const glm::mat4& model, glm::vec3 p)
    {
        return to_sf (glm::vec3 (model * glm::vec4 (p, 1.0f)));
    }
};

#endif
