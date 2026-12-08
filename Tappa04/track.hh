#ifndef TRACK_HH
#define TRACK_HH

// Il tracciato (dalla Tappa 04): una curva chiusa a forma di fagiolo sul piano del terreno.
//
// La curva è una spline di Catmull-Rom chiusa: passa esattamente per i punti di controllo,
// e tra due punti consecutivi è un polinomio di terzo grado che dipende anche dai due punti
// vicini. Così la curva è liscia (tangente continua) anche nei punti di controllo.
//
// Il parametro "naturale" della spline (segmento + t in [0, 1]) non è proporzionale alla
// distanza percorsa: i segmenti hanno lunghezze diverse e anche dentro un segmento la
// velocità cambia. Per questo la curva si interroga con la lunghezza d'arco "s", cioè i metri
// percorsi dall'inizio del tracciato: una tabella costruita una volta sola traduce s nel
// parametro della spline. Servirà per far muovere il treno a velocità costante (Tappa 07)
// e serve già ora per campionare il tracciato a passi regolari.

#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

#include "mesh.hh"



class Track
{
private:
    // punti di controllo sul piano del terreno (x, z), in metri, percorsi in ordine;
    // dopo l'ultimo si torna al primo
    std::vector<glm::vec2> control;

    // tabella della lunghezza d'arco: per ogni campione, il parametro globale
    // u = segmento + t e i metri percorsi dall'inizio fino a lì
    std::vector<float> table_u;
    std::vector<float> table_s;
    float total_length = 0.0f;

    static const int samples_per_segment = 200;

public:
    Track ()
    {
        // Forma a fagiolo: i 26 punti sono presi a distanze uguali lungo un'ellisse di
        // semiassi 62 m (x) e 40 m (z), con una rientranza dolce sul lato nord (circa 6,5 m
        // rispetto ai "fianchi", larga una sessantina di metri). Il lato sud è poco curvo
        // (raggio di circa 96 m): lì andrà la stazione. Con questi punti il raggio di
        // curvatura minimo è di circa 20 m.
        control = {
            {  62.0f,    0.0f},
            {  59.1f,   11.8f},
            {  51.6f,   21.4f},
            {  41.0f,   27.4f},
            {  28.8f,   28.3f},
            {  16.9f,   25.4f},
            {   5.0f,   22.4f},
            {  -7.2f,   22.7f},
            { -19.1f,   26.1f},
            { -31.1f,   28.5f},
            { -43.1f,   26.6f},
            { -53.3f,   19.9f},
            { -60.1f,    9.7f},
            { -61.9f,   -2.3f},
            { -58.1f,  -13.9f},
            { -50.4f,  -23.3f},
            { -40.3f,  -30.4f},
            { -29.1f,  -35.3f},
            { -17.2f,  -38.4f},
            {  -5.0f,  -39.9f},
            {   7.3f,  -39.7f},
            {  19.4f,  -38.0f},
            {  31.2f,  -34.6f},
            {  42.3f,  -29.2f},
            {  52.0f,  -21.8f},
            {  59.2f,  -11.9f},
        };
        build_arc_length_table ();
    }

    // lunghezza totale del tracciato, in metri
    float length () const
    {
        return total_length;
    }

    const std::vector<glm::vec2>& control_points () const
    {
        return control;
    }

    // punto del tracciato dopo "s" metri dall'inizio (s può superare la lunghezza totale
    // o essere negativo: il tracciato è chiuso, quindi si fa il giro)
    glm::vec3 position (float s) const
    {
        glm::vec2 p = spline_point (u_at (s));
        return {p.x, 0.0f, p.y};
    }

    // direzione di marcia (unitaria) dopo "s" metri
    glm::vec3 tangent (float s) const
    {
        glm::vec2 d = glm::normalize (spline_derivative (u_at (s)));
        return {d.x, 0.0f, d.y};
    }

private:
    // i quattro punti che influenzano il segmento i (da P[i] a P[i+1]);
    // gli indici "girano" perché la curva è chiusa
    void segment_points (int i, glm::vec2& p0, glm::vec2& p1, glm::vec2& p2, glm::vec2& p3) const
    {
        int n = (int) control.size ();
        p0 = control[(i - 1 + n) % n];
        p1 = control[i % n];
        p2 = control[(i + 1) % n];
        p3 = control[(i + 2) % n];
    }

