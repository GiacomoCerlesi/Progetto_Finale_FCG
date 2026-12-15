# Relazione – Simulatore di modellino di treno

Progetto finale del corso di **Fondamenti di Computer Graphics** (UniGe, a.a. 2025/26).
Per compilare ed eseguire il progetto e per l'elenco dei comandi vedere il [README](README.md).

## Indice

1. [Scopo del progetto](#1-scopo-del-progetto)
2. [Organizzazione del lavoro](#2-organizzazione-del-lavoro)
3. [Tappa 01 – La tela](#3-tappa-01--la-tela)
4. [Tappa 02 – Il prato](#4-tappa-02--il-prato)
5. [Tappa 03 – La luce](#5-tappa-03--la-luce)
6. [Tappa 04 – Il tracciato](#6-tappa-04--il-tracciato)
7. [Tappa 05 – I binari](#7-tappa-05--i-binari)
8. [Tappa 06 – Il treno](#8-tappa-06--il-treno)
9. [Tappa 07 – Il movimento](#9-tappa-07--il-movimento)
10. [Tappa 08 – La guida](#10-tappa-08--la-guida)
11. [Tappa 09 – Le camere del treno](#11-tappa-09--le-camere-del-treno)
12. [Tappa 10 – La stazione](#12-tappa-10--la-stazione)
13. [Tappa 11 – Il paesaggio](#13-tappa-11--il-paesaggio)
14. [Tappa 12 – La cabina di guida](#14-tappa-12--la-cabina-di-guida)
15. [Risorse esterne e codice non sviluppato autonomamente](#15-risorse-esterne-e-codice-non-sviluppato-autonomamente)

---

## 1. Scopo del progetto

Ho sviluppato un **simulatore 3D di un modellino di treno**, scritto in C++ con SFML 3.0
(finestra e input), OpenGL 4.1 core con glad (grafica) e GLM (calcoli).

L'idea nasce dal suggerimento dei docenti: un terreno, un sistema di rotaie, un treno che le
percorre, dei comandi per guidarlo e due sistemi di camera, uno libero e uno legato al treno.
Il piano concordato prevedeva un plastico piatto, un tracciato chiuso a forma di fagiolo senza
scambi, un treno guidato a mano con inerzia, una piccola stazione, alcuni edifici come punti di
riferimento, una camera libera e una dal treno.

Il piano è cambiato in un punto: il treno doveva essere una locomotiva con due carrozze costruite
da primitive; su consiglio dei docenti è diventato un'**automotrice** letta da un modello 3D
scaricato (Tappa 06), che viaggia da sola. Le tappe sono quindi 11, più una dodicesima, la
cabina di guida, che ho aggiunto alla fine.

![Il risultato finale: il tracciato, la stazione con il treno fermo, il quartiere, le strade e i campi](docs/img/tappa11.png)

Il mio obiettivo non era il realismo fotografico, ma una scena chiara e curata, costruita per
passi.

## 2. Organizzazione del lavoro

Ho seguito la struttura "a cartelle" delle regole d'esame: ogni cartella `TappaXX/` è una
versione completa e autonoma del programma, nata come copia della precedente; la cartella
`risorse/` (shader, texture e modelli) è comune e i programmi la cercano con il percorso relativo
`../risorse/`; un solo `CMakeLists.txt`, ricavato da quello dei laboratori, compila tutte le
tappe con un unico comando. Alcune tappe sono divise in **sottotappe** (3/1, 3/2, …): passi
successivi nella stessa cartella, ognuno con il suo commit.

Sono partito dal codice del **Laboratorio 07** (`05_raw_mouse_input`): finestra e contesto
OpenGL, caricamento degli shader, camera in prima persona, matrici e mesh sulla GPU. Ho scartato
le parti legate agli esercizi (trackball, stanza con i tavoli, modelli `.off`, cambio di shader).

Mi sono dato due regole:

- **Uno shader già usato da una tappa non si modifica più.** La cartella `risorse/` è condivisa:
  cambiando uno shader cambierei anche le tappe precedenti. Quando serve uno shader diverso ne
  creo uno nuovo (`ground_textured`, `sun`, `lit`, `flat`).
- **Codice diviso per responsabilità** (dalla Tappa 03): un solo `main.cpp` per tappa più header
  `.hh`, come nei laboratori. `scene.hh` contiene il mondo, `input.hh` tastiera e mouse,
  `camera.hh`, `mesh.hh`, `texture.hh`, `shaders.hh`, `matrices.hh` i componenti di base, e ogni
  tappa aggiunge i suoi moduli (`sun.hh`, `lit.hh`, `track.hh`, `railway.hh`, `model.hh`,
  `train.hh`, `station.hh`, `landscape.hh`).

---

## 3. Tappa 01 – La tela

Il primo obiettivo era la "tela" su cui costruire il resto: una finestra con il cielo, un
terreno piatto e una camera libera per muoversi sopra di esso.

![Tappa 01](docs/img/tappa01.png)

### Cosa aggiunge

- Finestra 1280×720 con contesto **OpenGL 4.1 core**; il **cielo** è il colore di sfondo.
- **Terreno** a forma di disco di raggio 300 m, generato nel codice.
- **Camera libera** in prima persona: `W A S D` sul piano, `E Q` in verticale, rotazione
  trascinando con il tasto sinistro del mouse o con le frecce, zoom con la rotella e tre
  obiettivi (`1 2 3`), `R` per tornare alla posizione iniziale.

### Le scelte che ho fatto

- **Un terreno circolare.** All'inizio era un quadrato di 200 m. Arrivato ai binari (Tappa 05)
  lo spazio era poco e dall'alto si vedevano gli angoli, la "fine del mondo": l'ho rivisto in un
  **disco di raggio 300 m**, un ventaglio di 128 triangoli con un vertice nel centro, che si
  scosta dal cerchio vero di meno di 10 cm.
- **Una scacchiera calcolata nello shader.** Senza luce né texture un terreno di un solo colore
  è una macchia piatta, e non si percepisce il movimento: `ground_checker.frag` alterna due verdi
  a riquadri di 10 m in base alla posizione nel mondo.
- **Movimento indipendente dal computer:** metri e gradi al secondo moltiplicati per il tempo del
  frame, limitato a 0,1 s per evitare salti dopo una pausa. I tasti sono letti per posizione
  fisica (*scancode*), le diagonali normalizzate, la camera non scende sotto 0,5 m, e alla
  perdita del focus tutti i movimenti si fermano.

### Problemi riscontrati e soluzioni

**Difetti del codice del Lab07**, pensato per osservare un oggetto vicino all'origine e non per
muoversi in un mondo ampio:

| Problema nel Lab07 | Come l'ho risolto |
|---|---|
| piani di ritaglio legati alla distanza dall'origine (il vicino scendeva a 0,0001), con perdita di precisione della profondità | piani fissi a 0,1 m e 1000 m |
| `rotation_z` deformava invece di ruotare | formula corretta |
| funzioni di `matrices.hh` non `inline`: con più file inclusi, "duplicate symbol" | tutte `inline` |
| lo stesso indicatore comandava zoom e avanzamento | comandi separati |
| shader cercati nella cartella di lancio | percorsi relativi `../risorse/` |

**La rotazione con il mouse.** Il metodo del Lab07 bloccava e nascondeva il cursore e leggeva il
movimento "grezzo" del mouse; sotto WSL, dove sviluppo, la vista diventava incontrollabile, e su
macOS serviva una libreria di sistema in più. La soluzione finale è **ruotare trascinando con il
tasto sinistro**, come nei programmi di modellazione: uso il normale evento `MouseMoved` e la
differenza tra due posizioni del cursore, che resta visibile e libero. Funziona allo stesso modo
su tutti i sistemi e lascia la tastiera libera per guidare il treno.

---

## 4. Tappa 02 – Il prato

La scacchiera lascia il posto a un vero prato: il terreno è ricoperto da una texture d'erba.

![Tappa 02](docs/img/tappa02.png)

### Cosa aggiunge e scelte

- La classe **`Texture`**, le **coordinate uv** nei vertici e lo shader **`ground_textured`**.
- **Immagini caricate con `sf::Image`** di SFML invece che con `stb_image`: SFML è già tra le
  librerie ammesse, mentre una libreria in più andava concordata. SFML memorizza le righe
  dall'alto, OpenGL dal basso: ribalto l'immagine prima di caricarla.
- **Texture ripetuta:** una copia copre 4 × 4 m (uv = posizione in metri / 4, con `GL_REPEAT`).
  Un'unica immagine stirata su 600 m sarebbe sfocatissima.
- **Mipmap e filtro trilineare**, perché da lontano l'erba non "tremoli" (aliasing). Ho escluso
  il filtro anisotropico: in OpenGL 4.1 è un'estensione, non garantita su tutti i sistemi.

---

## 5. Tappa 03 – La luce

L'obiettivo è illuminare il plastico con un **sole**, visibile nel cielo e sorgente della luce.

| Sottotappa | Contenuto |
|---|---|
| 3/1 | il sole compare nel cielo, ma non illumina ancora |
| 3/2 | il sole diventa la luce della scena (modello di Phong) |
| 3/3 | un cubo e una sfera per verificare l'illuminazione |

### Sottotappa 3/1 – Il sole nel cielo

![Sottotappa 3/1](docs/img/tappa03_1.png)

La posizione del sole è una **direzione**, ricavata da elevazione (35°) e azimut (60°):

```
verso_il_sole = ( cos(elev)·sin(az),  sin(elev),  cos(elev)·cos(az) )
```

Il sole vero è così lontano da sembrare all'infinito: se avessi messo la sfera in un punto fisso,
camminando l'avrei vista spostarsi. La disegno invece a ogni frame a 600 m dalla camera lungo
quella direzione, così resta sempre nello stesso punto del cielo; il raggio dà una dimensione
apparente di 2,5°.

La sfera (paralleli e meridiani, con la normale uguale al vettore posizione) ha uno shader a
parte, **emissivo**, senza calcoli di luce. Il bordo sfumato sfrutta il coseno tra normale e
direzione di vista, che vale 1 al centro del disco e 0 sul contorno:
`alpha = intensità · smoothstep(0, morbidezza, N·V)`. Disegno la stessa sfera due volte: un alone
grande e tenue e il disco. Essendo semitrasparente, il sole va disegnato **dopo** gli oggetti
opachi, con il blending attivo e la scrittura della profondità spenta.

**Problema: il colore dell'alone.** Con il blending additivo l'alone diventava azzurro-ciano: il
cielo ha già molto verde e blu, che saturano prima del rosso. Con il blending classico e un alone
quasi bianco si ottiene un azzurro sempre più chiaro verso il sole, come nel cielo vero.

### Sottotappa 3/2 – Il sole illumina la scena

Nel Lab07 la luce era **puntiforme**. Il sole è così lontano che sul plastico i raggi arrivano
**paralleli**: l'ho modellato come **luce direzionale**, con la stessa direzione in cui lo disegno.
L'elevazione di 35° è un compromesso: con il sole basso il prato sarebbe scuro, con il sole a
picco tutte le facce verticali riceverebbero la stessa luce.

Uso il **modello di Phong** dello shader del Lab07:

```
colore = colore_base · luce_ambiente
       + colore_base · max(N·L, 0) · luce_sole
       + coeff_speculare · max(R·V, 0)^lucentezza · luce_sole
```

La luce ambiente, leggermente azzurra, evita facce in ombra nere; il riflesso speculare lo calcolo
solo sulle facce illuminate. Le slide presentano la variante di Blinn-Phong; ho tenuto Phong
perché il progetto parte dal Lab07 e per questa scena il risultato è equivalente.

- **Luce per pixel, non per vertice:** il terreno ha triangoli enormi (dal centro al bordo, a
  300 m), e con Gouraud un riflesso in mezzo a un triangolo andrebbe perso.
- **Tutto nello spazio del mondo**, con la **matrice delle normali** (inversa trasposta della
  parte 3×3 della matrice di modello) calcolata sulla CPU una volta per oggetto: con una scala
  non uniforme le normali trasformate come le posizioni non sarebbero più perpendicolari.
- **Uno shader per tutti** (`lit`, classe `LitProgram`): ogni oggetto ha solo un **materiale**
  (colore o texture, intensità e ampiezza del riflesso). Con uno shader per oggetto avrei
  ripetuto lo stesso calcolo in molti file.

Su un terreno piatto, però, la luce direzionale è uniforme: per verificarla servivano oggetti con
facce orientate diversamente.

### Sottotappa 3/3 – Oggetti di prova

![Sottotappa 3/3](docs/img/tappa03_3.png)

Un **cubo** ruotato di 30° (facce piane con luce diversa, una in ombra) e una **sfera** (sfumatura
continua e riflesso che si sposta con la camera), con materiali di lucentezza crescente: prato
8, cubo 16, sfera 64. Sono temporanei e spariscono nella Tappa 04.

Il cubo ha **24 vertici, non 8**: un vertice condiviso da tre facce avrebbe una normale "media" e
gli spigoli sembrerebbero arrotondati. Le facce sono generate da un ciclo: dati la normale **n** e
un asse **u**, ricavo **v = n × u**, e i vertici (−u−v), (+u−v), (+u+v), (−u+v) risultano sempre
antiorari visti da fuori, come richiede il back-face culling.

**Limite consapevole:** non ci sono ombre proiettate; servirebbe lo *shadow mapping*, oltre il
programma del corso.

---

## 6. Tappa 04 – Il tracciato

L'obiettivo è il **tracciato**: una curva chiusa a fagiolo, prima come linea guida (4/1) e poi
come massicciata di pietrisco (4/2).

### Sottotappa 4/1 – La curva

![Sottotappa 4/1](docs/img/tappa04_1.png)

La classe **`Track`** descrive la curva, una linea gialla la mostra sul prato e lo shader **`flat`**,
a tinta unita, disegna gli elementi di aiuto.

**Generata, non importata.** Dalla Tappa 07 al treno serve una descrizione matematica del
percorso (dove si trova dopo *s* metri e in che direzione): con un modello importato avrei avuto
solo triangoli. Da un'unica curva nascono invece linea, massicciata, binari e movimento.

**Catmull-Rom.** Le curve di Bézier richiedono maniglie da allineare a mano, le B-spline non
passano per i punti di controllo; le spline di **Catmull-Rom** passano per ogni punto e sono
lisce senza maniglie. Per chiuderla gli indici dei punti "girano" modulo il loro numero.

**Lunghezza d'arco.** Il parametro della spline non corrisponde ai metri: avanzando di passi
uguali il treno andrebbe a velocità diverse. All'avvio costruisco una **tabella** (parametro,
metri percorsi) a passi di circa 6 cm; il punto a *s* metri si trova con una ricerca binaria e
un'interpolazione lineare. È la base di tutto ciò che segue: traversine, texture e movimento.

**La linea** è una `GL_LINE_STRIP` di un pixel (nel core profile le linee più spesse non sono
garantite, e su macOS non esistono), sollevata di 10 cm per evitare lo *z-fighting* con il prato.

#### Problemi riscontrati e soluzioni

**Curve troppo strette.** La prima forma, disegnata a mano con 11 punti, aveva nella rientranza un
raggio di **7,4 m**, impossibile per un treno: l'ho misurato con un programma di prova. Spostare i
punti spostava solo il problema, perché Catmull-Rom con punti a distanze molto diverse crea
"pieghe". Ho cambiato metodo: descrivo la forma con una **curva geometrica di cui conosco la
curvatura** e ne prendo punti **equidistanti** come punti di controllo.

**La revisione.** Arrivato ai binari, il tracciato sembrava compresso e mancava un tratto dritto
per la stazione. L'ho riprogettato come una linea ferroviaria vera: due **rettilinei** di 200 m,
**curve di raggio 50 m** alle estremità, **raccordi a clotoide** di 40 m in cui la curvatura
cresce gradualmente, e una rientranza dolce sul lato nord. I raccordi non sono un vezzo: con
semicerchi attaccati ai rettilinei la spline "strozzava" la curva proprio nel punto di attacco,
dove la curvatura salta da 0 a 1/R. È lo stesso motivo per cui le ferrovie usano le clotoidi.

| Verifica | Prima versione | Versione finale |
|---|---|---|
| lunghezza | 319,4 m | 798,0 m |
| raggio minimo | 20,3 m | circa 43 m |
| rettilineo sud | nessuno | quasi 200 m |
| punti presi ogni 0,25 m di *s* | tra 0,2500 e 0,2501 m | tra 0,2498 e 0,2502 m |

**Un segmento giallo di troppo.** Con `GL_LINE_LOOP` e circa 1600 punti compariva un segmento
dritto attraverso il tracciato. I punti erano corretti: sotto WSL OpenGL è tradotto in DirectX,
che non ha una primitiva "loop" e la simula male. Ora chiudo io la linea ripetendo il primo punto
in fondo a una `GL_LINE_STRIP`.

### Sottotappa 4/2 – La massicciata

![Sottotappa 4/2](docs/img/tappa04_2.png)

La **massicciata** è il letto di pietrisco su cui poggeranno traversine e rotaie: un trapezio largo
3,4 m in cima e 4,8 m alla base, alto 35 cm, con la texture **Rocks 006**. La linea guida diventa
una "guida" che si mostra con il tasto `G`.

Tra una striscia piatta sul prato, la ghiaia "dipinta" nella texture del prato e **un solido
estruso lungo la curva** ho scelto il terzo: ha un volume vero, le scarpate ricevono luce diversa,
e lo stesso procedimento mi servirà per le rotaie.

- **Sistema locale:** in ogni punto la tangente *t*, l'alto (0, 1, 0) e la direzione laterale
  orizzontale perpendicolare alla marcia.
- **Sezioni** ogni 0,5 m di lunghezza d'arco, unite da triangoli; ogni faccia ha i suoi vertici,
  così gli spigoli restano netti. Il verso antiorario dei triangoli l'ho verificato con il
  prodotto vettoriale.
- La base parte 5 cm sotto il prato, così non restano fessure né *z-fighting*.
- **Texture:** u è la distanza lungo il contorno della sezione, v la lunghezza d'arco / 1,5 m.
  Nel punto di chiusura v salterebbe a 0: ritocco il lato della texture perché nel giro stia un
  **numero intero di copie**, e l'ultima sezione duplica la prima con v finale.

**Limite consapevole:** v è misurato sull'asse, quindi nelle curve le pietre sono un po'
schiacciate sul bordo interno (circa 6 %); su un pietrisco irregolare non si nota.

---

## 7. Tappa 05 – I binari

![Tappa 05](docs/img/tappa05.png)

L'obiettivo è completare il binario: **1330 traversine** di legno ogni 60 cm, con la texture
**Wood 062**, e **due rotaie** a scartamento normale (1,435 m), con poco codice nuovo.

| Elemento | Misura | Quota dal prato |
|---|---|---|
| traversina | 2,6 m × 24 cm × 20 cm, affondata 5 cm nel pietrisco | da 0,30 a 0,50 m |
| rotaia | alta 15 cm, fungo largo 7 cm, piede largo 15 cm | da 0,50 a 0,65 m |

### Le rotaie: di nuovo un estruso

Spezzoni dritti o un modello ripetuto lascerebbero fessure in curva. Ho generalizzato la funzione
della massicciata in **`make_sweep`**, che riceve **la sezione come elenco di punti**: massicciata e
rotaie usano la stessa funzione, e per le rotaie il codice nuovo è solo il profilo. Ho scelto un
**doppio T semplificato** (piede, anima e fungo) invece di una barra rettangolare: costa poco di
più e dalla cabina le rotaie si vedono da vicino. La sezione è **chiusa** ripetendo il primo
punto, perché tra le traversine la rotaia è sollevata e senza faccia inferiore si vedrebbe
l'interno.

### Le traversine: una sola mesh

| Modo | Chiamate di disegno per frame | Codice |
|---|---|---|
| un parallelepipedo disegnato 1330 volte | 1330 | il minimo |
| **tutte in un'unica mesh calcolata all'avvio** | **1** | poco di più |
| *instancing* | 1 | uno shader nuovo e un buffer di matrici |

Le traversine non si muovono: calcolo i loro vertici una volta, già nel mondo. Ogni traversina è
portata al suo posto da una **matrice costruita dagli assi** del sistema locale (sinistra, alto,
direzione di marcia) più il centro come traslazione: una rotazione seguita da una traslazione,
che trasforma anche le normali. Il cubo della 3/3 è diventato **`append_box`**, che aggiunge un
parallelepipedo a una mesh esistente. Come per la texture, nel giro sta un **numero intero** di
traversine.

Perché non sembrino copie identiche, ogni traversina usa una striscia diversa della texture,
spostata della parte frazionaria di *k* · 0,618: con la sezione aurea gli spostamenti non si
ripetono a breve distanza. Le rotaie hanno un colore grigio-bruno con un riflesso netto.

**Limiti consapevoli:** un solo materiale per le rotaie (il fungo vero è più lucido), nessuna
piastra di attacco, il pietrisco non riempie lo spazio tra le traversine.

---

## 8. Tappa 06 – Il treno

L'obiettivo della tappa è il **treno**, ancora fermo: dalla Tappa 07 percorrerà il tracciato.
È un'automotrice diesel ispirata all'**ALn 663**, letta da un modello 3D scaricato, ferma a
metà del rettilineo sud, dove andrà la stazione. La camera parte a pochi metri da lei.

![Tappa 06](docs/img/tappa06.png)

### Cosa aggiunge

- Il modello **`risorse/models/aln663/`**: file `scene.gltf` e `scene.bin`, più le texture.
- La classe **`Model`** (`model.hh`), che legge un file glTF con la libreria **cgltf** e lo
  converte nelle strutture del progetto: `GPUMesh`, `Material` e `Texture`.
- **`track_frame`** in `track.hh`: il sistema di riferimento del binario in un punto, usato sia
  dalle traversine sia dal treno.
- cgltf in `CMakeLists.txt`, scaricata da CMake come SFML e GLM.

### Modello costruito o scaricato?

L'idea è che, seguendo anche il consiglio dei professori, per evitare di perdere tempo nella costruzione dell'oggetto tramite le primitive ho cercato un modello che mi potesse piacere

Il **grafo della scena** non va perso, perché il glTF ne contiene già uno: ogni nodo ha una
matrice relativa al padre. Nel modello scelto i carrelli, le ruote, le porte e i tergicristalli
sono nodi separati, quindi nelle tappe successive potrò far girare le ruote, ruotare i carrelli e
aprire le porte cambiando solo la matrice del nodo giusto.

### La scelta del modello

Avrei voluto una diesel italiana: la mia prima idea era la **D.445** nella livrea verde e
bianca, ma non ho trovato nessun modello di diesel FS scaricabile gratuitamente. Allargando la
ricerca alle **automotrici** ho trovato *Simple Italian Train 3D model* di pasticcia su
Sketchfab, ispirato all'ALn 663 con la livrea regionale verde, bianca e blu: licenza CC BY 4.0,
circa 24 500 triangoli, misure reali in metri (lungo 22,6 m), e carrelli, ruote e porte come nodi
separati. Un'automotrice viaggia da sola: per questo le **carrozze** sono uscite dal piano.

### Il formato: glTF invece di OBJ

Il professore aveva citato il formato **OBJ** come esempio di formato comune. Ho scelto
**glTF 2.0** perché nel mio caso era più comodo:

| | OBJ + tinyobjloader | **glTF + cgltf** |
|---|---|---|
| disponibilità su Sketchfab | solo se l'autore l'ha caricato; altrimenti serve una conversione (Blender o uno script) | **sempre**, Sketchfab converte ogni modello in glTF |
| pezzi del modello | gruppi senza gerarchia: le ruote non sanno di appartenere a un carrello | **grafo della scena** con matrici relative al padre |
| vertici | indici separati per posizione, normale e uv: vanno riuniti e re-indicizzati | **già indicizzati** come vuole OpenGL |
| materiali | file `.mtl` a parte, modello di Phong | nel file stesso, modello PBR |

L'unico punto a favore dell'OBJ è il modello di Phong dei materiali, lo stesso del progetto; con
il glTF la conversione è di poche righe. cgltf è un parser in **un solo header** con licenza MIT:
legge il file e i buffer binari, ma non carica le immagini e non crea nulla in OpenGL. Tutto il
resto lo fa `model.hh`.

### La conversione in `model.hh`

- **Vertici:** nel glTF ogni attributo sta in un *accessor* separato; li riunisco negli 8 float
  del progetto, e ogni *primitive* (una mesh con un solo materiale) diventa una `GPUMesh`.
- **Coordinate texture:** nel glTF v = 0 è il bordo **superiore** dell'immagine, quindi uso 1 − v.
- **Materiali:** dal modello PBR (ruvidità *r*) a Phong con la corrispondenza classica
  *n* = 2 / *r*⁴ − 2, limitata tra 4 e 256, e intensità 0,5 · (1 − *r*): la carrozzeria ha
  *n* = 30, i vetri 256.
- **Grafo della scena:** salvo i nodi in un vettore in cui ogni padre precede i figli, così la
  matrice nel mondo di ogni nodo (padre per nodo) si calcola con un solo passaggio.
- **Appoggio sul binario:** `track_frame · T(0; 1,888; 0) · R_y(180°)` gira il treno verso la
  marcia e lo alza finché le ruote toccano le rotaie; la quota minima la calcola il programma.

Non uso le **normal map** (servirebbe uno shader con le tangenti) e non le ho messe nel
repository, risparmiando circa 9 MB.

### Problemi riscontrati e soluzioni

**Facce visibili da un solo lato.** Il progetto elimina le facce posteriori, mentre porte e
tergicristalli sono superfici singole da vedere da entrambi i lati (*double sided*): disegno il
treno con l'eliminazione spenta e la riaccendo subito dopo.

**I vetri trasparenti.** Hanno opacità 0,25, ma lo shader del progetto restituisce sempre
opacità 1, e gli shader già pubblicati non li modifico. Invece di uno shader nuovo uso il
blending con una costante (`GL_CONSTANT_ALPHA` con `glBlendColor` ad alfa 0,25); i vetri si
disegnano **per ultimi** e senza scrivere nel depth buffer, così un vetro non nasconde quello sul
lato opposto.

**Il linker non trovava le funzioni di cgltf**: in un *single header* le funzioni si compilano
solo dove è definita `CGLTF_IMPLEMENTATION`. Ora la definisco in `model.hh`, incluso da un solo
file `.cpp`.

---

## 9. Tappa 07 – Il movimento

Il treno **percorre il tracciato** a 10 m/s (36 km/h). In curva la cassa poggia sui due carrelli,
che ruotano per seguire il binario, e le ruote girano. La guida arriva nella Tappa 08.

![Tappa 07: il treno in movimento](docs/img/tappa07.gif)

L'obiettivo era il meccanismo **più semplice ed efficiente** possibile: circa 50 righe in
`train.hh` (classe `Train`), e a ogni frame quattro ricerche binarie nella tabella del tracciato.

### Scelta 1 – Lo stato del treno è un solo numero

La posizione del treno è **s**, i metri percorsi lungo il tracciato: `s = (s + v · dt) mod
lunghezza`. Ho scartato due alternative: far avanzare il parametro della spline (la velocità
cambierebbe da un tratto all'altro) e integrare la fisica nello spazio (il treno andrebbe tenuto
sul binario con dei vincoli). Con *s* il treno non può uscire dal binario per costruzione: il
merito è della **tabella della lunghezza d'arco** della Tappa 04, che qui diventa la base del
movimento. Moltiplicare per *dt* rende la velocità indipendente dai frame al secondo; il modulo
evita che *s* cresca senza limite e perda precisione.

### Scelta 2 – La cassa poggia sui carrelli

Orientare il treno con la tangente nel punto *s* non funziona per un oggetto lungo 22,6 m: in
curva le estremità uscirebbero dal binario della *freccia* d² / (2R), **0,69 m** nelle curve di
raggio 50 m, più di metà dello scartamento. Ho fatto come nei treni veri:

- i due **perni** dei carrelli sono i punti del tracciato a **s ± d**, con *d* = 8,3 m;
- la **cassa** è la corda tra i perni: centro nel punto medio, direzione da un perno all'altro;
- ogni **carrello** ruota attorno al suo perno fino ad allinearsi alla tangente sotto di lui, di
  un angolo con segno `atan2((c × t)·y, c · t)` (circa 9,6° nelle curve di raggio 50 m).

Per la matrice della cassa ho generalizzato `track_frame` in **`frame_at`** (sistema di
riferimento da un punto e una direzione qualsiasi). La distanza *d* e i nodi da muovere li leggo
dal modello, cercandoli per **nome** ("bogie…", "wheel…").

### Scelta 3 – Le ruote girano nel grafo della scena

Le ruote sono figlie dei carrelli: basta moltiplicare la loro matrice originale per una rotazione
attorno al loro asse, `locale = originale · R_x(−θ)`. Il carrello porta con sé la ruota e la
cassa porta il carrello: è l'esempio dell'auto e delle ruote delle slide, su un modello
scaricato. L'angolo segue il **rotolamento senza strisciare** (Δs / *r*, con *r* = 0,43 m) e lo
accumulo a parte: ricavato da *s*, che torna a zero a ogni giro, farebbe un salto di 2,24 radianti.

### Problema riscontrato: una riflessione al posto di una rotazione

Alla prima prova i carrelli ruotavano, ma restavano storti rispetto al binario. Il calcolo
dell'angolo era giusto; l'errore era nella matrice del sistema di riferimento, usata dalla
Tappa 05. Le sue colonne erano **destra**, alto e avanti, ma destra × alto = *indietro*: il
determinante valeva −1, cioè una **riflessione**. Il treno era specchiato, e in uno specchio una
rotazione attorno alla verticale cambia verso. L'ho verificato con un programma di prova che
ripete la catena di matrici e misura gli assi delle ruote lungo tutto il tracciato:

| | Errore di direzione dei carrelli | Scostamento massimo dal binario |
|---|---|---|
| matrice con la destra (riflessione) | 19,4° | 43,5 cm |
| **matrice con la sinistra** (rotazione) | **0,03°** | **2,5 cm** |

La correzione è una riga: la prima colonna è la **sinistra**, e la terna diventa destrorsa (è
anche la convenzione del glTF). Il difetto c'era già: nella Tappa 05 le traversine specchiate
mostravano le facce interne, più scure, e nella 06 il treno, quasi simmetrico, era specchiato
senza che si vedesse; l'ho corretto anche lì. La lezione: una matrice costruita dagli assi è una
rotazione solo se la terna è destrorsa, e conviene controllarne il determinante.

**Limiti consapevoli:** in curva la corda è un po' più corta dell'arco, quindi i perni sono
spostati di 4–5 cm lungo il binario (invisibile); non c'è sopraelevazione in curva.

---

## 10. Tappa 08 – La guida

Il treno è **guidato dall'utente**: parte fermo in stazione, accelera (`I`), frena (`K`), va per
inerzia, ha un freno di emergenza (`Spazio`) e un invertitore di marcia (`V`). Il limite è
75 km/h in rettilineo, 50 km/h nelle curve della rientranza e 35 km/h nelle due grandi curve;
prima di un tratto più lento il treno frena da solo.

![Tappa 08: la guida](docs/img/tappa08.gif)

### Una guida semplificata, di proposito

Una vera automotrice si guida con un **manipolatore**, una leva a più posizioni che resta dove la
si lascia. Per non aumentare la complessità del progetto ho **semplificato** la guida e l'ho resa
simile a quella di un'auto, "a pedali": si tiene premuto un tasto per accelerare e uno per
frenare, e lasciandoli il treno va per inerzia. Si capisce subito, il codice ha uno stato in meno,
e l'inerzia, che era il requisito, c'è comunque.

Ho scartato anche una "modalità guida" che trasformasse `W`/`S` in comandi del treno: non
permetterebbe di guidare e muovere la camera insieme. I tasti di guida sono **dedicati e sempre
attivi**, e sono lettere perché il MacBook di un docente non ha tastierino numerico. I comandi
seguono lo schema della camera: una struttura di flag (`Train::Controls`, come `Camera::Motion`)
accesi e spenti dagli eventi dei tasti.

### Lo stato e la fisica

Alla posizione *s* si aggiungono la **velocità** *v* ≥ 0 e il **verso di marcia** ±1. Tenerli
separati fa sì che "frenare" voglia dire sempre diminuire *v*: tenendo premuto il freno il treno
non riparte all'indietro. È il ruolo dell'**invertitore** dei treni veri, che si cambia da fermo.

```
a = trazione − frenatura − (0,05 + 0,0003 · v²)
v = max(0, v + a · dt)
s = s + verso · v · dt
```

La resistenza ha un termine costante (rotolamento) e uno con *v²* (aria): lasciando i comandi a
75 km/h il treno scende a 69 km/h in 10 s. Trazione 1,2 m/s², frenatura 2 m/s², emergenza
3 m/s² (da 75 km/h a fermo in 69 m).

### I limiti in curva con frenata anticipata

| Comportamento | Problema |
|---|---|
| limitare solo l'acceleratore | entrando in curva a 75 km/h si resta a 75 |
| frenare appena il treno è in curva | il treno rallenta dentro la curva, in modo brusco |
| **frenare prima della curva** | nessuno: è ciò che fanno i sistemi di sicurezza dei treni |

Con il freno di servizio *b*, un limite *v*<sub>lim</sub> che si trova *d* metri più avanti si
rispetta ancora se la velocità non supera

```
v_consentita = √(v_lim² + 2 · b · d)
```

cioè la distanza di frenata letta al contrario. A ogni frame il treno prende il minimo di questi
valori davanti a sé, e anche il limite dei metri che occupa dalla coda al muso; se va più veloce,
frena da solo. Ne risulta una **curva di frenata**: il treno arriva a ogni curva alla velocità
giusta e il limite resta finché la coda non ne è uscita. Il limite dipende dal **raggio**: 35 km/h
sotto i 55 m, 50 km/h sotto i 150 m, 75 km/h altrove. Per non ricalcolare i raggi a ogni frame
uso una **tabella** con un limite per ogni metro del tracciato, calcolata all'avvio.

### La velocità a schermo

In basso a sinistra una scritta mostra velocità, velocità consentita e verso di marcia, per
esempio «62 km/h   limite 75   AVANTI». Il testo di SFML (`sf::Text`) non funziona con il core
profile 4.1, e gli sprite di tachimetro CC0 che ho trovato avevano scale non adatte o nessun
numero, oltre a richiedere uno shader nuovo. Ho scelto **stb_easy_font**, un header di pubblico
dominio che trasforma una stringa in rettangolini, senza font né texture. Li disegno come
triangoli con lo shader `flat` esistente e una **proiezione ortografica** in pixel,
`T(−1, 1, 0) · S(2/larghezza, −2/altezza, 1)`, per ultimi e con il depth test spento. Il
ribaltamento della y rende orari i rettangoli: ne inverto l'ordine dei vertici, altrimenti il
back-face culling li scarterebbe.

![Tappa 08: la velocità a schermo, con il treno in curva a 33 km/h e il limite a 35](docs/img/tappa08_2.png)

### Problemi riscontrati e soluzioni

**Il limite sfarfallava sul lato nord.** Misurando la curvatura su 1 m, una simulazione della
guida senza grafica ha mostrato che lungo la rientranza il raggio oscillava attorno alla soglia, e
il treno avrebbe frenato e accelerato a scatti. Misurandolo come **media su 10 m** i tratti
diventano pochi e netti.

**La velocità massima non si raggiungeva.** Con i primi valori (90 km/h, trazione 1 m/s²,
frenatura 1,5 m/s²) la simulazione dava al massimo 73 km/h: il rettilineo più lungo, 226 m, non
basta per accelerare e poi frenare di nuovo. Ho abbassato i limiti a 75 e 35 km/h e provato
diverse coppie di valori: solo con trazione **1,2** e frenatura **2,0 m/s²** il treno raggiunge i
75 km/h in fondo al rettilineo sud (con 1,0 e 1,5 si fermava a 69,3 km/h).

**Limiti consapevoli:** i limiti in curva possono essere superati di 0,5–1 km/h per il passo di
1 m della tabella; trazione e frenatura sono più forti di quelle reali, per le distanze ridotte
del plastico; il tracciato è piatto, senza salite.

---

## 11. Tappa 09 – Le camere del treno

Il tasto `C` alterna **tre camere**: quella libera, la **cabina di guida** e una camera di
**inseguimento** che gira attorno al treno. La cabina è la visuale in prima persona chiesta dai
docenti, e sulle camere del treno `W` e `S` accelerano e frenano.

![Tappa 09: le camere del treno, dalla cabina di guida e all'inseguimento](docs/img/tappa09.gif)

### Scelta 1 – La camera è figlia del treno

La matrice di vista è l'**inversa** della matrice che porta la camera nel mondo (slide 05). Per la
cabina ho valutato due strade:

| Strada | Problema |
|---|---|
| occhio e direzione presi dal tracciato, poi un *lookAt* | in curva tracciato e cassa non coincidono (la cassa è la corda tra i perni): la camera scivolerebbe rispetto alla cabina |
| **camera agganciata alla cassa**, come un nodo del grafo della scena | nessuno: si muove esattamente come la cabina |

```
M_cabina = M_cassa · R_y(0° o 180°) · T(occhio)
V        = R_x(θ) · R_y(φ) · M_cabina⁻¹
```

È la formula della camera libera, `R_x(θ) · R_y(φ) · T(−posizione)`, con la traslazione sostituita
dall'inversa di `M_cabina`; θ e φ diventano la rotazione della testa, limitata a ±120° di lato e
±60° in alto e in basso. La posizione dell'occhio, che serve alla luce, è l'ultima colonna di
`V⁻¹`, per tutte e tre le camere. Il treno fornisce i suoi sistemi di riferimento (`cab`,
`middle`) e la camera li riceve a ogni frame (`follow`): nessuna delle due classi conosce l'altra.

### Scelta 2 – Dove sta il macchinista

Ho misurato la cabina sul modello. Il parabrezza è fatto di **due vetri laterali** con la porta
frontale nel mezzo: con l'occhio al centro si guardava attraverso la porta. Ho quindi messo
l'occhio **al posto di guida sul lato sinistro**: 0,9 m a sinistra del centro, 1,55 m sopra il
pavimento, 1,1 m dietro il parabrezza, con lo sguardo 5° verso il basso. In **marcia indietro** la
camera passa nella cabina opposta, come il macchinista che cambia cabina: il modello è
simmetrico, quindi basta la `R_y(180°)` della formula, che porta con sé anche il lato.

![Tappa 09: la vista dalla cabina di guida; il binario si vede dal vetro sinistro del parabrezza](docs/img/tappa09_1.png)

### Scelta 3 – L'inseguimento è una camera orbitante

Una camera fissa dietro il treno non permette di guardarsi intorno, e un punto del tracciato con
un *lookAt* richiede una funzione in più e non si può ruotare. Ho scelto la **camera orbitante**
delle slide 05:

```
V = T(0, 0, −ρ) · R_x(θ) · R_y(φ) · M_centro⁻¹
```

Con ρ = 0 è la vista della cabina: le due camere del treno condividono lo stesso codice e cambiano
solo sistema di riferimento, distanza e limiti. ρ = 30 m, poco più della lunghezza del treno; θ
resta tra 5° e 80°, così la camera non scende mai sotto il treno, mentre φ fa tutto il giro.

### Scelta 4 – Un tasto per tre camere, e W/S guidano

Un tasto solo che alterna le camere è più facile da ricordare di uno per camera. La camera libera
ritrova la posizione che aveva; quelle del treno ripartono guardando avanti.

Sulle camere del treno `W`/`A`/`S`/`D` non avevano effetto: ho deciso che **`W` accelera e `S`
frena**, come `I` e `K`, mentre `A` e `D` restano inattivi perché un treno non sterza. Non
contraddice la scelta di non avere una "modalità guida": non c'è un tasto in più, è la camera
attiva a dire cosa fa `W`. Il caso delicato è cambiare camera con il tasto premuto: il rilascio
verrebbe letto come "camera avanti" e il treno continuerebbe ad accelerare. Per questo il rilascio
spegne il tasto in **entrambi** i significati.

### Problema riscontrato: l'ordine dell'aggiornamento

Fino alla Tappa 08 la scena muoveva prima la camera e poi il treno, e la posa del treno si
calcolava in `draw`. Con la camera agganciata, avrebbe usato la posizione del frame precedente: a
75 km/h il treno avanza di 35 cm per frame, e la cabina avrebbe tremato attorno all'occhio. L'ho
previsto prima di scrivere il codice: ora si aggiorna prima il treno, che calcola la sua posa in
`update`, e poi la camera. Ho verificato posizione e sguardo delle due camere, nei due versi di
marcia, con un programma di prova senza finestra.

**Limiti consapevoli:** senza ombre l'interno della cabina è illuminato come l'esterno; il
modello non ha banco di manovra, quindi il lato del posto di guida l'ho scelto io; la camera di
inseguimento gira rigidamente con il treno e può attraversare gli oggetti.

---

## 12. Tappa 10 – La stazione

L'obiettivo è una **stazione di campagna italiana** a metà del rettilineo sud, dove il treno parte
fermo. Volevo che restasse il più semplice possibile: niente pensilina, panchine o lampioni.

| Sottotappa | Contenuto |
|---|---|
| 10/1 | la banchina di calcestruzzo |
| 10/2 | il fabbricato viaggiatori |
| 10/3 | la linea gialla e il cartello «Castell'Arquato» |
| 10/4 | l'apertura delle porte del treno fermo in stazione |

### Sottotappa 10/1 – La banchina

![Sottotappa 10/1: la banchina di calcestruzzo lungo il rettilineo sud, con il treno fermo](docs/img/tappa10_1.png)

- **Posizione:** a metà del rettilineo sud (*s* = 598,5 m), sul lato **esterno**, cioè a sinistra
  nel verso di marcia, lo stesso del posto di guida. La posizione della stazione è anche quella
  di partenza del treno, scritta una volta sola (`station.hh`).
- **Misure:** lunga **40 m**, poco meno del doppio del treno, come avevo deciso; larga 4 m. Ho
  usato le misure delle banchine italiane: **55 cm sopra il piano del ferro** e bordo a **1,65 m
  dall'asse**, quindi tra la fiancata del treno e il bordo restano circa 20 cm.
- **Costruzione:** la banchina sta tutta in rettilineo (ho verificato che la tangente resti
  costante), quindi basta **un parallelepipedo** (`append_box`) posizionato con `track_frame`,
  invece di un'estrusione lungo la curva. Il calcestruzzo è la texture **Concrete 034**, con un
  riflesso debole.

### Sottotappa 10/2 – Il fabbricato viaggiatori

![Sottotappa 10/2: il fabbricato viaggiatori sul suo basamento, dietro la banchina](docs/img/tappa10_2.png)

**Modello scaricato.** Come per il treno, ho seguito il consiglio del professore: con le primitive
porte e finestre sarebbero state solo dipinte, mentre il caricatore glTF c'era già. Le stazioni
scaricabili erano polacche, russe o inglesi; ho trovato invece una serie di **fermate reali delle
Ferrovie Calabro Lucane** di brunotag (CC BY), il classico casello italiano a due piani con
intonaco ocra e tetto di coppi, e ho scelto la **Fermata Galdo**.

**Cosa tengo.** Il modello contiene anche il terreno attorno (295 × 214 m), una recinzione e due
annessi. Ho aggiunto a `Model` un elenco di **nomi di nodi da saltare**: un nodo con quel nome
viene ignorato con tutti i figli, e le sue mesh non arrivano alla GPU. Sono sei righe, e
l'alternativa era modificare il file con Blender, un passaggio esterno al progetto.

**Un basamento.** La banchina è alta 1,20 m sul prato: appoggiato sul prato l'edificio avrebbe la
porta dietro un muretto, alla quota della banchina galleggerebbe. Sta quindi su un **basamento**,
un secondo `append_box` nella stessa mesh della banchina: chi scende dal treno è già al livello
della porta.

**Orientamento.** La matrice che porta l'edificio nel mondo si legge da destra a sinistra:

```
place = track_frame(s, quota banchina) · T(5,65 + 4,62, 0, 0) · R_y(90°) · T(−6,94, 0, 0) · R_y(8°)
```

1. `R_y(8°)` raddrizza l'edificio;
2. `T(−6,94, 0, 0)` lo centra lungo il lato lungo;
3. `R_y(90°)` gira la facciata (verso −z nel modello) verso il binario;
4. `T(5,65 + 4,62, 0, 0)` porta lo zoccolo della facciata sul bordo interno della banchina;
5. `track_frame` porta tutto nel mondo, a metà della banchina.

**Problema riscontrato: l'edificio storto.** Nella prima versione l'edificio era leggermente
storto rispetto alla banchina. Lo avevo misurato con il suo ingombro lungo gli assi (*bounding
box*), senza accorgermi che nel file era ruotato. Per trovare di quanto ho calcolato la direzione
delle normali delle pareti verticali, pesate con l'area dei triangoli: tutte formano con gli assi
82° più un multiplo di 90°, quindi la rotazione è di 8°. Ora i due spigoli della facciata sono
alla stessa distanza dall'asse del binario (5,81 m).

**Limite consapevole:** i coppi sono modellati uno per uno, circa 262 000 vertici, dieci volte il
treno; la scheda grafica li regge, ma il file pesa 20 MB.

### Sottotappa 10/3 – I dettagli

- **Linea gialla** a 1 m dal bordo, in rilievo di 2 cm per evitare lo *z-fighting*.
- **Cartello «CASTELL'ARQUATO»** sulla facciata: la texture l'ho generata con uno script Python
  e la stendo una volta su un rettangolo di quattro vertici.
- **«GALDO» cancellato:** le lettere fanno parte della mesh dell'edificio e non si possono saltare
  per nome; ho ricolorato con il colore dell'intonaco i pixel della texture usati solo da loro. La
  modifica è dichiarata, come chiede la licenza CC BY.

### Sottotappa 10/4 – Le porte

![Sottotappa 10/4: le porte si aprono verso l'interno, si richiudono e il treno riparte](docs/img/tappa10.gif)

Con il tasto **O** il treno apre e chiude le porte sul lato della banchina. Si aprono solo **a
treno fermo** e con **tutta la sagoma sulla banchina** (il centro del treno a non più di
20 − 11,5 = 8,5 m dal centro della stazione); finché non sono chiuse la **trazione è bloccata**,
come nei treni veri. Il treno conosce il tratto della banchina come due numeri, passati dalla
scena all'avvio: così il codice della tastiera non deve conoscere la stazione.

**Il movimento.** Ogni anta è un nodo separato, quindi uso la tecnica delle ruote: cambio la
matrice locale del nodo. Nella prima versione le ante uscivano dal vano e scorrevano lungo la
fiancata, come nei treni moderni, ma provandola si vedeva che non era il movimento giusto per
questo modello, con due ante per porta. Ora **ogni anta ruota di 90° verso l'interno** attorno a
una cerniera verticale sul suo bordo esterno, misurata con delle sezioni del modello; apertura e
chiusura durano 2,5 s.

**La rotazione nel sistema del padre.** Ruotare attorno a una cerniera *h* che non passa per
l'origine richiede `M = T(h) · R_y(α) · T(−h)`. La matrice di un nodo, però, è relativa al padre
*P*, che qui contiene anche la rotazione da "z in alto" a "y in alto". Voglio che la matrice nel
modello diventi M · P · L, con L quella a riposo; poiché nel modello vale sempre P · L', la nuova
matrice locale è

```
L' = P⁻¹ · M · P · L
```

*P* e la sua inversa le calcolo una volta all'avvio. Con uno script ho applicato la stessa
matrice ai vertici delle ante: aperte, stanno dentro il vestibolo e tra gli stipiti.

**Problema riscontrato: dopo un giro all'indietro le porte non si aprivano.** Nella revisione
finale del codice ho notato che, in marcia indietro oltre l'inizio del tracciato, *s* diventava
negativo: `fmod` mantiene il segno del dividendo. Il controllo "treno sulla banchina" confronta *s*
con i limiti della banchina, quindi falliva sempre. Ora, se *s* è negativo, gli aggiungo la
lunghezza del giro; un programma di prova conferma che dopo un giro all'indietro il treno risulta
di nuovo sulla banchina.

**Limiti consapevoli:** aperta, la parte bassa di un'anta finisce per 15 cm sotto il pavimento
più interno, dove non si vede; se il tasto O viene ignorato non compare nessun avviso.

---

## 13. Tappa 11 – Il paesaggio

L'obiettivo è riempire il prato, che finora era vuoto: otto condomini in un piccolo quartiere
dietro la stazione, come un paese attorno alla sua fermata, due strade, i campi coltivati della
pianura attorno a Castell'Arquato e, negli spazi rimasti liberi, gli alberi. Tutto sta in
`landscape.hh` (classe `Landscape`), con otto texture CC0 di ambientCG.

![Tappa 11: il quartiere dietro la stazione, le strade e i campi](docs/img/tappa11.png)

### I condomini

| Strada | Pro | Contro |
|---|---|---|
| modello scaricato | balconi e rilievi veri | stile diverso dal resto della scena, 10 000 poligoni per una scatola |
| parallelepipedo con una facciata disegnata da me | finestre su misura | resta un disegno |
| **parallelepipedo con una foto di facciata ripetuta** | una primitiva già esistente, aspetto fotografico | niente rilievi; il tetto mostra la facciata |

Ho scelto la terza strada, la stessa dei palazzi di un altro progetto del corso che ho analizzato,
un simulatore di volo. Lì le coordinate della texture si calcolano nel fragment shader dalla
posizione nel mondo, con uno shader dedicato e solo per scatole allineate agli assi. Nel mio
progetto `append_box` assegna già a ogni faccia coordinate uv **in metri**: ottengo lo stesso
risultato con lo shader `lit`, anche per scatole ruotate come queste, che seguono il binario.

Perché le finestre abbiano la grandezza giusta ho misurato il passo verticale delle finestre in
ogni immagine (6 o 12 piani): con 3 m a piano una copia copre 18 o 36 m, e le altezze (da 5 a 8
piani) sono multipli di 3 m, così l'ultimo piano è sempre intero.

I condomini sono descritti da una piccola **tabella nel sistema di riferimento della stazione**
(`track_frame`): due file di quattro parallele al binario, la seconda sfalsata di mezzo passo così
gli edifici non formano un muro. Per otto edifici una tabella è più semplice da leggere e
correggere di una disposizione casuale. Attorno a ognuno c'è un **marciapiede** di 4 m con il
calcestruzzo della banchina, alto 15 cm: un piano sottile sul prato avrebbe dato *z-fighting*,
perché a 300 m il depth buffer distingue solo profondità che differiscono di circa 5 cm.

### Strade e campi

Con i soli condomini il resto del prato sembrava ancora vuoto. Le **strade** sono parallelepipedi
alti 10 cm con la texture Road007, una carreggiata a due corsie: una copia è larga quanto la
strada (7,5 m), così le linee bianche cadono ai bordi giusti. La lunghezza si ricava dal cerchio
del prato (metà corda √(r² − d²)), così le strade finiscono sul bordo e sembra che il mondo
continui oltre.

I **campi** di terra arata e di stoppie, 30 × 45 m, sono su una **griglia con esclusioni**: un
campo resta solo se è tutto dentro il prato e dista almeno 12 m da binario, quartiere e strade.
Le posizioni scritte a mano sarebbero state 75 righe di numeri, quelle casuali avrebbero richiesto
controlli sulle sovrapposizioni. Il tipo di campo viene da una formula fissa sugli indici,
(7i + 11j + 3ij) mod 5: sembra casuale ma è uguale a ogni avvio.

### Gli alberi

Il prato restava vuoto tra i campi, dentro l'ovale del tracciato e lungo il bordo. Per riempirlo
ho preso l'idea dei primi simulatori di guida, dove gli alberi erano abeti essenziali: nessun
dettaglio, ma riempiono lo spazio e danno il senso della distanza. Ho valutato tre strade:

| Strada | Problema |
|---|---|
| modello scaricato | le foglie sono texture ritagliate dalla trasparenza, che lo shader `lit` non gestisce: serviva uno shader nuovo |
| due rettangoli incrociati con la sagoma di un albero | stesso problema: la sagoma è una texture trasparente |
| **un tronco e una chioma a cono, generati nel codice** | nessuno: solo geometria, come i condomini |

Il tronco è un `append_box` con la corteccia **Bark 014**. Per la chioma ho scritto
**`append_cone`** in `mesh.hh`: un cono di 8 facce, ognuna con i suoi vertici e la sua normale,
come le facce del parallelepipedo, così resta sfaccettato come negli alberi di quei simulatori.
L'ordine dei vertici, antiorario visto da fuori, l'ho verificato con il prodotto vettoriale come
per la massicciata, e la normale di ogni faccia è proprio quel prodotto, calcolato sui vertici già
nel mondo. La base, piana, condivide invece i suoi vertici: 33 vertici per cono invece di 48. La texture della chioma è
un muschio scuro, **Moss 004**: ambientCG non ha texture di aghi, e da lontano un muschio fitto è
indistinguibile da una chioma. Ogni albero ha una scala tra 0,8 e 1,3 (da 7 a 12 m) e una
rotazione propria, da un numero pseudo-casuale calcolato con interi, uguale su ogni sistema.

Gli alberi sono disposti in due modi, entrambi con la stessa regola: un albero resta solo se cade
in un punto libero, cioè dentro il prato, ad almeno 8 m dal binario e a 3 m da stazione,
condomini, strade, campi e alberi già piantati.

- **Filari** sui due lati delle strade, un albero ogni 15 m, come i viali della pianura.
- **Boschetti** negli spazi rimasti vuoti: i centri stanno su una griglia di 40 m, uno su tre
  saltato perché non sembrino in fila, e un boschetto nasce solo dove c'è un cerchio libero di
  12 m. I suoi 9 alberi sono disposti a **spirale con passo angolare aureo** (137,5°, raggio
  proporzionale a √i), che riempie il cerchio in modo uniforme senza sovrapporli.

### Efficienza e verifica

Tutto il paesaggio è costruito una volta all'avvio, con i vertici già nel mondo come le
traversine, in una mesh per texture: **nove chiamate di disegno** per circa 18 100 vertici, di cui
circa 16 000 per i 282 alberi. Con un programma di prova, che costruisce il paesaggio senza
OpenGL, ho verificato le distanze dal binario (minimo 26 m per i condomini, 8,3 m per gli alberi)
e, disegnando la mappa dall'alto, che nessun campo o albero cada su binario, stazione, quartiere
o strade.

**Limiti consapevoli:** il tetto dei condomini mostra la facciata; le facciate sono di edifici di
città, più alti delle case di un paese; strade e campi finiscono di netto sul bordo del prato;
gli alberi sono tutti della stessa specie, e quelli dei boschetti a volte si toccano con la chioma.

---

## 14. Tappa 12 – La cabina di guida

Rivedendo il progetto finito mi sono accorto di un vuoto: dalla cabina della Tappa 09, davanti al
macchinista c'era solo la parete grigia sotto il parabrezza, perché nel modello la cabina è vuota.
Ho aggiunto il **banco di manovra** nelle due cabine, con un **tachimetro** la cui lancetta segna
la velocità. La camera della cabina resta quella della Tappa 09, senza modifiche. Poi ho dato al
treno il suo **suono**.

| Sottotappa | Contenuto |
|---|---|
| 12/1 | il banco di manovra con il tachimetro |
| 12/2 | il suono del treno: motore, freni e tromba |

### Sottotappa 12/1 – Il banco di manovra

Il banco è in `cab.hh` (classe `DriverDesk`).

<!-- ![Tappa 12: il banco di manovra con il tachimetro, visto dalla cabina](docs/img/tappa12.png) -->

#### Scelta 1 – Un banco costruito, non scaricato

| Strada | Problema |
|---|---|
| modello scaricato di un interno di cabina | quelli che ho trovato erano scompartimenti per i passeggeri o scansioni con pareti intere: andavano tagliati e adattati a una cabina che non è la loro |
| **banco costruito con `append_box`** | nessuno: si adatta alle misure della cabina e ha lo stile semplice dell'interno del treno |

Il banco ha quattro parti: la **cassa**, dal pavimento all'altezza della vita; il **leggio**, un
piano inclinato che sale fino al davanzale del parabrezza; due **leve** ferme, il freno e la
trazione; il **tachimetro**, una cassetta con il quadrante e la lancetta.

#### Scelta 2 – Le misure vengono dal modello e dalla camera

Come per l'occhio del macchinista, ho misurato la cabina sul modello: il posto di guida è una
nicchia larga 84 cm, la parete sotto il parabrezza è 1,05 m davanti all'occhio e il fondo del vetro
è 37 cm sotto l'occhio. Il banco sta nella nicchia con 4 cm di margine per lato e non tocca mai
il vetro.

Poi ho controllato cosa vede la camera. Guarda 5° verso il basso e, con l'obiettivo grandangolare
in una finestra 1280 × 720, vede fino a circa **27° sotto l'orizzonte**; il fondo del vetro è a
**21°**. Del banco, quindi, senza abbassare lo sguardo si vede solo una fascia di 6°. Il tachimetro
doveva stare lì: è una cassetta **verticale piantata nel leggio**, davanti all'occhio, che copre
solo il bordo inferiore del vetro, dove si vedrebbe il prato a pochi metri dal muso. Il quadrante
va da 16° a 25° sotto l'orizzonte. Cassa, leggio e leve si vedono abbassando lo sguardo. Abbassare
la camera avrebbe mostrato tutto il banco, ma ho deciso di non toccarla: è già descritta e
provata nella Tappa 09.

Il leggio è un parallelepipedo ruotato attorno all'asse x. L'angolo viene dai due bordi che deve
unire, quello della cassa (in basso, verso il macchinista) e il davanzale (in alto, contro la
parete): sale di 30 cm in 59 cm, cioè atan2(0,30; 0,59) ≈ 27°. Perché la faccia superiore passi
proprio per i due bordi, il centro della scatola scende di metà spessore lungo la normale ruotata.

#### Scelta 3 – La lancetta ruota attorno al suo perno

Il **quadrante** è un'immagine generata con Pillow come il cartello della stazione: da 0 a
100 km/h su 240°, con la zona rossa oltre i 75 km/h, il limite dei rettilinei. Sta su un quadrato
2 mm davanti alla cassetta, che ha il colore dello sfondo dell'immagine, così sembrano un pezzo
solo.

La **lancetta** è una mesh a parte, costruita con il perno nell'origine e la punta verso +y. A
ogni frame cambia solo la sua matrice, come per le ruote nella Tappa 07:

```
M_lancetta = M_cabina · T(centro del quadrante) · R_z(α)      α = 120° − 240° · v / 100
```

A 0 km/h la lancetta è girata di 120° in senso antiorario, a fondo scala di 120° in senso orario;
la velocità oltre i 100 km/h è limitata, ma il treno non supera i 75. Quadrante e lancetta sono a
pochi millimetri dalla cassetta: a un metro dalla camera il depth buffer distingue profondità
molto più piccole, quindi non c'è *z-fighting*.

#### Scelta 4 – Due cabine, un solo banco

Il banco è costruito nel sistema del modello, nella cabina anteriore. Per quella posteriore basta
la stessa `R_y(180°)` che nella Tappa 09 porta la camera nell'altra cabina in marcia indietro. Prima
di usarla ho verificato che le due cabine siano davvero uguali: i 290 vertici della nicchia
anteriore, ruotati di 180°, coincidono con quelli della posteriore. Il treno fornisce le due
matrici (`driving_cab` e `rear_cab`) e la scena disegna lo stesso banco due volte; la lancetta si
muove solo nella cabina da cui si guida, nell'altra resta a zero, come in un treno vero.

Il banco si disegna **prima del treno**: i vetri non scrivono nel depth buffer e si mescolano con
quello che è già disegnato (Tappa 06). Disegnato dopo, il banco coprirebbe i vetri e da fuori si
vedrebbe senza il riflesso del parabrezza.

**Limiti consapevoli:** le leve sono ferme; senza ombre il sole illumina il banco come se fosse
all'aperto, e quando il treno va verso il sole il quadrante è in ombra; il tachimetro copre una
piccola parte del vetro.

### Sottotappa 12/2 – Il suono del treno

Il treno ha tre suoni: il **motore**, sempre acceso, lo **stridio dei freni** e la **tromba** (tasto
`T`); il tasto `M` toglie e rimette l'audio. Uso il modulo audio di SFML, quindi nessuna libreria
nuova. Il codice è in `sound.hh` (classe `TrainSound`). L'audio non fa parte del programma del
corso: il punto che lo lega alla grafica è la posizione dei suoni nello spazio, che viene dalle
matrici della scena.

#### I suoni e la loro preparazione

Ho scelto tre registrazioni CC0 di Freesound: un treno diesel al minimo in una stazione di
montagna a Taiwan, l'arrivo di un treno in una stazione olandese e la tromba di una locomotiva
diesel. Le ho preparate con uno script Python:

- **taglio:** del motore ho tolto i primi 10 s, dove si sente una persona parlare; del freno ho
  tenuto la frenata vera e propria, tra i secondi 20 e 31;
- **mono:** SFML colloca nello spazio solo i suoni mono;
- **ricampionamento** a 24 e 22 kHz: dall'analisi dello spettro, motore e freno non hanno quasi
  energia sopra i 5 kHz, quindi la metà dei campioni basta;
- **loop senza clic:** l'ultimo secondo sfuma nel primo con una dissolvenza a potenza costante (seno
  e coseno), così la ripetizione non ha salti. Ho controllato che alla giunzione la differenza tra
  due campioni sia quella tipica del suono.

Dai 24 MB delle registrazioni originali si passa a 1,4 MB.

#### Scelta 1 – Il motore segue la trazione, non la velocità

| Strada | Problema |
|---|---|
| tono legato alla velocità, come un'auto con una marcia sola | in un'automotrice diesel il motore non segue la velocità: lanciato e senza trazione, il treno va veloce con il motore al minimo |
| **tono legato alla trazione** | nessuno: il motore sale di giri quando c'è trazione e torna al minimo quando si molla |

Il treno ora dice se in quel frame la trazione è **davvero applicata** (`pulling`): quando il treno
raggiunge il limite di velocità o ha le porte aperte, il motore torna al minimo anche con il tasto
premuto. La registrazione è solo al minimo, quindi i giri si ottengono alzando il tono, fino al
35 % in più (oltre, il suono sembra accelerato), e il volume. I giri seguono il comando con un
ritardo, come un motore vero:

```
giri ← giri + (obiettivo − giri) · (1 − e^(−dt/τ))      τ = 1,5 s in salita, 2,5 s in discesa
```

Con un fattore fisso per frame la salita dipenderebbe dal numero di frame al secondo; con
l'esponenziale il risultato è lo stesso a qualunque frequenza.

#### Scelta 2 – Freni e tromba

Il freno suona in loop con il freno di servizio (70 %) e con l'emergenza (100 %), a qualunque
velocità, e si smorza negli ultimi 18 km/h prima dell'arresto. Anche il livello del freno cambia
con un ritardo di 0,3 s, così il suono non parte e non si ferma di colpo; a fine frenata va in
pausa, e alla frenata successiva riprende da dove era. La tromba è un colpo di 0,87 s a ogni
pressione di `T`, che ricomincia se il precedente non è finito.

#### Scelta 3 – L'ascoltatore è la camera

| Strada | Problema |
|---|---|
| volume fisso | da lontano il treno sembrerebbe vicino |
| **audio 3D** | nessuno: le posizioni servono già per il disegno |

L'ascoltatore sta nell'occhio della camera. Direzione di vista e "alto" vengono dalla matrice di
vista: le righe della sua parte 3×3 sono gli assi della camera nel mondo, perché per una
rotazione l'inversa è la trasposta, e la camera guarda verso −z. I suoni stanno sul treno: motore
e freni sotto il pavimento, al centro, la tromba sul muso della cabina da cui si guida; le loro
posizioni sono punti del modello portati nel mondo con la matrice della cabina, come il banco.
Il volume è pieno entro una distanza minima e poi cala come `min / (min + (d − min))`: con 12 m il
motore è pieno dalla cabina, a 10 m dal centro del treno, e a 300 m scende al 4 %; la tromba, con
25 m, arriva più lontano. Il suono si aggiorna dopo treno e camera, per la stessa ragione della
Tappa 09. SFML riproduce i suoni in un suo thread: a ogni frame cambiano solo volume, tono e
posizione, quindi il costo per il disegno è trascurabile.

**Limiti consapevoli:** a pieni giri si sente il suono del minimo accelerato, non un motore sotto
sforzo; la tromba è di una locomotiva australiana, e la registrazione originale è già saturata;
nel freno si sentono anche le ruote; dalla cabina il motore suona come da fuori, senza
l'attenuazione delle pareti; non c'è l'effetto Doppler.

---

## 15. Risorse esterne e codice non sviluppato autonomamente

### Librerie

| Libreria | Uso |
|---|---|
| SFML 3.0.2 | finestra, contesto OpenGL, input; lettura delle immagini (`sf::Image`); audio (sottotappa 12/2) |
| glad | caricamento delle funzioni OpenGL 4.1 (file `glad/gl.h`, lo stesso dei laboratori) |
| GLM 1.0.3 | vettori e matrici |
| cgltf 1.15 | lettura dei modelli 3D in formato glTF 2.0 (Tappa 06); un solo header, licenza MIT |
| stb_easy_font 1.2 | scritta della velocità a schermo (Tappa 08); un solo header, pubblico dominio o MIT |

### Codice dei laboratori del corso

Dal **Laboratorio 07** (`05_raw_mouse_input` e header collegati) derivano i file seguenti, che ho
poi modificato come descritto nelle sezioni delle tappe. Ogni file lo indica anche nel commento
iniziale.

| File del progetto | Origine | Modifiche principali |
|---|---|---|
| `setup.hh` | classe `Setup` | titolo della finestra; percorso delle risorse (Tappa 03) |
| `shaders.hh` | `hotshaders.hh` | `#include` espliciti per Apple Clang |
| `matrices.hh` | `matrices.hh` | funzioni `inline`, `rotation_z` corretta |
| `camera.hh` | classe `Camera` (vista in prima persona) | piani di ritaglio fissi, movimento WASD/EQ, rotazione con trascinamento del mouse e frecce, zoom separato, altezza minima, posizione dell'occhio (Tappa 03), camere del treno (Tappa 09) |
| `mesh.hh` | classe `GPUMesh` | vertici generati nel codice invece che letti da file `.off`; coordinate uv; generatori della sfera e del cubo (Tappa 03); tipo di primitiva come parametro (Tappa 04); il cubo diventa `append_box`, che aggiunge un parallelepipedo a una mesh esistente (Tappa 05); `append_cone` per la chioma degli alberi (Tappa 11) |
| `input.hh` | gestori degli eventi di `05_raw_mouse_input.cc` | rotazione con trascinamento del mouse, tasti per posizione fisica; spostati in un file a parte nella Tappa 03 |
| `risorse/shaders/lit.*` | `shader_phong.vert` / `shader_phong.frag` | luce direzionale invece che puntiforme, colore di base da texture o da colore fisso (Tappa 03) |

### Risorse grafiche e sonore

| Risorsa | Fonte | Licenza |
|---|---|---|
| `risorse/textures/grass004_color.jpg` | [Grass 004](https://ambientcg.com/view?id=Grass004) di ambientCG, mappa *Color* 1K | CC0 1.0 (pubblico dominio) |
| `risorse/textures/rocks006_color.jpg` | [Rocks 006](https://ambientcg.com/view?id=Rocks006) di ambientCG, mappa *Color* 1K | CC0 1.0 (pubblico dominio) |
| `risorse/textures/wood062_color.jpg` | [Wood 062](https://ambientcg.com/view?id=Wood062) di ambientCG, mappa *Color* 1K | CC0 1.0 (pubblico dominio) |
| `risorse/textures/concrete034_color.jpg` | [Concrete 034](https://ambientcg.com/view?id=Concrete034) di ambientCG, mappa *Color* 1K | CC0 1.0 (pubblico dominio) |
| `risorse/textures/facade018a_color.jpg`, `facade020a_color.jpg`, `facade022a_color.jpg` | [Facade 018 A](https://ambientcg.com/view?id=Facade018A), [020 A](https://ambientcg.com/view?id=Facade020A) e [022 A](https://ambientcg.com/view?id=Facade022A) di ambientCG, mappe *Color* 1K | CC0 1.0 (pubblico dominio) |
| `risorse/textures/road007_color.jpg` | [Road 007](https://ambientcg.com/view?id=Road007) di ambientCG, mappa *Color* 1K | CC0 1.0 (pubblico dominio) |
| `risorse/textures/moss004_color.jpg`, `bark014_color.jpg` | [Moss 004](https://ambientcg.com/view?id=Moss004) e [Bark 014](https://ambientcg.com/view?id=Bark014) di ambientCG, mappe *Color* 1K | CC0 1.0 (pubblico dominio) |
| `risorse/textures/ground048_color.jpg`, `ground104_color.jpg` | [Ground 048](https://ambientcg.com/view?id=Ground048) e [Ground 104](https://ambientcg.com/view?id=Ground104) di ambientCG, mappe *Color* 1K | CC0 1.0 (pubblico dominio) |
| `risorse/models/aln663/` | [Simple Italian Train 3D model](https://sketchfab.com/3d-models/simple-italian-train-3d-model-2ce6f009744b4807a25ef5f7b4e36b8b) di [pasticcia](https://sketchfab.com/pasticciona), Sketchfab; senza le *normal map* | [CC BY 4.0](http://creativecommons.org/licenses/by/4.0/) |
| `risorse/models/fermata/` | [Fermata Galdo](https://sketchfab.com/3d-models/fermata-galdo-6f8b4289eea245a88df956bed04d5db8) di [brunotag](https://sketchfab.com/brunotag), Sketchfab; nella scena solo l'edificio; dalla 10/3 la scritta «GALDO» è cancellata dalla texture | [CC BY 4.0](http://creativecommons.org/licenses/by/4.0/) |
| `risorse/textures/cartello_castellarquato.png` | generata per il progetto con Pillow (Python), carattere DejaVu Sans Condensed Bold | carattere: [licenza DejaVu](https://dejavu-fonts.github.io/License.html) (libera) |
| `risorse/textures/tachimetro.png` | generata per il progetto con Pillow (Python), carattere DejaVu Sans Condensed Bold | carattere: [licenza DejaVu](https://dejavu-fonts.github.io/License.html) (libera) |
| `risorse/sounds/motore.wav` | [Taiwan Alishan forest railway Zhaoping Station – Diesel Train Idling](https://freesound.org/people/BayTsai/sounds/860233/) di BayTsai, Freesound; tagliato, mono, in loop | CC0 1.0 (pubblico dominio) |
| `risorse/sounds/freno.wav` | [Train braking](https://freesound.org/people/jankooiker/sounds/237939/) di jankooiker, Freesound; tagliato, mono, in loop | CC0 1.0 (pubblico dominio) |
| `risorse/sounds/tromba.wav` | [Diesel Locomotive Horn – 2300 Class](https://freesound.org/people/JotrainG/sounds/662553/) di JotrainG, Freesound | CC0 1.0 (pubblico dominio) |

### Strumenti di intelligenza artificiale

Durante lo sviluppo ho usato un assistente di programmazione basato su AI (Claude, di
Anthropic) per:

- analizzare il codice del Lab07 e individuarne i difetti;
- proporre e scrivere parti del codice delle tappe, che ho poi verificato, compilato e provato;
- redigere la documentazione (README e questa relazione).

Le scelte di progetto (scena, piano delle tappe e delle sottotappe, comandi, organizzazione del
repository) le ho prese io, e ho esaminato e provato tutto il codice prima di inserirlo nel
repository.
