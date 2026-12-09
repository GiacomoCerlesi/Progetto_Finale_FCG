#ifndef TRAIN_HH
#define TRAIN_HH

// Il treno in movimento (dalla Tappa 07): il modello glTF della Tappa 06 percorre il
// tracciato a velocità costante.
//
// La posizione è un solo numero, "s": i metri percorsi lungo il tracciato dal suo inizio.
// Il tracciato è parametrizzato per lunghezza d'arco (Tappa 04), quindi a ogni frame basta
// s += velocità * dt per avere un moto uniforme, uguale in curva e in rettilineo.
//
// Come in un treno vero, la cassa non segue la curva da sola: poggia su due carrelli, ognuno
// con un perno sull'asse del binario.
// - I due perni stanno sul tracciato a s + d e s - d (d = distanza del perno dal centro).
// - La cassa è la corda tra i due perni: centro nel punto medio, direzione da un perno
//   all'altro. Se invece la orientassi con la tangente nel suo centro, in curva i carrelli
//   uscirebbero dalle rotaie di circa 0,7 m.
// - Ogni carrello ruota attorno al suo perno fino a seguire la tangente del binario sotto
//   di lui; le ruote, figlie dei carrelli nel grafo della scena, girano attorno al loro asse.

#include <glm/glm.hpp>

#include <cmath>
#include <string>
#include <vector>

#include "lit.hh"
#include "matrices.hh"
#include "model.hh"
#include "track.hh"



class Train
{
public:
    Model model;
    float s = 0.0f;       // posizione del centro della cassa sul tracciato, in metri
    float speed = 10.0f;  // in metri al secondo (36 km/h)

private:
    // raggio delle ruote, misurato sul modello (diametro 0,86 m)
    const float wheel_radius = 0.43f;
    float wheel_angle = 0.0f; // in radianti

    // un nodo del modello che si muove: indice e matrice locale originale
    struct Joint
    {
        int node;
        glm::mat4 rest;
    };
    Joint front_bogie, rear_bogie;
    std::vector<Joint> wheels;

public:
    explicit Train (const std::string& file) :
        model (file)
    {
        // i carrelli e le ruote si riconoscono dal nome dei nodi del glTF
        std::vector<Joint> bogies;
        for (size_t i = 0; i < model.nodes.size (); ++i) {
            const std::string& name = model.nodes[i].name;
            if (name.rfind ("bogie", 0) == 0) bogies.push_back ({(int) i, model.nodes[i].local});
            if (name.rfind ("wheel", 0) == 0) wheels.push_back ({(int) i, model.nodes[i].local});
        }
        // nel modello la cabina anteriore guarda verso -z: il carrello anteriore è quello
        // con la z minore
        bool first_is_front = bogies[0].rest[3].z < bogies[1].rest[3].z;
        front_bogie = bogies[first_is_front ? 0 : 1];
        rear_bogie = bogies[first_is_front ? 1 : 0];
    }

    // avanza di un frame; "s" e l'angolo delle ruote restano limitati (un giro), così non
    // perdono precisione dopo molti giri. L'angolo delle ruote è accumulato a parte: se lo
    // ricavassi da "s", a ogni giro del tracciato farebbe un salto.
    void update (float dt, const Track& track)
    {
        const float two_pi = 6.28318530718f;
        s = std::fmod (s + speed * dt, track.length ());
        wheel_angle = std::fmod (wheel_angle + speed * dt / wheel_radius, two_pi);
    }

    void draw (LitProgram& lit, const Track& track, float rail_top)
    {
        // distanza dei perni dal centro della cassa, letta dal modello (8,3 m)
        float d = std::abs (front_bogie.rest[3].z);
        glm::vec3 front = track.position (s + d);
        glm::vec3 rear = track.position (s - d);
        glm::vec3 dir = glm::normalize (front - rear);

        // carrelli: rotazione attorno all'asse verticale, dalla direzione della cassa alla
        // tangente del binario sotto il perno (angolo con segno, dal prodotto vettoriale)
        for (auto [bogie, sb] : {std::pair (front_bogie, s + d), std::pair (rear_bogie, s - d)}) {
            glm::vec3 t = track.tangent (sb);
            float angle = std::atan2 (glm::cross (dir, t).y, glm::dot (dir, t));
            model.nodes[bogie.node].local = bogie.rest * fcg::rotation_y (glm::degrees (angle));
        }

        // ruote: rotazione attorno al loro asse (x). Il treno avanza verso -z del modello,
        // quindi l'angolo è negativo.
        for (const Joint& w : wheels)
            model.nodes[w.node].local = w.rest * fcg::rotation_x (-glm::degrees (wheel_angle));

        // la cassa: sistema di riferimento sulla corda tra i perni, alla quota delle rotaie.
        // Il modello va girato di 180 gradi (la marcia è verso +z) e alzato fino a far
        // poggiare le ruote sulle rotaie (Tappa 06).
        glm::mat4 body = frame_at (0.5f * (front + rear), dir, rail_top)
                       * fcg::translation (0.0f, -model.min_y, 0.0f) * fcg::rotation_y (180.0f);
        model.draw (lit, body);
    }
};

#endif
