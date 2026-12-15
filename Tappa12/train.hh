#ifndef TRAIN_HH
#define TRAIN_HH

// Il treno in movimento (dalla Tappa 07): il modello glTF della Tappa 06 percorre il
// tracciato. Dalla Tappa 08 è guidato dall'utente con una guida "a pedali", come un'auto:
// un tasto accelera, uno frena, lasciandoli il treno va per inerzia.
//
// La posizione è un solo numero, "s": i metri percorsi lungo il tracciato dal suo inizio.
// Il tracciato è parametrizzato per lunghezza d'arco (Tappa 04), quindi a ogni frame basta
// s += velocità * dt per avere un moto uniforme, uguale in curva e in rettilineo.
//
// Guida (dalla Tappa 08): la velocità è un modulo (mai negativo) più un verso di marcia,
// che l'invertitore cambia solo a treno fermo. A ogni frame
//   velocità += (trazione - frenatura - resistenza) * dt
// con la resistenza (attrito + aria) che cresce con il quadrato della velocità. In curva
// il limite scende da 75 km/h a 50 o 35 km/h e il treno frena da solo in anticipo (vedi
// limit_ahead).
//
// Come in un treno vero, la cassa non segue la curva da sola: poggia su due carrelli, ognuno
// con un perno sull'asse del binario.
// - I due perni stanno sul tracciato a s + d e s - d (d = distanza del perno dal centro).
// - La cassa è la corda tra i due perni: centro nel punto medio, direzione da un perno
//   all'altro. Se invece la orientassi con la tangente nel suo centro, in curva i carrelli
//   uscirebbero dalle rotaie di circa 0,7 m.
// - Ogni carrello ruota attorno al suo perno fino a seguire la tangente del binario sotto
//   di lui; le ruote, figlie dei carrelli nel grafo della scena, girano attorno al loro asse.
//
// Camere del treno (dalla Tappa 09): il treno fornisce due sistemi di riferimento solidali
// con la cassa, l'occhio del macchinista (cab) e il centro del treno (middle), a cui la
// camera si aggancia. Per averli già aggiornati prima del disegno, la posa del treno (cassa,
// carrelli, ruote) si calcola in update invece che in draw.
//
// Porte (dalla Tappa 10): con il tasto O, a treno fermo con tutta la sagoma sulla banchina,
// le ante delle porte sul lato della stazione ruotano attorno alle loro cerniere, nel grafo
// della scena, come le ruote attorno al loro asse.
//
// Cabine (dalla Tappa 12): il treno fornisce anche le matrici delle due cabine, in cui la
// scena disegna il banco di manovra (cab.hh).

#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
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
    float s = 0.0f;      // posizione del centro della cassa sul tracciato, in metri
    float speed = 0.0f;  // modulo della velocità, in m/s: il treno parte fermo
    float direction = 1.0f; // verso di marcia: +1 avanti, -1 indietro
    float limit = 0.0f;     // velocità consentita in questo momento (vedi limit_ahead)

    // tratto del tracciato in cui si possono aprire le porte: la banchina (Tappa 10)
    float platform_begin = 0.0f;
    float platform_end = 0.0f;

    // comandi attivi (true finché il tasto è premuto), come Camera::Motion
    struct Controls
    {
        bool accelerate = false;
        bool brake = false;
    };
    Controls controls;
    bool emergency = false; // freno di emergenza: resta attivo fino all'arresto
    bool pulling = false;   // trazione applicata in questo frame (dalla 12/2, per il motore)

private:
    // limiti di velocità (m/s) secondo il raggio della curva
    const float max_speed = 75.0f / 3.6f;        // rettilinei
    const float curve_speed = 50.0f / 3.6f;      // curve (raggio sotto 150 m)
    const float tight_curve_speed = 35.0f / 3.6f; // le due grandi curve alle estremità (raggio 50 m)
    const float traction = 1.2f;                // accelerazioni in m/s^2
    const float service_brake = 2.0f;
    const float emergency_brake = 3.0f;
    const float rolling_resistance = 0.05f;     // resistenza = a + b * v^2
    const float air_resistance = 0.0003f;
    const float half_length = 11.5f;            // metà della lunghezza del treno (22,6 m)

    std::vector<float> speed_limit; // limite di velocità per ogni metro del tracciato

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

    // Porte (Tappa 10): sul lato della banchina, a metà treno, due porte di due ante. Ogni
    // anta è un nodo del modello e ruota verso l'interno attorno a una cerniera verticale sul
    // suo bordo esterno. Cerniera e rotazione sono nel sistema del modello, la matrice del
    // nodo è relativa al padre: per questo serve anche il padre a riposo (vedi pose).
    struct Door
    {
        int node;
        glm::mat4 rest;
        glm::mat4 parent, parent_inverse;
        glm::vec3 hinge;
        float angle; // gradi, da chiusa ad aperta
    };
    std::vector<Door> doors;
    bool doors_open = false;     // comando: aperte o chiuse
    float door_position = 0.0f;  // 0 chiuse, 1 aperte
    const float door_time = 2.5f; // secondi per aprirle (o chiuderle) del tutto

    glm::mat4 body {1.0f}; // matrice di modello della cassa, calcolata in update

    // Camere del treno (Tappa 09), in coordinate del modello, dove la cabina anteriore
    // guarda verso -z (quindi la sinistra è -x). L'occhio del macchinista è al posto di guida
    // sul lato sinistro, allineato al vetro sinistro del parabrezza (x da -1,25 a -0,58: al
    // centro c'è la porta frontale), 1,55 m sopra il pavimento (y = -0,64) e 1,1 m dietro il
    // parabrezza (z = -11,1), a metà altezza dei vetri. Il centro del treno è il punto attorno
    // a cui gira la camera di inseguimento.
    const glm::vec3 driver_eye = {-0.9f, 0.9f, -10.0f};
    const glm::vec3 center = {0.0f, 1.0f, 0.0f};

