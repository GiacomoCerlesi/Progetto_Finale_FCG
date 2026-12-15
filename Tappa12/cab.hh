#ifndef CAB_HH
#define CAB_HH

// Il banco di manovra della cabina di guida (dalla Tappa 12).
//
// Nel modello del treno la cabina è vuota: davanti al macchinista c'è solo la parete sotto il
// parabrezza. Il banco è costruito con le primitive del progetto (append_box), nel sistema di
// riferimento del modello, dove la cabina anteriore guarda verso -z e il posto di guida è sul
// lato sinistro (-x). È fatto di:
// - la cassa, dal pavimento all'altezza della vita;
// - il leggio, un piano inclinato che sale dalla cassa fino al davanzale del parabrezza;
// - due leve (freno a sinistra, trazione a destra), ferme: sono solo d'arredo;
// - il tachimetro, una cassetta con il quadrante (una texture) e la lancetta, che gira con la
//   velocità del treno: la sola parte che cambia a ogni frame.
//
// Misure prese sul modello: pavimento a y = -0,64; parete sotto il parabrezza a z = -11,05;
// fondo del vetro a y = 0,53; il posto di guida è una nicchia tra x = -1,37 e x = -0,53, e
// l'occhio del macchinista (Tappa 09) è a (-0,9; 0,9; -10). La camera della cabina guarda
// appena verso il basso e vede fino a circa 27 gradi sotto l'orizzonte, mentre il fondo del
// vetro è a 21 gradi: il quadrante è nella fascia tra i due, davanti all'occhio, e copre solo
// il bordo inferiore del vetro.

#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "lit.hh"
#include "matrices.hh"
#include "mesh.hh"
#include "texture.hh"



class DriverDesk
{
private:
    // la cassa: larga quanto la nicchia meno 4 cm per lato, profonda 59 cm
    const float left = -1.33f, right = -0.57f;
    const float floor_y = -0.64f;
    const float wall_z = -11.04f;   // 1 cm davanti alla parete
    const float edge_z = -10.45f;   // bordo verso il macchinista
    const float body_top = 0.20f;   // 84 cm dal pavimento
    const float sill_y = 0.50f;     // il leggio arriva al davanzale, sotto il vetro

    // il tachimetro: cassetta verticale piantata nel leggio, quadrante sulla faccia davanti
    const glm::vec3 dial_center = {-0.90f, 0.565f, -10.89f}; // sulla faccia della cassetta
    const float dial_size = 0.15f;  // lato del quadrato con la texture (diametro del quadrante)
    const float box_depth = 0.10f;

    // la scala del quadrante: 0-100 km/h su 240 gradi, lo 0 in basso a sinistra
    const float full_scale = 100.0f;
    const float sweep = 240.0f;

    Texture dial_texture;

public:
    GPUMesh body;    // la cassa
    GPUMesh panel;   // leggio, cassetta del tachimetro e aste delle leve
    GPUMesh knobs;   // pomelli delle leve
    GPUMesh dial;    // quadrante
    GPUMesh needle;  // lancetta, con il perno al centro del quadrante

    Material body_material;
    Material panel_material;
    Material knob_material;
    Material dial_material;
    Material needle_material;

    explicit DriverDesk (const std::string& textures_dir) :
        dial_texture (textures_dir + "tachimetro.png"),
        body (make_body ()),
        panel (make_panel ()),
        knobs (make_knobs ()),
        dial (make_dial ()),
        needle (make_needle ())
    {
        body_material.color = {0.24f, 0.26f, 0.30f};      // grigio azzurro, come le pareti
        // il colore del leggio è quello dello sfondo della texture del quadrante: la
        // cassetta e il quadrante sembrano un pezzo solo
        panel_material.color = {38.0f / 255.0f, 40.0f / 255.0f, 44.0f / 255.0f};
        panel_material.specular = {0.15f, 0.15f, 0.15f};
        panel_material.shininess = 32.0f;
        knob_material.color = {0.75f, 0.12f, 0.10f};
        knob_material.specular = {0.40f, 0.40f, 0.40f};
        knob_material.shininess = 64.0f;
        dial_material.texture = &dial_texture;
        needle_material.color = {0.95f, 0.40f, 0.08f};    // arancione, ben visibile sul bianco
    }

    // Disegna il banco nella cabina di "place" (la matrice di modello del treno, girata se
    // serve verso la cabina voluta). La lancetta segna "kmh": la sua matrice è place, poi lo
    // spostamento al centro del quadrante, poi una rotazione attorno al perno (asse z).
    void draw (LitProgram& lit, const glm::mat4& place, float kmh) const
    {
        lit.draw (body, place, body_material);
        lit.draw (panel, place, panel_material);
        lit.draw (knobs, place, knob_material);
        lit.draw (dial, place, dial_material);

        // a 0 km/h la lancetta è girata di 120 gradi in senso antiorario rispetto a "su", a
        // fondo scala di 120 gradi in senso orario
        float angle = 0.5f * sweep - sweep * std::clamp (kmh, 0.0f, full_scale) / full_scale;
        lit.draw (needle, place * fcg::translation (dial_center) * fcg::rotation_z (angle),
                  needle_material);
    }

private:
    GPUMesh make_body () const
    {
        std::vector<float> vertices;
        std::vector<unsigned int> indices;
        append_box (vertices, indices,
                    fcg::translation (0.5f * (left + right), 0.5f * (floor_y + body_top), 0.5f * (wall_z + edge_z)),
                    {right - left, body_top - floor_y, edge_z - wall_z});
        return GPUMesh (vertices, indices);
    }

