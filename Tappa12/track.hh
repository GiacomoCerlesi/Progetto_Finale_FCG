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
        // Forma a fagiolo allungato (riprogettata: la prima versione era lunga 319 m, senza
        // rettilineo e con curve strette). I 100 punti sono presi a distanze uguali (circa
        // 8 m) lungo una forma disegnata come una linea ferroviaria vera:
        // - due rettilinei di 200 m, a sud e a nord; quello a sud resta dritto per quasi
        //   200 m e lì andrà la stazione;
        // - alle estremità, curve di raggio 50 m precedute e seguite da curve di raccordo
        //   (clotoidi) lunghe 40 m, in cui la curvatura cresce gradualmente da zero: senza
        //   raccordo, nel punto in cui il rettilineo diventa curva la spline si "stringe";
        // - sul rettilineo nord, una rientranza dolce di 16 m larga 200 m, che dà la forma
        //   a fagiolo.
        // Il tracciato è lungo circa 798 m e il raggio di curvatura minimo della spline è di
        // circa 43 m. Le coordinate hanno due decimali: arrotondate di più creerebbero
        // piccole pieghe.
        control = {
            {  169.90f,    0.00f},  {  169.27f,    7.95f},  {  167.38f,   15.69f},  {  164.28f,   23.04f},
            {  160.05f,   29.80f},  {  154.81f,   35.80f},  {  148.67f,   40.89f},  {  141.81f,   44.95f},
            {  134.39f,   47.87f},  {  126.64f,   49.74f},  {  118.73f,   50.78f},  {  110.76f,   51.22f},
            {  102.78f,   51.32f},  {   94.80f,   51.33f},  {   86.82f,   51.30f},  {   78.84f,   51.14f},
            {   70.87f,   50.72f},  {   62.94f,   49.86f},  {   55.08f,   48.50f},  {   47.32f,   46.62f},
            {   39.67f,   44.37f},  {   32.07f,   41.91f},  {   24.46f,   39.51f},  {   16.76f,   37.42f},
            {    8.92f,   35.94f},  {    0.97f,   35.33f},  {   -7.00f,   35.71f},  {  -14.87f,   36.99f},
            {  -22.60f,   38.96f},  {  -30.23f,   41.32f},  {  -37.82f,   43.78f},  {  -45.45f,   46.11f},
            {  -53.18f,   48.08f},  {  -61.02f,   49.58f},  {  -68.94f,   50.55f},  {  -76.91f,   51.07f},
            {  -84.88f,   51.28f},  {  -92.86f,   51.32f},  { -100.84f,   51.33f},  { -108.82f,   51.27f},
            { -116.80f,   50.93f},  { -124.73f,   50.06f},  { -132.53f,   48.41f},  { -140.05f,   45.76f},
            { -147.07f,   41.98f},  { -153.40f,   37.13f},  { -158.87f,   31.33f},  { -163.35f,   24.74f},
            { -166.73f,   17.52f},  { -168.92f,    9.85f},  { -169.87f,    1.94f},  { -169.54f,   -6.03f},
            { -167.95f,  -13.84f},  { -165.14f,  -21.30f},  { -161.18f,  -28.22f},  { -156.17f,  -34.42f},
            { -150.24f,  -39.75f},  { -143.53f,  -44.06f},  { -136.23f,  -47.26f},  { -128.54f,  -49.37f},
            { -120.66f,  -50.59f},  { -112.70f,  -51.16f},  { -104.72f,  -51.32f},  {  -96.74f,  -51.33f},
            {  -88.76f,  -51.33f},  {  -80.78f,  -51.33f},  {  -72.79f,  -51.33f},  {  -64.81f,  -51.33f},
            {  -56.83f,  -51.33f},  {  -48.85f,  -51.33f},  {  -40.87f,  -51.33f},  {  -32.89f,  -51.33f},
            {  -24.91f,  -51.33f},  {  -16.93f,  -51.33f},  {   -8.95f,  -51.33f},  {   -0.97f,  -51.33f},
            {    7.01f,  -51.33f},  {   14.99f,  -51.33f},  {   22.97f,  -51.33f},  {   30.95f,  -51.33f},
            {   38.94f,  -51.33f},  {   46.92f,  -51.33f},  {   54.90f,  -51.33f},  {   62.88f,  -51.33f},
            {   70.86f,  -51.33f},  {   78.84f,  -51.33f},  {   86.82f,  -51.33f},  {   94.80f,  -51.33f},
            {  102.78f,  -51.32f},  {  110.76f,  -51.22f},  {  118.73f,  -50.78f},  {  126.64f,  -49.74f},
            {  134.39f,  -47.87f},  {  141.81f,  -44.95f},  {  148.67f,  -40.89f},  {  154.81f,  -35.80f},
            {  160.05f,  -29.80f},  {  164.28f,  -23.04f},  {  167.38f,  -15.69f},  {  169.27f,   -7.95f},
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



// Sistema di riferimento con origine nel punto "p" del tracciato, alla quota "height", e
// direzione di marcia "t" (orizzontale e unitaria). È una matrice di rotazione + traslazione
// le cui colonne sono gli assi locali: x = sinistra, y = alto, z = direzione di marcia, e
// l'origine. Porta nel mondo qualunque oggetto descritto in quel sistema: una traversina,
// la cassa del treno. È anche la convenzione del glTF: davanti +z, sinistra +x.
// x = sinistra e non destra: con le colonne (destra, alto, avanti) il determinante sarebbe
// -1, cioè una riflessione (destra x alto = indietro), che specchia gli oggetti e inverte
// l'ordine dei loro vertici. Con (sinistra, alto, avanti) la terna è destrorsa:
// sinistra x alto = avanti.
inline glm::mat4 frame_at (glm::vec3 p, glm::vec3 t, float height)
{
    glm::vec3 left = {t.z, 0.0f, -t.x};
    return glm::mat4 (glm::vec4 (left, 0.0f),
                      glm::vec4 (0.0f, 1.0f, 0.0f, 0.0f),
                      glm::vec4 (t, 0.0f),
                      glm::vec4 (p.x, height, p.z, 1.0f));
}

// il sistema di riferimento del binario dopo "s" metri (dalla Tappa 06)
inline glm::mat4 track_frame (const Track& track, float s, float height)
{
    return frame_at (track.position (s), track.tangent (s), height);
}



// La linea guida del tracciato: punti presi ogni "step" metri lungo la curva, uniti da
// segmenti. Per chiudere il giro il primo punto è ripetuto in fondo agli indici e si
// disegna una spezzata (GL_LINE_STRIP). In origine usavo GL_LINE_LOOP, che chiude da solo
// l'ultimo punto con il primo, ma su alcuni driver (OpenGL tradotto in DirectX sotto WSL)
// con molti vertici il loop viene simulato male e compare un segmento spurio che parte dal
// primo punto: con la chiusura esplicita il risultato non dipende più dal driver.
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
    indices.push_back (0); // chiude il giro
    return GPUMesh (vertices, indices, GL_LINE_STRIP);
}