public:
    Train (const std::string& file, const Track& track) :
        model (file)
    {
        // Tabella dei limiti, un valore per metro, calcolata una volta sola: a ogni frame il
        // controllo del tracciato davanti al treno è solo una lettura. Il raggio è 10 m diviso
        // l'angolo di cui gira la tangente in 10 m: misurato su 1 m, le piccole ondulazioni
        // della spline farebbero alternare curva e rettilineo ogni pochi metri. Le due grandi
        // curve hanno raggio 50 m, quelle della rientranza a nord almeno 64 m: la soglia di
        // 55 m le separa.
        const float base = 10.0f;
        for (int m = 0; m < (int) std::ceil (track.length ()); ++m) {
            float cos_turn = glm::dot (track.tangent (m - 0.5f * base), track.tangent (m + 0.5f * base));
            float radius = base / std::max (std::acos (std::min (cos_turn, 1.0f)), 1e-6f);
            speed_limit.push_back (radius < 55.0f ? tight_curve_speed
                                 : radius < 150.0f ? curve_speed : max_speed);
        }

        // i carrelli e le ruote si riconoscono dal nome dei nodi del glTF
        std::vector<Joint> bogies;
        for (size_t i = 0; i < model.nodes.size (); ++i) {
            const std::string& name = model.nodes[i].name;
            if (name.rfind ("bogie", 0) == 0) bogies.push_back ({(int) i, model.nodes[i].local});
            if (name.rfind ("wheel", 0) == 0) wheels.push_back ({(int) i, model.nodes[i].local});
        }
        if (bogies.size () != 2) {
            std::cerr << "Failure: the train model must have exactly two bogies" << std::endl;
            exit (1);
        }
        // nel modello la cabina anteriore guarda verso -z: il carrello anteriore è quello
        // con la z minore
        bool first_is_front = bogies[0].rest[3].z < bogies[1].rest[3].z;
        front_bogie = bogies[first_is_front ? 0 : 1];
        rear_bogie = bogies[first_is_front ? 1 : 0];

        // La banchina è a sinistra nel verso del tracciato, cioè sul lato -x del modello
        // (vedi pose). Lì le ante stanno a x = -1,25 m, larghe 40 cm, a coppie nei due vani
        // tra gli stipiti a |z| = 0,088 (il montante centrale) e |z| = 0,905. La cerniera sta
        // 1,5 cm dentro lo stipite (metà spessore dell'anta più 5 mm): aperta, l'anta resta
        // parallela allo stipite senza toccarlo. Il segno dell'angolo porta l'anta verso +x,
        // cioè verso l'interno del treno.
        const struct { const char* name; float hinge_z, angle; } leaves[] = {
            {"sidedoor_l.002_22",  0.890f, -90.0f}, {"sidedoor_r.002_23",  0.103f, 90.0f},
            {"sidedoor_l.003_25", -0.103f, -90.0f}, {"sidedoor_r.003_26", -0.890f, 90.0f}};
        for (const auto& l : leaves) {
            int i = model.find_node (l.name);
            if (i < 0 || model.nodes[i].parent < 0) {
                std::cerr << "Failure: door " << l.name << " not found in the train model" << std::endl;
                exit (1);
            }
            glm::mat4 parent = model.rest (model.nodes[i].parent);
            doors.push_back ({i, model.nodes[i].local, parent, glm::inverse (parent),
                              {-1.25f, 0.0f, l.hinge_z}, l.angle});
        }
    }

    // avanza di un frame; "s" e l'angolo delle ruote restano limitati (un giro), così non
    // perdono precisione dopo molti giri. L'angolo delle ruote è accumulato a parte: se lo
    // ricavassi da "s", a ogni giro del tracciato farebbe un salto.
    void update (float dt, const Track& track, float rail_top)
    {
        door_position = std::clamp (door_position + (doors_open ? dt : -dt) / door_time, 0.0f, 1.0f);

        limit = limit_ahead ();
        float a = -(rolling_resistance + air_resistance * speed * speed);
        pulling = !emergency && !controls.brake && controls.accelerate && speed < limit
               && door_position == 0.0f; // porte chiuse
        if (emergency)
            a -= emergency_brake;
        else if (controls.brake)
            a -= service_brake;
        else if (pulling)
            a += traction;
        if (speed > limit) // frenata automatica prima di una curva più lenta
            a = std::min (a, -service_brake);

        float before = speed;
        speed = std::max (0.0f, speed + a * dt);
        if (before <= limit) // accelerando non si supera il limite
            speed = std::min (speed, limit);
        if (speed == 0.0f)
            emergency = false;

        const float two_pi = 6.28318530718f;
        float step = direction * speed * dt;
        s = std::fmod (s + step, track.length ());
        if (s < 0.0f) // in marcia indietro oltre l'inizio del tracciato
            s += track.length ();
        wheel_angle = std::fmod (wheel_angle + step / wheel_radius, two_pi);
        pose (track, rail_top);
    }

    // invertitore di marcia: solo a treno fermo
    void reverse ()
    {
        if (speed == 0.0f)
            direction = -direction;
    }

    // Le porte si aprono solo a treno fermo con tutta la sagoma sulla banchina; chiudere si
    // può sempre. Finché non sono chiuse del tutto la trazione è bloccata (vedi update).
    void toggle_doors ()
    {
        bool at_platform = s - half_length >= platform_begin && s + half_length <= platform_end;
        if (doors_open || (speed == 0.0f && at_platform))
            doors_open = !doors_open;
    }

    void draw (LitProgram& lit) const
    {
        model.draw (lit, body);
    }

    // Sistemi di riferimento delle camere del treno (Tappa 09), orientati nel verso di marcia
    // come una camera: avanti è -z. In marcia indietro si guida dalla cabina opposta: il
    // modello è simmetrico, quindi basta ruotarlo di 180 gradi attorno al suo centro.
    glm::mat4 cab () const    { return heading () * fcg::translation (driver_eye); }
    glm::mat4 middle () const { return heading () * fcg::translation (center); }

    // Le due cabine (dalla Tappa 12), per il banco di manovra: matrici di modello del treno
    // girate in modo che la cabina voluta sia quella anteriore del modello. "driving" è quella
    // da cui si guida, nel verso di marcia; "rear" quella opposta.
    glm::mat4 driving_cab () const { return heading (); }
    glm::mat4 rear_cab () const    { return heading () * fcg::rotation_y (180.0f); }