    // separa il parametro globale u = segmento + t
    void split (float u, int& i, float& t) const
    {
        int n = (int) control.size ();
        u = std::fmod (u, (float) n);
        if (u < 0.0f)
            u += (float) n;
        i = std::min ((int) u, n - 1);
        t = u - (float) i;
    }

    // Catmull-Rom: P(t) = 1/2 [ 2P1 + (P2 - P0) t + (2P0 - 5P1 + 4P2 - P3) t^2
    //                           + (-P0 + 3P1 - 3P2 + P3) t^3 ]
    glm::vec2 spline_point (float u) const
    {
        int i; float t;
        split (u, i, t);
        glm::vec2 p0, p1, p2, p3;
        segment_points (i, p0, p1, p2, p3);
        float t2 = t * t;
        float t3 = t2 * t;
        return 0.5f * (2.0f * p1
                       + (p2 - p0) * t
                       + (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t2
                       + (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * t3);
    }

    // derivata rispetto a t: dà la direzione della curva
    glm::vec2 spline_derivative (float u) const
    {
        int i; float t;
        split (u, i, t);
        glm::vec2 p0, p1, p2, p3;
        segment_points (i, p0, p1, p2, p3);
        float t2 = t * t;
        return 0.5f * ((p2 - p0)
                       + 2.0f * (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t
                       + 3.0f * (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * t2);
    }

    // Si percorre la curva a piccoli passi del parametro u e si sommano le lunghezze dei
    // segmentini: è un'approssimazione della lunghezza d'arco, tanto più precisa quanto più
    // i passi sono fitti (200 per segmento: passi di circa 6 cm).
    void build_arc_length_table ()
    {
        int n = (int) control.size ();
        int count = n * samples_per_segment;
        table_u.clear ();
        table_s.clear ();

        glm::vec2 previous = spline_point (0.0f);
        float s = 0.0f;
        for (int k = 0; k <= count; ++k) {
            float u = (float) n * (float) k / (float) count;
            glm::vec2 p = spline_point (u);
            s += glm::length (p - previous);
            previous = p;
            table_u.push_back (u);
            table_s.push_back (s);
        }
        total_length = s;
    }

    // dalla lunghezza d'arco al parametro della spline: ricerca binaria nella tabella,
    // poi interpolazione lineare tra i due campioni vicini
    float u_at (float s) const
    {
        s = std::fmod (s, total_length);
        if (s < 0.0f)
            s += total_length;

        auto it = std::upper_bound (table_s.begin (), table_s.end (), s);
        if (it == table_s.begin ())
            return table_u.front ();
        if (it == table_s.end ())
            return table_u.back ();

        size_t k = (size_t) (it - table_s.begin ());
        float s0 = table_s[k - 1];
        float s1 = table_s[k];
        float a = (s1 > s0) ? (s - s0) / (s1 - s0) : 0.0f;
        return table_u[k - 1] + a * (table_u[k] - table_u[k - 1]);
    }
};



// La linea guida del tracciato: punti presi ogni "step" metri lungo la curva, uniti da
// segmenti (GL_LINE_LOOP chiude da solo l'ultimo punto con il primo).
// La linea è sollevata di "height" metri sopra il prato, altrimenti linea e terreno
// avrebbero la stessa profondità e si contenderebbero i pixel (z-fighting).
inline GPUMesh make_track_line (const Track& track, float step = 0.5f, float height = 0.1f)
{
    int count = std::max (3, (int) std::ceil (track.length () / step));
    std::vector<float> vertices;
    std::vector<unsigned int> indices;
    for (int k = 0; k < count; ++k) {
        float s = track.length () * (float) k / (float) count;
        glm::vec3 p = track.position (s);
        // normale verso l'alto e uv nulle: la linea non è illuminata e non ha texture
        vertices.insert (vertices.end (), {p.x, height, p.z, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f});
        indices.push_back ((unsigned int) k);
    }
    return GPUMesh (vertices, indices, GL_LINE_LOOP);
}

#endif