// Estrusione lungo il tracciato (dalla Tappa 05; nella sottotappa 4/2 era make_ballast).
// Una sezione trasversale, data come spezzata di punti (spostamento laterale, quota) vista
// nella direzione di marcia, viene fatta scorrere lungo la curva; le sezioni consecutive
// sono unite da triangoli. La stessa funzione costruisce la massicciata e le due rotaie:
// cambia solo la sezione.
//
// - I punti della sezione vanno elencati da sinistra a destra passando SOPRA (verso
//   orario visto nella direzione di marcia): così ogni lato, ruotato di 90 gradi, dà la
//   normale verso l'esterno. Per una sezione chiusa basta ripetere il primo punto in fondo.
// - Ogni lato della sezione è una faccia con vertici propri: gli spigoli restano vivi.
// - "step": distanza tra due sezioni consecutive, in metri di lunghezza d'arco.
// - "tile": lato (circa) coperto da una copia della texture, in metri.
inline GPUMesh make_sweep (const Track& track, const std::vector<glm::vec2>& section,
                           float step = 0.5f, float tile = 1.5f)
{
    // coordinata u di ogni punto della sezione: distanza percorsa lungo il contorno,
    // così la texture continua senza salti da una faccia all'altra
    std::vector<float> section_u (section.size (), 0.0f);
    for (size_t j = 1; j < section.size (); ++j)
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

    for (size_t face = 0; face + 1 < section.size (); ++face) {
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

            for (int end = 0; end < 2; ++end) {
                glm::vec2 q = end ? b : a;
                glm::vec3 w = p + q.x * right + q.y * up;
                float u = section_u[face + end] / v_tile;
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
