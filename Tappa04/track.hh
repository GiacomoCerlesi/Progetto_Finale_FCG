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
        // Forma a fagiolo allungato (revisione: la prima versione era più corta, 319 m, e
        // senza rettilineo). I 48 punti sono presi a distanze uguali (circa 8,3 m) lungo una
        // forma disegnata come una linea ferroviaria vera:
        // - due rettilinei di 83 m, a sud e a nord; quello a sud resta dritto per circa 68 m
        //   e lì andrà la stazione;
        // - alle estremità, curve di raggio 30 m precedute e seguite da curve di raccordo
        //   (clotoidi) lunghe 22 m, in cui la curvatura cresce gradualmente da zero: senza
        //   raccordo, nel punto in cui il rettilineo diventa curva la spline si "stringe";
        // - sul rettilineo nord, una rientranza dolce di 5 m larga 80 m, che dà la forma a
        //   fagiolo.
        // Il tracciato è lungo 399,3 m e il raggio di curvatura minimo della spline è di
        // circa 23,6 m. Le coordinate hanno due decimali: arrotondate di più creerebbero
        // piccole pieghe.
        control = {
            {  82.46f,    0.00f},  {  81.32f,    8.21f},  {  77.97f,   15.79f},  {  72.67f,   22.17f},
            {  65.83f,   26.86f},  {  57.97f,   29.53f},  {  49.72f,   30.53f},  {  41.41f,   30.67f},
            {  33.10f,   30.31f},  {  24.87f,   29.10f},  {  16.70f,   27.53f},  {   8.49f,   26.20f},
            {   0.20f,   25.67f},  {  -8.10f,   26.16f},  { -16.32f,   27.46f},  { -24.49f,   29.03f},
            { -32.71f,   30.27f},  { -41.02f,   30.67f},  { -49.33f,   30.55f},  { -57.59f,   29.61f},
            { -65.48f,   27.03f},  { -72.38f,   22.43f},  { -77.76f,   16.13f},  { -81.21f,    8.58f},
            { -82.46f,    0.39f},  { -81.42f,   -7.84f},  { -78.17f,  -15.47f},  { -72.95f,  -21.91f},
            { -66.17f,  -26.69f},  { -58.35f,  -29.45f},  { -50.11f,  -30.51f},  { -41.79f,  -30.67f},
            { -33.47f,  -30.67f},  { -25.15f,  -30.67f},  { -16.83f,  -30.67f},  {  -8.51f,  -30.67f},
            {  -0.20f,  -30.67f},  {   8.12f,  -30.67f},  {  16.44f,  -30.67f},  {  24.76f,  -30.67f},
            {  33.08f,  -30.67f},  {  41.40f,  -30.67f},  {  49.72f,  -30.53f},  {  57.97f,  -29.53f},
            {  65.82f,  -26.86f},  {  72.66f,  -22.18f},  {  77.96f,  -15.80f},  {  81.31f,   -8.22f},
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

// La massicciata (dalla sottotappa 4/2): il letto di pietrisco su cui poggeranno traversine
// e rotaie. È un "estruso": una sezione trasversale a forma di trapezio viene fatta scorrere
// lungo la curva, e le sezioni consecutive vengono unite da triangoli.
//
//   sezione trasversale (vista nella direzione di marcia):
//
//               +----------+----------+        <- cima, y = height (larga 2 * top_half_width)
//              /           |           \ scarpata
//             /            | asse       \ scarpata
//   ---------+-------------+-------------+---  <- prato, y = 0 (base larga 2 * bottom_half_width)
//
// La base parte poco sotto il prato (y = -bury), così tra massicciata e prato non resta
// nessuna fessura.
struct BallastProfile
{
    float top_half_width = 1.7f;    // metà della larghezza in cima (3,4 m in tutto)
    float bottom_half_width = 2.4f; // metà della larghezza alla base (4,8 m in tutto)
    float height = 0.35f;           // altezza sopra il prato
    float bury = 0.05f;             // quanto la base scende sotto il prato
};

// "step": distanza tra due sezioni consecutive, in metri di lunghezza d'arco.
// "tile": lato (circa) coperto da una copia della texture, in metri.
inline GPUMesh make_ballast (const Track& track, const BallastProfile& profile = BallastProfile (),
                             float step = 0.5f, float tile = 1.5f)
{
    // la sezione, da sinistra a destra: (spostamento laterale, quota)
    const glm::vec2 section[4] = {
        {-profile.bottom_half_width, -profile.bury},
        {-profile.top_half_width,     profile.height},
        { profile.top_half_width,     profile.height},
        { profile.bottom_half_width, -profile.bury},
    };

    // coordinata u di ogni punto della sezione: distanza percorsa lungo il contorno,
    // così la texture continua senza salti da una faccia all'altra
    float section_u[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    for (int j = 1; j < 4; ++j)
        section_u[j] = section_u[j - 1] + glm::length (section[j] - section[j - 1]);

    // Lungo il tracciato la coordinata v vale s / tile. Alla fine del giro v deve essere un
    // numero intero, altrimenti nel punto in cui il tracciato si chiude la texture farebbe
    // un salto: si ritocca "tile" in modo che nel giro ci stia un numero intero di copie.
    const float length = track.length ();
    const float copies = std::max (1.0f, std::round (length / tile));
    const float v_tile = length / copies;

    const int rings = std::max (3, (int) std::ceil (length / step));

    std::vector<float> vertices;
    std::vector<unsigned int> indices;

    // tre facce: scarpata sinistra, cima, scarpata destra
    for (int face = 0; face < 3; ++face) {
        glm::vec2 a = section[face];
        glm::vec2 b = section[face + 1];

        // normale della faccia nel piano della sezione: il lato a->b ruotato di 90 gradi
        // verso l'esterno
        glm::vec2 e = b - a;
        glm::vec2 n_local = glm::normalize (glm::vec2 (-e.y, e.x));

        unsigned int first = (unsigned int) (vertices.size () / 8);

        // l'ultima sezione (k = rings) coincide con la prima, ma ha v = copies: è un
        // vertice duplicato che serve solo a chiudere la texture senza salti
        for (int k = 0; k <= rings; ++k) {
            float s = length * (float) k / (float) rings;
            glm::vec3 p = track.position (s);
            glm::vec3 t = track.tangent (s);
            glm::vec3 right = {-t.z, 0.0f, t.x};   // orizzontale, perpendicolare alla marcia
            glm::vec3 up = {0.0f, 1.0f, 0.0f};
            glm::vec3 n = n_local.x * right + n_local.y * up;
            float v = s / v_tile;

            for (const glm::vec2& q : {a, b}) {
                glm::vec3 w = p + q.x * right + q.y * up;
                float u = ((q == a) ? section_u[face] : section_u[face + 1]) / v_tile;
                vertices.insert (vertices.end (), {w.x, w.y, w.z, n.x, n.y, n.z, u, v});
            }
        }

        // tra la sezione k e la k+1 due triangoli, antiorari visti da fuori
        // (A = punto a, B = punto b della sezione)
        for (int k = 0; k < rings; ++k) {
            unsigned int a0 = first + 2 * (unsigned int) k;
            unsigned int b0 = a0 + 1;
            unsigned int a1 = a0 + 2;
            unsigned int b1 = a0 + 3;
            indices.insert (indices.end (), {a0, b0, b1, a0, b1, a1});
        }
    }
    return GPUMesh (vertices, indices);
}

#endif