private:
    glm::mat4 heading () const
    {
        return body * fcg::rotation_y (direction > 0.0f ? 0.0f : 180.0f);
    }

    // posizione della cassa, rotazione dei carrelli e delle ruote (fino alla Tappa 08 in draw)
    void pose (const Track& track, float rail_top)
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

        // porte: rotazione attorno alla cerniera nel sistema del modello, T(h) R_y T(-h),
        // portata nel sistema del padre P del nodo: P^-1 (rotazione) P (matrice a riposo)
        for (const Door& door : doors)
            model.nodes[door.node].local = door.parent_inverse * fcg::translation (door.hinge)
                                         * fcg::rotation_y (door_position * door.angle)
                                         * fcg::translation (-door.hinge) * door.parent * door.rest;

        // la cassa: sistema di riferimento sulla corda tra i perni, alla quota delle rotaie.
        // Il modello va girato di 180 gradi (la marcia è verso +z) e alzato fino a far
        // poggiare le ruote sulle rotaie (Tappa 06).
        body = frame_at (0.5f * (front + rear), dir, rail_top)
             * fcg::translation (0.0f, -model.min_y, 0.0f) * fcg::rotation_y (180.0f);
    }

    float limit_at (float x) const
    {
        int n = (int) speed_limit.size ();
        return speed_limit[(((int) std::floor (x)) % n + n) % n];
    }

    // Velocità consentita adesso. Sotto il treno, dalla coda al muso, vale il limite del
    // tracciato. Davanti al muso, un limite v_lim a distanza d si rispetta ancora se da v si
    // riesce a scendere a v_lim frenando in d metri: v <= sqrt(v_lim^2 + 2 * frenata * d).
    // Basta guardare avanti fino alla distanza di frenata verso il limite più basso.
    float limit_ahead () const
    {
        float allowed = max_speed;
        for (float x = -half_length; x <= half_length; x += 1.0f)
            allowed = std::min (allowed, limit_at (s + direction * x));
        float braking = std::max (0.0f, speed * speed - tight_curve_speed * tight_curve_speed)
                      / (2.0f * service_brake);
        for (float d = 1.0f; d <= braking + 1.0f; d += 1.0f) {
            float v = limit_at (s + direction * (half_length + d));
            allowed = std::min (allowed, std::sqrt (v * v + 2.0f * service_brake * d));
        }
        return allowed;
    }
};

#endif
