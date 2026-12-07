# Relazione – Simulatore di modellino di treno

Progetto finale del corso di **Fondamenti di Computer Graphics** (UniGe, a.a. 2025/26).
Per compilare ed eseguire il progetto e per l'elenco dei comandi vedere il [README](README.md).

## Indice

1. [Scopo del progetto](#1-scopo-del-progetto)
2. [Organizzazione del lavoro](#2-organizzazione-del-lavoro)
3. [Tappa 01 – La tela](#3-tappa-01--la-tela)
4. [Tappa 02 – Il prato](#4-tappa-02--il-prato)
5. [Tappa 03 – La luce](#5-tappa-03--la-luce)
6. [Risorse esterne e codice non sviluppato autonomamente](#6-risorse-esterne-e-codice-non-sviluppato-autonomamente)

---

## 1. Scopo del progetto

L'applicazione è un **simulatore 3D di un modellino di treno**, scritto in C++ con SFML 3.0
(finestra e input), OpenGL 4.1 core con glad (grafica) e GLM (calcoli).

L'idea nasce dal suggerimento dei docenti: un terreno, un sistema di rotaie posato sul terreno,
un treno che percorre le rotaie, dei comandi per muoverlo e due sistemi di camera, uno libero
per un osservatore che si muove sopra il terreno e uno legato al treno.

Il progetto concordato prevede:

- un plastico **piatto**, ricoperto di prato, con alcuni alberi e case come punti di riferimento;
- un **tracciato chiuso a forma di fagiolo**, senza scambi;
- una **locomotiva con due carrozze**, costruite da primitive geometriche generate nel codice e
  rivestite di texture;
- la **guida manuale** del treno (accelerare, frenare, retromarcia) con inerzia;
- una **stazione** (piccolo edificio e banchina);
- una **camera libera** e una **camera in terza persona** che segue il treno.

L'obiettivo non è il realismo fotografico ma una scena chiara e curata, costruita per passi.

## 2. Organizzazione del lavoro

Il progetto segue la struttura "a cartelle" indicata nelle regole d'esame:

- ogni cartella `TappaXX/` contiene una versione completa e autonoma del programma; una nuova
  tappa nasce come copia della precedente, a cui si aggiunge una funzionalità;
- la cartella `risorse/` (shader e texture) è comune a tutte le tappe e i programmi la cercano
  con il percorso relativo `../risorse/`;
- un solo `CMakeLists.txt`, ricavato da quello dei laboratori, compila tutte le tappe con un
  unico comando; gli eseguibili finiscono in `build/bin/`.

Due regole, decise durante lo sviluppo, tengono coerenti le tappe tra loro:

- **Uno shader già usato da una tappa non si modifica più.** Le tappe sono copie separate, ma
  la cartella `risorse/` è condivisa: modificare uno shader per una tappa nuova cambierebbe
  anche l'aspetto delle tappe precedenti, o le romperebbe. Quando serve uno shader diverso si
  crea un file nuovo (per esempio `ground_textured` nella Tappa 02, `sun` nella Tappa 03) e
  quello vecchio resta per le tappe che lo usano.
- **Codice diviso per responsabilità** (dalla Tappa 03). Nelle prime due tappe tutto il
  programma stava in `main.cpp`; con l'arrivo del sole, e poi della luce e di altri oggetti,
  il file sarebbe cresciuto troppo. Ogni tappa resta formata da un solo file `.cpp` (`main.cpp`) e da
  header `.hh`, come nei laboratori:

  | File | Contenuto |
  |---|---|
  | `main.cpp` | avvio e ciclo principale |
  | `scene.hh` | cosa c'è nel mondo e come si disegna |
  | `input.hh` | tastiera e mouse → comandi della camera |
  | `camera.hh`, `mesh.hh`, `texture.hh`, `shaders.hh`, `setup.hh`, `matrices.hh` | componenti di base |
  | `sun.hh`, … | moduli introdotti dalle singole tappe |

Il codice di partenza è quello del **Laboratorio 07** (programma `05_raw_mouse_input`): da lì
vengono la creazione della finestra e del contesto OpenGL, il caricamento degli shader, la camera
in prima persona, le funzioni per le matrici e la classe per le mesh sulla GPU. Sono state
scartate le parti legate agli esercizi del laboratorio (trackball, stanza con i tavoli, modelli
`.off` scaricati da internet, tasti per cambiare shader).


---

## 3. Tappa 01 – La tela

### Obiettivo

Preparare la "tela" su cui verrà costruito tutto il resto: una finestra con il cielo, un terreno
piatto e una camera libera per muoversi sopra di esso.

<!-- screenshot: panoramica della Tappa 01 (docs/img/tappa01_panoramica.png) -->

### Cosa aggiunge

- Finestra 1280×720 con contesto **OpenGL 4.1 core**.
- **Cielo**: per ora è il colore di sfondo (azzurro) con cui si cancella lo schermo a ogni frame.
- **Terreno** quadrato di 200 × 200 m, formato da due triangoli generati nel codice.
- **Camera libera** in prima persona:
  - movimento con `W A S D` sul piano orizzontale e `E Q` in verticale, come un osservatore che
    cammina sopra il plastico;
  - rotazione della vista **trascinando con il tasto sinistro del mouse** oppure con le frecce;
  - zoom con la rotella e tre obiettivi preimpostati (`1` grandangolo, `2` normale,
    `3` teleobiettivo);
  - `R` riporta la camera nella posizione iniziale.

### Soluzioni tecniche

- **Terreno a scacchiera calcolato nello shader.** Senza luce e senza texture un terreno di un
  solo colore appare come una macchia piatta, e non si percepisce né la distanza né il movimento
  della camera. Lo shader `ground_checker.frag` colora il terreno a riquadri di 10 m, alternando
  due verdi in base alla posizione nel mondo (`floor` delle coordinate x e z, poi `mod 2`).
  Non serve nessuna texture.
- **Movimento indipendente dalla velocità del computer.** Gli spostamenti sono in metri al
  secondo e in gradi al secondo, moltiplicati per il tempo trascorso dall'ultimo frame. Questo
  tempo è limitato a 0,1 s, così dopo una pausa (per esempio mentre si trascina la finestra) la
  camera non fa un salto.
- **Tasti per posizione fisica.** Si usano gli *scancode* di SFML: `W A S D` restano nella stessa
  posizione anche su tastiere con disposizione diversa.
- **Diagonali alla stessa velocità.** La direzione di movimento viene normalizzata, così premendo
  insieme `W` e `D` non si va più veloci.
- **La camera non scende sotto il terreno** (altezza minima 0,5 m).
- **Perdita del focus.** Se la finestra perde il focus mentre un tasto è premuto, il rilascio non
  arriva mai e la camera continuerebbe a muoversi da sola: all'evento `FocusLost` si fermano
  tutti i movimenti.

### Problemi riscontrati e soluzioni

**Difetti del codice del Lab07.** Il codice di partenza era pensato per osservare un oggetto
vicino all'origine, non per muoversi in un mondo ampio. Analizzandolo sono emersi alcuni
problemi, corretti in questa tappa:

| Problema nel Lab07 | Soluzione adottata |
|---|---|
| I piani di ritaglio vicino e lontano dipendevano dalla distanza della camera dall'origine (il piano vicino scendeva fino a 0,0001), con perdita di precisione della profondità | piani fissi a 0,1 m e 1000 m, adatti a un mondo di 200 m |
| `rotation_z` in `matrices.hh` deformava invece di ruotare | formula corretta |
| Le funzioni di `matrices.hh` non erano `inline`: con più file `.cpp` che includono l'header la compilazione fallisce con "duplicate symbol" | tutte le funzioni dichiarate `inline` |
| Lo stesso indicatore `forward` comandava sia lo zoom sia l'avanzamento della camera | comandi separati: lo zoom ha la rotella e i tasti `1 2 3` |
| Gli shader venivano cercati nella cartella da cui si lanciava il programma | percorsi relativi `../risorse/...`, con il programma lanciato da `build/` |

**Implementazione di glad inclusa più volte.** La libreria glad va "istanziata" definendo
`GLAD_GL_IMPLEMENTATION` prima di includerla, una sola volta in tutto il programma. Ma anche gli
header del progetto includono `glad/gl.h`, e la parte di implementazione non è protetta contro le
inclusioni multiple. Soluzione: in `main.cpp` la macro viene definita, si include glad e la macro
viene subito annullata (`#undef`), così le inclusioni successive vedono solo le dichiarazioni.

**La rotazione della vista con il mouse (evoluzione in tre passi).**

1. *Prima versione: il metodo del Lab07.* Un clic bloccava il cursore nella finestra e lo
   nascondeva; la rotazione veniva letta dal movimento "grezzo" del mouse (evento
   `MouseMovedRaw`). Su macOS questo richiede in più la libreria di sistema CoreGraphics, perché
   SFML non fornisce il movimento grezzo.
2. *Problema e prima soluzione.* Durante lo sviluppo, sotto **WSL** (Linux dentro Windows) il
   blocco del cursore e il movimento grezzo non funzionavano correttamente e la vista diventava
   incontrollabile. La rotazione con il mouse è stata tolta: la vista si ruotava solo con le
   frecce, ed è sparita anche la dipendenza da CoreGraphics.
3. *Secondo problema e soluzione finale.* Pensando alle tappe successive è emerso un problema
   di usabilità: quando si guiderà il treno con la tastiera, ruotare la vista con le frecce
   costringerebbe a usare due mani sulla tastiera. Il mouse è stato quindi reintrodotto in un
   modo diverso: **la vista si ruota trascinando con il tasto sinistro**, come nei programmi di
   modellazione 3D. Si usa solo il normale evento `MouseMoved` di SFML: la rotazione è la
   differenza tra la posizione del cursore e quella dell'evento precedente, moltiplicata per una
   sensibilità di 0,2 gradi per pixel. Il cursore resta visibile e libero, quindi non servono né
   il blocco del cursore né l'input grezzo, e la soluzione funziona allo stesso modo su Linux,
   WSL, Windows e macOS senza librerie aggiuntive.
   - Si è scelto il tasto sinistro perché sul trackpad di un portatile trascinare con il destro è
     scomodo.
   - Se il tasto viene rilasciato fuori dalla finestra il programma potrebbe non ricevere
     l'evento di rilascio: a ogni movimento si ricontrolla che il tasto sia ancora premuto.
   - Le frecce restano come comando alternativo.

   Questa modifica è stata applicata sia alla Tappa 01 sia alla Tappa 02, così tutte le tappe
   partono dalla stessa camera.

---

## 4. Tappa 02 – Il prato

### Obiettivo

Sostituire la scacchiera della Tappa 01 con un vero prato: il terreno viene ricoperto da una
texture d'erba.

<!-- screenshot: prima/dopo, scacchiera della Tappa 01 e prato della Tappa 02 dalla stessa inquadratura -->

### Cosa aggiunge

- Classe **`Texture`** (`texture.hh`): carica un'immagine da file e la trasferisce sulla GPU.
- **Coordinate texture (uv)** nei vertici delle mesh.
- Shader **`ground_textured`**, che colora il terreno leggendo la texture.
- Texture **Grass 004** di ambientCG (licenza CC0, vedi la sezione 6).

### Soluzioni tecniche

- **Caricamento delle immagini con SFML.** Per leggere i file JPG/PNG si usa `sf::Image`, del
  modulo Graphics di SFML, già tra le librerie ammesse: non serve una libreria esterna come
  `stb_image`. Per questo, dalla Tappa 02, l'eseguibile è collegato anche a `SFML::Graphics`.
- **Orientamento dell'immagine.** SFML memorizza le righe dei pixel dall'alto verso il basso,
  mentre OpenGL si aspetta per prima la riga in basso (v = 0): l'immagine viene ribaltata
  (`flipVertically`) prima di essere caricata.
- **Texture ripetuta.** Un'unica immagine stirata su 200 m sarebbe sfocatissima. Le coordinate uv
  sono quindi calcolate in modo che una copia della texture copra 4 × 4 m, e vanno ben oltre
  l'intervallo [0, 1]; con `GL_REPEAT` la texture si ripete. Sul terreno ci sono così 50 × 50
  copie dell'erba.
- **Mipmap e filtro trilineare.** Da lontano molti pixel della texture cadono in un solo pixel
  dello schermo e l'erba tenderebbe a "tremolare" mentre la camera si muove (aliasing). Si
  generano le mipmap (versioni sempre più piccole della texture) e si usa il filtro
  `GL_LINEAR_MIPMAP_LINEAR`, che interpola sia tra i pixel sia tra due livelli di mipmap.
- **Formato dei vertici esteso.** I vertici passano da 6 a 8 valori: posizione, normale e la
  nuova coppia uv come attributo 2. Le normali sono già presenti in vista della luce.
- **Le risorse della tappa precedente restano intatte.** La scacchiera non è stata modificata ma
  affiancata da un nuovo shader (`ground_textured`): la Tappa 01 continua a usare
  `ground_checker` e funziona come prima.

<!-- screenshot: dettaglio dell'erba da vicino -->

---

## 5. Tappa 03 – La luce

### Obiettivo

Illuminare il plastico con un **sole**: una sorgente di luce che dia volume agli oggetti e che
sia anche visibile nel cielo, come una sfera luminosa dai contorni non del tutto netti.

La tappa è divisa in tre sottotappe, ognuna salvata con un proprio commit:

| Sottotappa | Contenuto |
|---|---|
| 3/1 | il sole compare nel cielo, ma non illumina ancora la scena |
| 3/2 | il sole diventa la sorgente di luce della scena |
| 3/3 | oggetti temporanei per verificare che l'illuminazione funzioni |

### Sottotappa 3/1 – Il sole nel cielo

<!-- screenshot: il sole nel cielo, con il disco sfumato e l'alone -->

#### Cosa aggiunge

- **Il sole** (`sun.hh`, shader `sun.vert` / `sun.frag`): una sfera luminosa nel cielo, con il
  bordo sfumato e un alone. Il prato è disegnato come nella Tappa 02: il sole non lo illumina
  ancora.
- **Generatore di sfere** (`make_sphere` in `mesh.hh`).
- Codice diviso in più file (vedi la sezione 2).

I comandi non cambiano rispetto alla Tappa 02. Il sole si trova girandosi verso destra e
alzando lo sguardo.

#### Dove sta il sole

La posizione del sole nel cielo è data da una **direzione**, ricavata da due angoli come si fa
in astronomia:

- **elevazione** = 35° sopra l'orizzonte;
- **azimut** = 60°, misurato sul piano del terreno a partire dall'asse +z verso +x.

```
verso_il_sole = ( cos(elev)·sin(az),  sin(elev),  cos(elev)·cos(az) )
```

Questa stessa direzione, nella sottotappa 3/2, diventerà la direzione della luce.

**Sempre alla stessa distanza dalla camera.** Il sole vero è così lontano da sembrare
all'infinito. Se la sfera avesse una posizione fissa nel mondo, camminando sul plastico ci si
avvicinerebbe o allontanerebbe, e la si vedrebbe spostarsi nel cielo. Il sole viene invece
disegnato a ogni frame in

```
centro_del_sole = posizione_camera + verso_il_sole · 600 m
```

Muovendo la camera il sole la segue e resta sempre nello stesso punto del cielo, come quello
vero. Per questo la camera fornisce la propria posizione (`Camera::eye()`). La distanza di 600 m
è scelta per stare dentro il piano di ritaglio lontano (1000 m), alone compreso. Il raggio si
ricava dalla dimensione apparente voluta, `raggio = distanza · tan(2,5°)`. Il sole vero appare
molto più piccolo (circa 0,27°), ma sullo schermo sarebbe un puntino di pochi pixel.

#### Soluzioni tecniche

**La sfera.** È costruita come una griglia di paralleli e meridiani (coordinate sferiche).
Sulla sfera unitaria la normale in un punto coincide con il vettore posizione. Il meridiano di
partenza è duplicato, così le coordinate uv non saltano da 1 a 0 dentro un triangolo. I
triangoli sono in senso antiorario visti da fuori, come richiede il back-face culling.

**Una sfera emissiva.** Il sole non è illuminato da nessuno: la luce la emette lui. Ha quindi
uno shader a parte, che gli dà un colore proprio senza calcoli di luce.

**Bordo sfumato e alone.** Per un contorno non netto si sfrutta la geometria della sfera: il
coseno tra la normale e la direzione verso l'osservatore vale 1 al centro del disco visto dalla
camera e scende a 0 sul contorno. L'opacità del sole è funzione di questo coseno:

```
alpha = intensità · smoothstep(0, morbidezza, N·V)
```

La stessa sfera viene disegnata due volte con parametri diversi:

| | Raggio | Intensità | Morbidezza | Risultato |
|---|---|---|---|---|
| Alone | 3,5 × disco | 0,6 | 1,0 | velo chiaro che sfuma con continuità fino al bordo |
| Disco | 1 | 1,0 | 0,6 | pieno al centro, bordo sfumato |

`smoothstep` passa da 0 a 1 con pendenza nulla agli estremi, quindi i bordi non mostrano uno
scalino.

**Trasparenza e ordine di disegno.** Il sole è semitrasparente, quindi:

1. si disegna **dopo** gli oggetti opachi (per ora il prato), che hanno già scritto colore e
   profondità;
2. si attiva il **blending** (`GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA`): il colore del sole si
   mescola con quello già presente (il cielo) in proporzione ad alpha;
3. si disattiva la **scrittura della profondità**: l'alone, disegnato per primo, altrimenti
   farebbe scartare il disco che sta "dietro" la sua superficie. Il **test** di profondità
   invece resta attivo, così un oggetto davanti al sole lo nasconde correttamente.

#### Problemi riscontrati e soluzioni

**Il colore dell'alone.** La prima versione sommava il colore del sole a quello del cielo
(blending additivo, `GL_ONE`). Il risultato era un alone azzurro-ciano invece che caldo: il
cielo ha già molto verde e blu, e sommandoci un giallo i canali verde e blu arrivano a
saturazione prima del rosso. La seconda versione mescolava i colori (blending classico) con un
alone giallo, ma la media tra giallo e azzurro dava un grigio-verde spento. La soluzione finale
usa il blending classico con un alone quasi bianco, appena caldo: mescolato con il cielo
produce un azzurro sempre più chiaro verso il sole, come avviene nel cielo vero.

**Bordo del disco troppo netto.** Nella prima versione l'opacità era una potenza del coseno
(`pow(N·V, esponente)`). Con un esponente basso il disco restava pieno ma il bordo, visto da
lontano, appariva netto. Con `smoothstep` e un solo parametro di morbidezza si controlla
direttamente quanta parte del raggio è sfumata, e lo stesso parametro descrive sia il disco sia
l'alone.

---

## 6. Risorse esterne e codice non sviluppato autonomamente

### Librerie

| Libreria | Uso |
|---|---|
| SFML 3.0.2 | finestra, contesto OpenGL, input; lettura delle immagini (`sf::Image`) |
| glad | caricamento delle funzioni OpenGL 4.1 (file `glad/gl.h`, lo stesso dei laboratori) |
| GLM 1.0.3 | vettori e matrici |

### Codice dei laboratori del corso

Dal **Laboratorio 07** (`05_raw_mouse_input` e header collegati) derivano i file seguenti, poi
modificati come descritto nella sezione della Tappa 01. Ogni file lo indica anche nel commento
iniziale.

| File del progetto | Origine | Modifiche principali |
|---|---|---|
| `setup.hh` | classe `Setup` | titolo della finestra |
| `shaders.hh` | `hotshaders.hh` | `#include` espliciti per Apple Clang |
| `matrices.hh` | `matrices.hh` | funzioni `inline`, `rotation_z` corretta |
| `camera.hh` | classe `Camera` (vista in prima persona) | piani di ritaglio fissi, movimento WASD/EQ, rotazione con trascinamento del mouse e frecce, zoom separato, altezza minima |
| `mesh.hh` | classe `GPUMesh` | vertici generati nel codice invece che letti da file `.off`; coordinate uv; generatore della sfera (Tappa 03) |
| `input.hh` | gestori degli eventi di `05_raw_mouse_input.cc` | rotazione con trascinamento del mouse, tasti per posizione fisica; spostati in un file a parte nella Tappa 03 |

### Risorse grafiche

| Risorsa | Fonte | Licenza |
|---|---|---|
| `risorse/textures/grass004_color.jpg` | [Grass 004](https://ambientcg.com/view?id=Grass004) di ambientCG, mappa *Color* 1K | CC0 1.0 (pubblico dominio) |

### Strumenti di intelligenza artificiale

Durante lo sviluppo è stato usato un assistente di programmazione basato su AI (Claude, di
Anthropic) per:

- analizzare il codice del Lab07 e individuarne i difetti;
- proporre e scrivere parti del codice delle tappe, poi verificate, compilate e provate;
- redigere la documentazione (README e questa relazione).

Le scelte di progetto (scena, piano delle tappe, comandi, organizzazione del repository) sono
state prese dall'autore, e tutto il codice è stato esaminato e provato prima di essere inserito
nel repository.