    GPUMesh make_panel () const
    {
        std::vector<float> vertices;
        std::vector<unsigned int> indices;

        // Il leggio: una lastra spessa 3 cm che va dal bordo della cassa (in basso, verso il
        // macchinista) al davanzale (in alto, contro la parete). È una scatola ruotata attorno
        // all'asse x: la rotazione porta la sua lunghezza (lungo -z) a salire verso la parete.
        // La faccia superiore deve passare per i due bordi: il centro scende di metà spessore
        // lungo la normale.
        const float thickness = 0.03f;
        const glm::vec3 low = {0.0f, body_top, edge_z}, high = {0.0f, sill_y, wall_z};
        const float length = glm::length (high - low);
        const float slope = glm::degrees (std::atan2 (sill_y - body_top, edge_z - wall_z));
        const glm::mat4 tilt = fcg::rotation_x (slope);
        const glm::vec3 normal = glm::vec3 (tilt * glm::vec4 (0.0f, 1.0f, 0.0f, 0.0f));
        const glm::vec3 middle = 0.5f * (low + high) - 0.5f * thickness * normal;
        append_box (vertices, indices,
                    fcg::translation (0.5f * (left + right), middle.y, middle.z) * tilt,
                    {right - left, thickness, length});

        // La cassetta del tachimetro: verticale, con il fondo dentro il leggio (che lì è
        // inclinato) e la faccia davanti in dial_center. Sporge 2 cm attorno al quadrante.
        const float box_size = dial_size + 0.02f;
        const float box_bottom = 0.40f;
        const float box_top = dial_center.y + 0.5f * box_size;
        append_box (vertices, indices,
                    fcg::translation (dial_center.x, 0.5f * (box_bottom + box_top), dial_center.z - 0.5f * box_depth),
                    {box_size, box_top - box_bottom, box_depth});

        // le aste delle leve, piantate nel leggio a metà della sua lunghezza
        for (float x : lever_x ())
            append_box (vertices, indices, lever_place (x, 0.06f), {0.015f, 0.12f, 0.015f});

        return GPUMesh (vertices, indices);
    }

    GPUMesh make_knobs () const
    {
        std::vector<float> vertices;
        std::vector<unsigned int> indices;
        for (float x : lever_x ())
            append_box (vertices, indices, lever_place (x, 0.13f), {0.04f, 0.03f, 0.04f});
        return GPUMesh (vertices, indices);
    }

    // il freno a sinistra del tachimetro, la trazione a destra
    std::vector<float> lever_x () const { return {left + 0.10f, right - 0.10f}; }

    // un punto della leva ad altezza h sopra il leggio, a metà della sua lunghezza
    glm::mat4 lever_place (float x, float h) const
    {
        return fcg::translation (x, 0.5f * (body_top + sill_y) + h, 0.5f * (edge_z + wall_z));
    }

    // Un quadrato con tutta la texture, 2 mm davanti alla faccia della cassetta (così non si
    // mescola con lei nel depth buffer), rivolto verso il macchinista (+z). Come per il
    // cartello della stazione non uso append_box, che ripete la texture in metri. Guardando
    // da +z la destra è +x; v = 0 è il fondo dell'immagine (capovolta al caricamento).
    GPUMesh make_dial () const
    {
        const float h = 0.5f * dial_size;
        const float corners[4][4] = {{-h, -h, 0, 0}, {h, -h, 1, 0}, {h, h, 1, 1}, {-h, h, 0, 1}};
        std::vector<float> vertices;
        for (const auto& c : corners)
            vertices.insert (vertices.end (), {dial_center.x + c[0], dial_center.y + c[1], dial_center.z + 0.002f,
                                               0.0f, 0.0f, 1.0f, c[2], c[3]});
        return GPUMesh (vertices, {0, 1, 2, 0, 2, 3});
    }

    // La lancetta nel suo sistema: il perno nell'origine, la punta verso +y. Una codina di
    // 1,2 cm sporge dietro il perno, come nei tachimetri veri; un quadratino copre il perno.
    // Sta 4-5 mm davanti al quadrante.
    GPUMesh make_needle () const
    {
        const float length = 0.062f, tail = 0.012f;
        std::vector<float> vertices;
        std::vector<unsigned int> indices;
        append_box (vertices, indices, fcg::translation (0.0f, 0.5f * length - tail, 0.004f),
                    {0.005f, length, 0.002f});
        append_box (vertices, indices, fcg::translation (0.0f, 0.0f, 0.005f), {0.014f, 0.014f, 0.002f});
        return GPUMesh (vertices, indices);
    }
};

#endif
