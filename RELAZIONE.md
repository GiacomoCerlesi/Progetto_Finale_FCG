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
14. [Risorse esterne e codice non sviluppato autonomamente](#14-risorse-esterne-e-codice-non-sviluppato-autonomamente)

---

## 1. Scopo del progetto

Ho sviluppato un **simulatore 3D di un modellino di treno**, scritto in C++ con SFML 3.0
(finestra e input), OpenGL 4.1 core con glad (grafica) e GLM (calcoli).

L'idea nasce dal suggerimento dei docenti: un terreno, un sistema di rotaie posato sul terreno,
un treno che percorre le rotaie, dei comandi per muoverlo e due sistemi di camera, uno libero
per un osservatore che si muove sopra il terreno e uno legato al treno.

Il progetto che ho concordato prevede:

- un plastico **piatto**, ricoperto di prato, con alcuni condomini come punti di riferimento;
- un **tracciato chiuso a forma di fagiolo**, senza scambi;
- una **locomotiva con due carrozze**, costruite da primitive geometriche generate nel codice e
  rivestite di texture (dalla Tappa 06, su consiglio dei docenti, un'automotrice da un modello 3D
  scaricato: vedi la sezione 8);
- la **guida manuale** del treno (accelerare, frenare, retromarcia) con inerzia;
- una **stazione** (piccolo edificio e banchina);
- una **camera libera** e una **camera dal punto di vista del treno**, alternabili con un tasto.

Il mio obiettivo non è il realismo fotografico, ma una scena chiara e curata, costruita per
passi.

## 2. Organizzazione del lavoro

Ho seguito la struttura "a cartelle" indicata nelle regole d'esame:

- ogni cartella `TappaXX/` contiene una versione completa e autonoma del programma; una nuova
  tappa nasce come copia della precedente, a cui aggiungo una funzionalità;
- la cartella `risorse/` (shader e texture) è comune a tutte le tappe e i programmi la cercano
  con il percorso relativo `../risorse/`;
- un solo `CMakeLists.txt`, ricavato da quello dei laboratori, compila tutte le tappe con un
  unico comando; gli eseguibili finiscono in `build/bin/`.

Dalla Tappa 03 alcune tappe sono divise in **sottotappe** (3/1, 3/2, …). Le sottotappe non hanno
una cartella propria: sono passi successivi dentro la stessa cartella `TappaXX/`, ognuno salvato
con un suo commit, così nella storia del repository si vede come la tappa è cresciuta.

Sono partito dal codice del **Laboratorio 07** (programma `05_raw_mouse_input`): da lì vengono
la creazione della finestra e del contesto OpenGL, il caricamento degli shader, la camera in
prima persona, le funzioni per le matrici e la classe per le mesh sulla GPU. Ho scartato le
parti legate agli esercizi del laboratorio (trackball, stanza con i tavoli, modelli `.off`
scaricati da internet, tasti per cambiare shader).

Durante lo sviluppo mi sono dato due regole per tenere coerenti le tappe tra loro:

- **Uno shader già usato da una tappa non si modifica più.** Le tappe sono copie separate, ma
  la cartella `risorse/` è condivisa: se modificassi uno shader per una tappa nuova
  cambierei anche l'aspetto delle tappe precedenti, o le romperei. Quando mi serve uno shader
  diverso ne creo uno nuovo (per esempio `ground_textured` nella Tappa 02, `sun` e `lit` nella
  Tappa 03, `flat` nella Tappa 04) e quello vecchio resta per le tappe che lo usano.
- **Codice diviso per responsabilità** (dalla Tappa 03). Nelle prime due tappe tutto il
  programma stava in `main.cpp`; con l'arrivo del sole, della luce e poi di altri oggetti il
  file sarebbe cresciuto troppo. Ogni tappa resta formata da un solo file `.cpp` (`main.cpp`) e
  da header `.hh`, come nei laboratori:

  | File | Contenuto |
  |---|---|
  | `main.cpp` | avvio e ciclo principale |
  | `scene.hh` | cosa c'è nel mondo e come si disegna |
  | `input.hh` | tastiera e mouse → comandi della camera |
  | `camera.hh`, `mesh.hh`, `texture.hh`, `shaders.hh`, `setup.hh`, `matrices.hh` | componenti di base |
  | `sun.hh`, `lit.hh`, `track.hh`, `flat.hh`, `railway.hh`, `model.hh`, `train.hh`, … | moduli introdotti dalle singole tappe |

---

## 3. Tappa 01 – La tela

Il primo obiettivo era preparare la "tela" su cui costruire tutto il resto: una finestra con il
cielo, un terreno piatto e una camera libera per muovermi sopra di esso.

![Tappa 01](docs/img/tappa01.png)

### Cosa aggiunge

- Finestra 1280×720 con contesto **OpenGL 4.1 core**.
- **Cielo**: per ora è il colore di sfondo (azzurro) con cui cancello lo schermo a ogni frame.
- **Terreno** a forma di disco, di raggio 300 m, formato da triangoli generati nel codice.
- **Camera libera** in prima persona:
  - movimento con `W A S D` sul piano orizzontale e `E Q` in verticale, come un osservatore che
    cammina sopra il plastico;
  - rotazione della vista **trascinando con il tasto sinistro del mouse** oppure con le frecce;
  - zoom con la rotella e tre obiettivi preimpostati (`1` grandangolo, `2` normale,
    `3` teleobiettivo);
  - `R` riporta la camera nella posizione iniziale.

### Le scelte che ho fatto

- **Un terreno circolare.** Nella prima versione il terreno era un quadrato di 200 × 200 m, due
  soli triangoli. Arrivato alla Tappa 05, con massicciata e binari in scena, mi sono accorto di
  due problemi: lo spazio era poco (il tracciato sembrava compresso e non restava posto per
  stazione, alberi e case) e dall'alto si vedevano gli angoli del quadrato, cioè la "fine del
  mondo". Ho quindi rivisto il terreno a partire da questa tappa: ora è un **disco di raggio
  300 m**, il cui bordo è alla stessa distanza in ogni direzione. Il cerchio è approssimato da un
  poligono di 128 lati, costruito come un "ventaglio" di triangoli che hanno tutti un vertice nel
  centro; con 300 m di raggio il poligono si scosta dal cerchio vero di meno di 10 cm. Come per
  il quadrato, i triangoli sono in senso antiorario visti dall'alto, altrimenti il back-face
  culling li scarterebbe. Ho valutato anche una leggera nebbia che sfumasse il bordo nel colore
  del cielo, ma ho preferito non aggiungere uno shader solo per questo.
- **Terreno a scacchiera calcolato nello shader.** Senza luce e senza texture, un terreno di un
  solo colore appare come una macchia piatta: non si percepisce né la distanza né il movimento
  della camera. Ho quindi scritto lo shader `ground_checker.frag`, che colora il terreno a
  riquadri di 10 m alternando due verdi in base alla posizione nel mondo (`floor` delle
  coordinate x e z, poi `mod 2`). Non serve nessuna texture.
- **Movimento indipendente dalla velocità del computer.** Esprimo gli spostamenti in metri al
  secondo e le rotazioni in gradi al secondo, moltiplicati per il tempo trascorso dall'ultimo
  frame. Limito questo tempo a 0,1 s, così dopo una pausa (per esempio mentre si trascina la
  finestra) la camera non fa un salto.
- **Tasti per posizione fisica.** Uso gli *scancode* di SFML: `W A S D` restano nella stessa
  posizione anche su tastiere con disposizione diversa.
- **Diagonali alla stessa velocità.** Normalizzo la direzione di movimento, così premendo insieme
  `W` e `D` non si va più veloci.
- **La camera non scende sotto il terreno** (altezza minima 0,5 m).
- **Perdita del focus.** Se la finestra perde il focus mentre un tasto è premuto, il rilascio non
  arriva mai e la camera continuerebbe a muoversi da sola: all'evento `FocusLost` fermo tutti i
  movimenti.

### Problemi riscontrati e soluzioni

**Difetti del codice del Lab07.** Il codice di partenza era pensato per osservare un oggetto
vicino all'origine, non per muoversi in un mondo ampio. Analizzandolo ho trovato alcuni problemi,
che ho corretto in questa tappa:

| Problema nel Lab07 | Come l'ho risolto |
|---|---|
| I piani di ritaglio vicino e lontano dipendevano dalla distanza della camera dall'origine (il piano vicino scendeva fino a 0,0001), con perdita di precisione della profondità | piani fissi a 0,1 m e 1000 m, adatti a un mondo di 600 m di diametro |
| `rotation_z` in `matrices.hh` deformava invece di ruotare | ho corretto la formula |
| Le funzioni di `matrices.hh` non erano `inline`: con più file `.cpp` che includono l'header la compilazione fallisce con "duplicate symbol" | ho dichiarato `inline` tutte le funzioni |
| Lo stesso indicatore `forward` comandava sia lo zoom sia l'avanzamento della camera | ho separato i comandi: lo zoom ha la rotella e i tasti `1 2 3` |
| Gli shader venivano cercati nella cartella da cui si lanciava il programma | uso percorsi relativi `../risorse/...` e lancio il programma da `build/` |

**Implementazione di glad inclusa più volte.** La libreria glad va "istanziata" definendo
`GLAD_GL_IMPLEMENTATION` prima di includerla, una sola volta in tutto il programma. Ma anche gli
header del progetto includono `glad/gl.h`, e la parte di implementazione non è protetta contro le
inclusioni multiple. La mia soluzione: in `main.cpp` definisco la macro, includo glad e annullo
subito la macro (`#undef`), così le inclusioni successive vedono solo le dichiarazioni.

**La rotazione della vista con il mouse (un'evoluzione in tre passi).**

1. *Prima versione: il metodo del Lab07.* Un clic bloccava il cursore nella finestra e lo
   nascondeva; la rotazione veniva letta dal movimento "grezzo" del mouse (evento
   `MouseMovedRaw`). Su macOS questo richiede in più la libreria di sistema CoreGraphics, perché
   SFML non fornisce il movimento grezzo.
2. *Il problema e la prima soluzione.* Sviluppando sotto **WSL** (Linux dentro Windows) mi sono
   accorto che il blocco del cursore e il movimento grezzo non funzionavano correttamente: la
   vista diventava incontrollabile. Ho quindi tolto la rotazione con il mouse e lasciato solo le
   frecce; con l'occasione è sparita anche la dipendenza da CoreGraphics.
3. *Un secondo problema e la soluzione finale.* Pensando alle tappe successive mi sono reso
   conto di un problema di usabilità: quando guiderò il treno con la tastiera, ruotare la vista
   con le frecce mi costringerebbe a usare due mani sulla tastiera. Ho quindi reintrodotto il
   mouse in un modo diverso: **la vista si ruota trascinando con il tasto sinistro**, come nei
   programmi di modellazione 3D. Uso solo il normale evento `MouseMoved` di SFML: la rotazione
   è la differenza tra la posizione del cursore e quella dell'evento precedente, moltiplicata
   per una sensibilità di 0,2 gradi per pixel. Il cursore resta visibile e libero, quindi non
   servono né il blocco del cursore né l'input grezzo, e la soluzione funziona allo stesso modo
   su Linux, WSL, Windows e macOS senza librerie aggiuntive.
   - Ho scelto il tasto sinistro perché sul trackpad di un portatile trascinare con il destro è
     scomodo.
   - Se il tasto viene rilasciato fuori dalla finestra il programma potrebbe non ricevere
     l'evento di rilascio: a ogni movimento ricontrollo che il tasto sia ancora premuto.
   - Le frecce restano come comando alternativo.

   Ho applicato questa modifica sia alla Tappa 01 sia alla Tappa 02, così tutte le tappe
   partono dalla stessa camera.

---

## 4. Tappa 02 – Il prato

In questa tappa ho sostituito la scacchiera della Tappa 01 con un vero prato: il terreno è
ricoperto da una texture d'erba.

![Tappa 02](docs/img/tappa02.png)

### Cosa aggiunge

- La classe **`Texture`** (`texture.hh`): carica un'immagine da file e la trasferisce sulla GPU.
- Le **coordinate texture (uv)** nei vertici delle mesh.
- Lo shader **`ground_textured`**, che colora il terreno leggendo la texture.
- La texture **Grass 004** di ambientCG (licenza CC0, vedi la sezione 14).

### Le scelte che ho fatto

- **Caricamento delle immagini con SFML.** Per leggere i file JPG/PNG avevo due strade: una
  libreria esterna come `stb_image`, molto usata nei tutorial di OpenGL, oppure `sf::Image` del
  modulo Graphics di SFML. Ho scelto la seconda perché SFML è già tra le librerie ammesse,
  mentre una libreria in più avrebbe dovuto essere concordata con i docenti. Per questo, dalla
  Tappa 02, l'eseguibile è collegato anche a `SFML::Graphics`.
- **Orientamento dell'immagine.** SFML memorizza le righe dei pixel dall'alto verso il basso,
  mentre OpenGL si aspetta per prima la riga in basso (v = 0): ribalto l'immagine
  (`flipVertically`) prima di caricarla.
- **Texture ripetuta.** Un'unica immagine stirata su 600 m sarebbe sfocatissima. Ho quindi
  calcolato le coordinate uv in modo che una copia della texture copra 4 × 4 m (uv = posizione
  in metri divisa per 4): vanno ben oltre l'intervallo [0, 1], e con `GL_REPEAT` la texture si
  ripete. Lungo il diametro del terreno ci sono così 150 copie dell'erba.
- **Mipmap e filtro trilineare.** Da lontano molti pixel della texture cadono in un solo pixel
  dello schermo e l'erba tenderebbe a "tremolare" mentre la camera si muove (aliasing). Genero
  le mipmap (versioni sempre più piccole della texture) e uso il filtro
  `GL_LINEAR_MIPMAP_LINEAR`, che interpola sia tra i pixel sia tra due livelli di mipmap. Ho
  valutato anche il filtro anisotropico, che migliora ancora il terreno visto di taglio, ma
  l'ho escluso: in OpenGL 4.1 è un'estensione, non una funzione garantita su tutti i sistemi.
- **Formato dei vertici esteso.** I vertici passano da 6 a 8 valori: posizione, normale e la
  nuova coppia uv come attributo 2. Le normali c'erano già, in vista della luce.
- **Le risorse della tappa precedente restano intatte.** Non ho modificato lo shader della
  scacchiera ma ne ho affiancato uno nuovo (`ground_textured`): la Tappa 01 continua a usare
  `ground_checker` e funziona come prima.

---

## 5. Tappa 03 – La luce

L'obiettivo della tappa è illuminare il plastico con un **sole**: una sorgente di luce che dia
volume agli oggetti e che sia anche visibile nel cielo, come una sfera luminosa dai contorni non
del tutto netti.

Ho diviso la tappa in tre sottotappe, ognuna salvata con un proprio commit:

| Sottotappa | Contenuto |
|---|---|
| 3/1 | il sole compare nel cielo, ma non illumina ancora la scena |
| 3/2 | il sole diventa la sorgente di luce della scena |
| 3/3 | oggetti temporanei per verificare che l'illuminazione funzioni |

### Sottotappa 3/1 – Il sole nel cielo

![Sottotappa 3/1](docs/img/tappa03_1.png)

#### Cosa aggiunge

- **Il sole** (`sun.hh`, shader `sun.vert` / `sun.frag`): una sfera luminosa nel cielo, con il
  bordo sfumato e un alone. Il prato è disegnato come nella Tappa 02: il sole non lo illumina
  ancora.
- Un **generatore di sfere** (`make_sphere` in `mesh.hh`).
- Il codice diviso in più file (vedi la sezione 2).

I comandi non cambiano rispetto alla Tappa 02. Il sole si trova girandosi verso destra e
alzando lo sguardo.

#### Dove sta il sole

La posizione del sole nel cielo è data da una **direzione**, che ricavo da due angoli come si fa
in astronomia:

- **elevazione** = 35° sopra l'orizzonte;
- **azimut** = 60°, misurato sul piano del terreno a partire dall'asse +z verso +x.

```
verso_il_sole = ( cos(elev)·sin(az),  sin(elev),  cos(elev)·cos(az) )
```

Ho preferito descrivere il sole con due angoli invece di scrivere direttamente un vettore,
perché gli angoli hanno un significato immediato ("quanto è alto, da che parte sta") e si
possono cambiare senza dover rinormalizzare nulla.

**Sempre alla stessa distanza dalla camera.** Il sole vero è così lontano da sembrare
all'infinito. La prima idea era dare alla sfera una posizione fissa nel mondo, molto lontana; ma
camminando sul plastico mi sarei avvicinato o allontanato, e l'avrei vista spostarsi nel cielo.
Disegno invece il sole a ogni frame in

```
centro_del_sole = posizione_camera + verso_il_sole · 600 m
```

Muovendo la camera il sole la segue e resta sempre nello stesso punto del cielo, come quello
vero. Per questo la camera fornisce la propria posizione (`Camera::eye()`). Ho scelto 600 m per
stare dentro il piano di ritaglio lontano (1000 m), alone compreso. Il raggio lo ricavo dalla
dimensione apparente che voglio, `raggio = distanza · tan(2,5°)`. Il sole vero appare molto più
piccolo (circa 0,27°), ma sullo schermo sarebbe un puntino di pochi pixel.

#### Come l'ho costruito

**La sfera.** La costruisco come una griglia di paralleli e meridiani (coordinate sferiche).
Sulla sfera unitaria la normale in un punto coincide con il vettore posizione. Duplico il
meridiano di partenza, così le coordinate uv non saltano da 1 a 0 dentro un triangolo. I
triangoli sono in senso antiorario visti da fuori, come richiede il back-face culling.

**Una sfera emissiva.** Il sole non è illuminato da nessuno: la luce la emette lui. Gli ho
quindi dato uno shader a parte, che assegna un colore proprio senza calcoli di luce.

**Bordo sfumato e alone.** Per ottenere un contorno non netto sfrutto la geometria della sfera:
il coseno tra la normale e la direzione verso l'osservatore vale 1 al centro del disco visto
dalla camera e scende a 0 sul contorno. L'opacità del sole è funzione di questo coseno:

```
alpha = intensità · smoothstep(0, morbidezza, N·V)
```

Disegno la stessa sfera due volte con parametri diversi:

| | Raggio | Intensità | Morbidezza | Risultato |
|---|---|---|---|---|
| Alone | 3,5 × disco | 0,6 | 1,0 | velo chiaro che sfuma con continuità fino al bordo |
| Disco | 1 | 1,0 | 0,6 | pieno al centro, bordo sfumato |

`smoothstep` passa da 0 a 1 con pendenza nulla agli estremi, quindi i bordi non mostrano uno
scalino.

**Trasparenza e ordine di disegno.** Il sole è semitrasparente, quindi:

1. lo disegno **dopo** gli oggetti opachi (per ora il prato), che hanno già scritto colore e
   profondità;
2. attivo il **blending** (`GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA`): il colore del sole si
   mescola con quello già presente (il cielo) in proporzione ad alpha;
3. disattivo la **scrittura della profondità**: altrimenti l'alone, disegnato per primo, farebbe
   scartare il disco che sta "dietro" la sua superficie. Il **test** di profondità invece resta
   attivo, così un oggetto davanti al sole lo nasconde correttamente.

#### Problemi riscontrati e soluzioni

**Il colore dell'alone.** Nella prima versione sommavo il colore del sole a quello del cielo
(blending additivo, `GL_ONE`). Il risultato era un alone azzurro-ciano invece che caldo: il cielo
ha già molto verde e blu, e sommandoci un giallo i canali verde e blu arrivano a saturazione
prima del rosso. Nella seconda versione mescolavo i colori (blending classico) con un alone
giallo, ma la media tra giallo e azzurro dava un grigio-verde spento. Alla fine ho tenuto il
blending classico con un alone quasi bianco, appena caldo: mescolato con il cielo produce un
azzurro sempre più chiaro verso il sole, come succede nel cielo vero.

**Bordo del disco troppo netto.** Nella prima versione l'opacità era una potenza del coseno
(`pow(N·V, esponente)`). Con un esponente basso il disco restava pieno, ma il bordo, visto da
lontano, appariva netto. Con `smoothstep` e un solo parametro di morbidezza controllo
direttamente quanta parte del raggio è sfumata, e lo stesso parametro descrive sia il disco sia
l'alone.

### Sottotappa 3/2 – Il sole illumina la scena

#### Cosa aggiunge

- L'**illuminazione di Phong** (luce ambiente + diffusa + speculare), calcolata per ogni pixel.
- Uno **shader generico** (`lit.vert` / `lit.frag`, classe `LitProgram` in `lit.hh`) che useranno
  tutti gli oggetti opachi delle tappe successive. L'aspetto di ogni oggetto è descritto da un
  **materiale**: colore oppure texture, intensità e ampiezza del riflesso.
- Il **sole come sorgente di luce**: la classe `Sun` fornisce, oltre alla sfera nel cielo, la
  luce direzionale della scena.
- Il prato ora è disegnato con lo shader generico e illuminato dal sole.

#### Che tipo di luce è il sole

Nel Lab07 la luce era **puntiforme**: aveva una posizione, e la direzione dei raggi cambiava da
un punto all'altro della scena. Ho valutato se tenerla, mettendo la sorgente nel punto in cui si
vede il sole, ma non sarebbe stato corretto: il sole è così lontano (150 milioni di km) che,
sulla scala di un plastico, i suoi raggi arrivano **paralleli**. Ho quindi modellato il sole
come una **luce direzionale**, descritta solo da una direzione e da un colore, senza posizione.

Come direzione della luce uso esattamente la direzione in cui disegno il sole nel cielo
(sottotappa 3/1): così la luce arriva sempre da dove si vede il sole.

Questo spiega anche le due scelte sugli angoli:

- **elevazione 35°**: con il sole basso il prato sarebbe scuro, perché la luce diretta che
  riceve è proporzionale a sin(elevazione); con il sole a picco, invece, tutte le facce verticali
  degli oggetti riceverebbero la stessa luce (nessuna) e sembrerebbero piatte;
- **azimut 60°**: mette il sole alle spalle e a destra della camera iniziale, così dalla vista di
  partenza gli oggetti mostrano sia facce illuminate sia facce in ombra.

#### Il modello di illuminazione

Uso il modello di Phong dello shader `shader_phong` del Lab07, da cui parte tutto il progetto.
Per ogni pixel:

```
colore = ambiente + diffusa + speculare

ambiente  = colore_base · luce_ambiente
diffusa   = colore_base · max(N·L, 0) · luce_sole
speculare = coeff_speculare · max(R·V, 0)^lucentezza · luce_sole
```

- **N** è la normale alla superficie, **L** la direzione verso il sole, **V** la direzione verso
  l'osservatore, **R** il raggio di luce riflesso rispetto alla normale.
- La **componente diffusa** segue la legge di Lambert: una superficie riceve tanta più luce
  quanto più è rivolta verso il sole. Le facce rivolte dall'altra parte hanno N·L negativo, che
  porto a zero: non ricevono luce diretta.
- La **componente ambiente** approssima la luce diffusa dal cielo, che arriva anche nelle zone
  in ombra; senza di essa le facce in ombra sarebbero nere. Le ho dato un colore leggermente
  azzurro, come il cielo, mentre la luce diretta del sole è leggermente calda.
- La **componente speculare** è il riflesso del sole. La calcolo **solo sulle facce
  illuminate**: altrimenti, per certe posizioni della camera, comparirebbe un riflesso anche sul
  lato in ombra, che fisicamente non può esistere.
- Il **colore di base** viene dalla texture se il materiale ne ha una (il prato), altrimenti da
  un colore fisso.

Per il prato ho scelto un riflesso quasi nullo (coefficiente 0,05, lucentezza 8): l'erba è un
materiale opaco e non deve luccicare.

**Phong o Blinn-Phong.** Nelle slide di teoria (06) il termine speculare è scritto nella variante
di Blinn-Phong: al posto del raggio riflesso R si usa il vettore H = (L + V)/|L + V|, a metà tra
la luce e l'osservatore, e si calcola max(N·H, 0)^lucentezza. Ho tenuto il Phong classico del
laboratorio perché il progetto parte dal Lab07 e il risultato, per questa scena, è equivalente. Le
differenze esistono: a parità di esponente il riflesso di Blinn-Phong è più largo (per ottenere lo
stesso aspetto serve un esponente circa quattro volte più alto); ad angoli radenti, quando l'angolo
tra R e V supera 90°, Phong taglia il riflesso di netto mentre Blinn-Phong lo fa sfumare; con una
luce direzionale, infine, H costa meno da calcolare di `reflect`. Con il prato quasi opaco nessuna
di queste differenze si vede; se nelle tappe successive un materiale lucido (i binari) mostrasse
il taglio netto, basterebbe un nuovo fragment shader che cambia la sola riga del termine
speculare.

#### Le scelte tecniche

**Illuminazione per pixel, non per vertice.** Nel Lab06 abbiamo visto due possibilità:
calcolare la luce nei vertici e interpolare il colore (Gouraud), oppure interpolare le normali e
calcolare la luce in ogni pixel (Phong). Il mio terreno è formato da triangoli enormi, con un
vertice nel centro e gli altri due sul bordo, a 300 m: con Gouraud la luce sarebbe calcolata solo
in quei punti, e un riflesso che cade in mezzo a un triangolo andrebbe perso. Per questo calcolo la luce nel fragment
shader. Le normali interpolate tra i vertici si accorciano, quindi le rinormalizzo prima di
usarle.

**Tutti i calcoli nello spazio del mondo.** La direzione del sole e la posizione della camera
sono espresse in coordinate del mondo. Il vertex shader porta nello stesso spazio anche la
posizione e la normale di ogni vertice, così i prodotti scalari confrontano vettori dello stesso
sistema di riferimento. Per il termine speculare serve la posizione della camera
(`Camera::eye()`, già introdotta nella 3/1 per il sole).

**La matrice delle normali.** Le posizioni si trasformano con la matrice di modello, ma le
normali no: se un oggetto è scalato in modo diverso lungo gli assi (per esempio schiacciato in
altezza), la normale trasformata con la stessa matrice non sarebbe più perpendicolare alla
superficie. La trasformazione corretta è la **trasposta dell'inversa** della parte 3×3 della
matrice di modello. La calcolo sulla CPU una volta per oggetto e la passo allo shader
(`tr_inv_model`, come nel Lab07), invece di ricalcolarla per ogni vertice nello shader. Per il
terreno, che ha come matrice di modello l'identità, non cambia nulla; servirà con gli oggetti
delle tappe successive.

**Uno shader per tutti, con i materiali.** Avevo due possibilità: uno shader per ogni tipo di
oggetto (prato, binari, treno, case…) oppure uno solo, generico. Ho scelto il secondo: con uno
shader per oggetto avrei ripetuto lo stesso calcolo della luce in molti file, e ogni correzione
andrebbe fatta ovunque. Il programma `LitProgram` riceve a ogni frame una volta sola i dati
comuni (camera e luce); poi, per ogni oggetto, solo la matrice di modello e il materiale. Nelle
tappe successive binari, treno e case useranno lo stesso shader cambiando solo il materiale.

#### Problemi riscontrati e soluzioni

**Il terreno piatto non mostra la luce.** Con una luce direzionale ogni punto del terreno ha la
stessa normale e la stessa direzione della luce: N·L è costante e il prato risulta illuminato in
modo uniforme. Confrontando con la 3/1 si vede che la luce c'è (il prato cambia leggermente tono
e luminosità), ma non si apprezzano né le ombreggiature né il riflesso. Per verificare davvero
che l'illuminazione sia corretta servono oggetti con facce orientate in modo diverso: è lo scopo
della sottotappa 3/3.

### Sottotappa 3/3 – Oggetti di prova

![Sottotappa 3/3](docs/img/tappa03_3.png)

#### Cosa aggiunge

- Un **generatore di cubi** (`make_box` in `mesh.hh`).
- Due **solidi di prova** appoggiati sul prato, davanti alla camera iniziale: un cubo di 3 m
  ruotato di 30° e una sfera di raggio 1,5 m. Sono disegnati con lo shader generico della 3/2,
  ognuno con il suo materiale.

Sono oggetti **temporanei**: servono solo a verificare l'illuminazione e li toglierò quando la
scena avrà oggetti veri (binari e treno).

#### Perché proprio un cubo e una sfera

Ho scelto i due solidi perché mostrano aspetti diversi della luce:

- il **cubo** ha facce piane, ognuna con una sola normale: ogni faccia ha un colore uniforme, e
  facce diverse ricevono quantità di luce diverse. L'ho ruotato di 30° attorno all'asse verticale
  così le due facce laterali visibili ricevono la luce con angoli diversi, e una resta in ombra
  (solo luce ambiente). Con il cubo allineato agli assi due facce sarebbero state illuminate in
  modo troppo simile;
- la **sfera** ha la normale che cambia con continuità: mostra la sfumatura dalla parte
  illuminata a quella in ombra e il riflesso speculare, che si sposta muovendo la camera.

I materiali sono scelti per confrontare riflessi diversi:

| | Colore base | Speculare | Lucentezza | Effetto |
|---|---|---|---|---|
| Prato | texture | 0,05 | 8 | quasi opaco: l'erba non luccica |
| Cubo | rosso mattone | 0,2 | 16 | riflesso ampio e debole |
| Sfera | blu | 0,6 | 64 | riflesso piccolo e netto, superficie lucida |

Con un esponente di lucentezza alto la funzione `pow` cala molto in fretta appena R e V si
allontanano: il riflesso diventa una piccola macchia, come su una superficie liscia.

#### Come ho costruito il cubo

Il cubo ha **24 vertici, non 8**. In uno spigolo si incontrano tre facce con normali diverse, e
ogni vertice può avere una sola normale: ogni faccia ha quindi i suoi quattro vertici. Se avessi
condiviso i vertici tra le facce, la normale di ogni vertice sarebbe stata una media delle tre, e
la luce sarebbe stata sfumata sugli spigoli come su una superficie arrotondata.

Invece di scrivere a mano i 24 vertici, le facce sono generate da un ciclo: per ogni faccia
indico la normale **n** e un asse **u** sul piano della faccia, e ricavo il secondo asse come
**v = n × u**. Così i vertici, presi nell'ordine (−u−v), (+u−v), (+u+v), (−u+v), sono sempre in
senso antiorario visti da fuori, come richiede il back-face culling, senza dover controllare ogni
faccia a mano.

#### Cosa ho verificato

Dalla vista iniziale, con il sole alle spalle e a destra della camera:

- la faccia del cubo rivolta verso la camera e quella superiore sono illuminate, con intensità
  diverse perché formano angoli diversi con la direzione del sole;
- la faccia sinistra del cubo è in ombra: riceve solo la luce ambiente, ma non è nera;
- la sfera passa con continuità dalla parte illuminata a quella in ombra e mostra un piccolo
  riflesso bianco;
- muovendo la camera il riflesso sulla sfera si sposta, mentre la parte illuminata resta ferma:
  la componente diffusa dipende solo dalla luce, quella speculare anche dall'osservatore.

#### Limiti consapevoli

- **Nessuna ombra proiettata.** Gli oggetti hanno un lato in ombra ma non proiettano ombra sul
  terreno. Le ombre proiettate richiedono tecniche come lo *shadow mapping* (una seconda passata
  di disegno dal punto di vista della luce), che vanno oltre il programma del corso.
- **Il cielo è un colore uniforme**, non una sfumatura verso l'orizzonte.

---

## 6. Tappa 04 – Il tracciato

L'obiettivo della tappa è il **tracciato** su cui correrà il treno: una curva chiusa a forma di
fagiolo, prima come semplice linea guida e poi come elemento fisico della scena.

| Sottotappa | Contenuto |
|---|---|
| 4/1 | la curva a fagiolo, disegnata come linea guida sul prato con i suoi punti di controllo |
| 4/2 | la massicciata: una striscia di ghiaia che segue la curva |

Rotaie e traversine arriveranno nella Tappa 05.

### Sottotappa 4/1 – La curva

![Sottotappa 4/1](docs/img/tappa04_1.png)

#### Cosa aggiunge

- La classe **`Track`** (`track.hh`): la curva chiusa del tracciato, interrogabile per
  lunghezza d'arco (posizione e direzione dopo *s* metri percorsi).
- La **linea guida** gialla del tracciato, appena sopra il prato, e una **sfera arancione** su
  ogni punto di controllo.
- Lo shader **`flat`** (`flat.hh`, `flat.vert` / `flat.frag`), a tinta unita, per gli elementi di
  aiuto come la linea.
- `GPUMesh` ora può disegnare anche linee, non solo triangoli.
- La camera parte più in alto e più indietro, guardando verso il basso, così all'avvio si vede
  tutto il tracciato.
- Ho tolto il cubo e la sfera della 3/3: avevano solo il compito di verificare la luce.

I comandi non cambiano.

#### Importare un modello o generare la curva nel codice?

Per realizzare il tracciato avevo due strade:

- **importare un modello 3D** già fatto (per esempio un file `.obj` o `.off`);
- **generare il tracciato nel codice** a partire da una curva matematica.

Ho scelto la seconda. Il motivo principale è che al treno, dalla Tappa 07, servirà comunque
una descrizione matematica del percorso: dove si trova dopo *s* metri e in che direzione è
rivolto. Con un modello importato avrei avuto solo dei triangoli, e la curva avrei dovuto
ricavarla a parte: lavoro doppio, con il rischio che treno e binari non coincidano. In più il
caricatore del Lab07 legge solo file `.off` senza coordinate texture, e avrei dovuto trovare un
modello con licenza libera della forma giusta. Generando tutto da un'unica curva, invece, la
linea di questa sottotappa, la massicciata, i binari e il movimento del treno useranno tutti la
stessa geometria.

#### Che curva ho usato

Volevo una curva chiusa e liscia, che potessi controllare scegliendo pochi punti. Ho valutato
tre tipi di curve viste a lezione:

- le **curve di Bézier** passano solo per il primo e l'ultimo punto: per gli altri bisogna
  scegliere a mano delle "maniglie", e per avere una curva liscia le maniglie vicine vanno
  allineate;
- le **B-spline** sono molto lisce, ma non passano per i punti di controllo: è più difficile
  prevedere dove andrà il tracciato;
- le **spline di Catmull-Rom** passano esattamente per ogni punto di controllo e sono lisce
  (tangente continua) senza dover scegliere maniglie: la tangente in un punto è data dai due
  punti vicini.

Ho scelto **Catmull-Rom**. Tra due punti consecutivi P1 e P2 la curva è un polinomio di terzo
grado che dipende anche dai punti precedente (P0) e successivo (P3):

```
P(t) = ½ [ 2·P1 + (P2 − P0)·t + (2·P0 − 5·P1 + 4·P2 − P3)·t² + (−P0 + 3·P1 − 3·P2 + P3)·t³ ],   t ∈ [0, 1]
```

Per renderla **chiusa** gli indici dei punti "girano": dopo l'ultimo punto viene il primo
(indice modulo il numero di punti). La direzione di marcia è la derivata rispetto a *t*,
normalizzata.

#### Lunghezza d'arco

Il parametro *t* della spline non corrisponde ai metri percorsi: i segmenti tra i punti hanno
lunghezze diverse, e anche dentro un segmento, a passi uguali di *t*, la curva avanza di
distanze diverse. Se facessi avanzare il treno di un passo fisso di *t* a ogni frame, andrebbe
più veloce in certi tratti e più piano in altri.

Per questo interrogo la curva con la **lunghezza d'arco** *s*, cioè i metri percorsi
dall'inizio del tracciato. All'avvio costruisco una tabella: percorro la curva a piccoli passi
(200 per segmento, circa 6 cm l'uno), sommo le lunghezze dei segmentini e memorizzo per ogni
passo la coppia (parametro, metri percorsi). Quando mi serve il punto a *s* metri cerco nella
tabella i due campioni vicini con una ricerca binaria e interpolo linearmente tra loro. Poiché
il tracciato è chiuso, *s* viene riportato nell'intervallo [0, lunghezza) con il modulo: si può
continuare a girare all'infinito, anche all'indietro.

La stessa funzione mi serve già ora: la linea guida è fatta di punti presi **ogni 0,5 m di
lunghezza d'arco**, quindi è ugualmente fitta in tutti i tratti.

#### Disegnare la linea

- Uso la primitiva **`GL_LINE_STRIP`**, che unisce i punti in ordine, e per chiudere il giro
  ripeto il primo punto in fondo agli indici (più sotto spiego perché non `GL_LINE_LOOP`). Per
  questo ho aggiunto a `GPUMesh` il tipo di primitiva come parametro (i triangoli restano il
  valore predefinito).
- La linea è spessa un solo pixel. Avrei potuto ingrandirla con `glLineWidth`, ma nel profilo
  *core* di OpenGL le linee più spesse di 1 pixel non sono garantite, e su macOS non sono
  supportate affatto: ho preferito un colore molto visibile sul verde (giallo).
- La linea è **sollevata di 10 cm** sopra il prato. Se stesse esattamente a quota zero, linea e
  terreno avrebbero la stessa profondità e i loro pixel si alternerebbero in modo instabile
  (*z-fighting*).
- Una linea non ha una superficie, quindi non ha una normale con cui calcolare la luce: la
  disegno con un nuovo shader **a tinta unita** (`flat`), senza illuminazione. Le sfere sui punti
  di controllo, invece, sono oggetti solidi e usano lo shader con la luce della Tappa 03.

#### Problemi riscontrati e soluzioni

**Curve troppo strette.** La prima versione della forma l'avevo disegnata a mano con 11 punti,
con un solo punto al centro della rientranza. Prima di proseguire ho scritto un piccolo
programma di prova (non incluso nelle tappe) che percorre la curva e misura il **raggio di
curvatura** in ogni punto, cioè il raggio del cerchio che approssima la curva lì. Il risultato:
nella rientranza il raggio scendeva a **7,4 m**. Per un treno con carrozze lunghe una decina di
metri è una curva impossibile.

Spostando i punti a mano il problema si spostava da un'altra parte: allargando la rientranza
diventavano troppo strette le estremità del fagiolo. Il motivo è che Catmull-Rom, con punti a
distanze molto diverse tra loro, crea delle "pieghe" dove i punti sono fitti o radi.

Ho quindi cambiato metodo:

1. ho descritto la forma con una curva geometrica di cui conosco la curvatura: un'**ellisse**
   di semiassi 62 m e 40 m (alle estremità il raggio è 40²/62 ≈ 26 m), con una **rientranza
   dolce** sul lato nord ottenuta sottraendo una "campana" (gaussiana) larga una sessantina di
   metri;
2. ho preso su questa forma **26 punti a distanze uguali**;
3. ho usato questi punti come punti di controllo della spline.

Ho anche scoperto che arrotondare le coordinate dei punti al metro intero creava di nuovo
piccole pieghe: le ho tenute con un decimale.

C'è un compromesso tra rientranza e curvatura: una rientranza più profonda rende più "a
fagiolo" la forma ma stringe le curve ai suoi lati. In questa prima versione avevo scelto una
rientranza di circa 6,5 m, con un raggio minimo di 20,3 m e un tracciato lungo 319,4 m.

**Un segmento giallo di troppo.** All'inizio disegnavo la linea con `GL_LINE_LOOP`, che chiude
da sola l'ultimo punto con il primo. Dopo la revisione del tracciato (vedi sotto), con la linea
passata da circa 640 a circa 1600 punti, è comparso un segmento giallo dritto che partiva da
metà della curva est, proprio dal primo punto della linea, e finiva su un punto del rettilineo.
Ho verificato con il programma di prova che i punti erano corretti, senza salti tra un punto e
il successivo: il difetto stava quindi nel disegno. Sviluppo sotto WSL, dove OpenGL viene
tradotto in DirectX, che non ha una primitiva "loop" e la simula; con molti vertici la
simulazione chiude in modo sbagliato un pezzo della linea. Ho sostituito il loop con una
`GL_LINE_STRIP` in cui il primo punto è ripetuto in fondo: il disegno è identico, ma la chiusura
la faccio io e non dipende più dal driver.

**La revisione: un tracciato più lungo, curve più ampie e un rettilineo per la stazione.**
Arrivato ai binari (Tappa 05) ho rivisto la forma, insieme al terreno (vedi la Tappa 01): il
tracciato sembrava compresso, le curve erano strette e mancava un tratto **dritto** dove fermare
il treno in stazione (Tappa 11). Ho riprogettato la forma con lo stesso metodo (una curva di cui
conosco la curvatura, poi punti a distanze uguali), ma disegnandola come una linea ferroviaria
vera:

1. due **rettilinei** di 200 m, a sud e a nord;
2. alle estremità, **curve di raggio 50 m**;
3. tra rettilineo e curva, **curve di raccordo** (clotoidi) lunghe 40 m, in cui la curvatura
   cresce gradualmente da zero;
4. sul rettilineo nord, una rientranza dolce di 16 m, larga 200 m, che mantiene la forma a
   fagiolo.

Il raccordo non è un vezzo. In una prima prova, con semicerchi attaccati direttamente ai
rettilinei, il raggio della spline scendeva proprio nel punto di attacco a un valore più
piccolo di quello delle curve stesse: dove la curvatura salta da zero a 1/R, Catmull-Rom non
riesce a seguirla e "strozza" la curva; con la curvatura che cresce gradualmente il problema
sparisce. È lo stesso motivo per cui le ferrovie vere usano le clotoidi: un treno che entrasse
in curva di colpo subirebbe uno strappo laterale. Per la stessa ragione la rientranza non è una
semplice "campana" a coseno, che ai bordi ha un salto di curvatura, ma il quadrato di una
campana, che si raccorda al rettilineo con curvatura nulla.

Ho preso 100 punti a distanze uguali (circa 8 m): con meno punti la spline segue peggio le
curve. Le coordinate hanno due decimali, perché arrotondate al decimetro creavano di nuovo
piccole pieghe. Del rettilineo sud quasi 200 m sono perfettamente dritti: c'è posto per una
banchina lunga quanto il treno, e anche di più.

Con il tracciato così grande ho spostato più indietro e più in alto anche la posizione iniziale
della camera, (0, 80, 260) con lo sguardo inclinato di 17° verso il basso, così all'avvio il
grandangolo inquadra tutto il percorso.

Il programma di prova verifica anche che:

| Verifica | Prima versione | Versione rivista |
|---|---|---|
| lunghezza totale del tracciato | 319,4 m | 798,0 m |
| raggio di curvatura minimo | 20,3 m | circa 43 m |
| rettilineo (lato sud) | nessuno | quasi 200 m |
| ingombro massimo | 62 m dal centro | 170 m dal centro (il prato arriva a 300 m) |
| distanza tra punti presi ogni 0,25 m di lunghezza d'arco | tra 0,2500 e 0,2501 m | tra 0,2498 e 0,2502 m |
| distanza tra l'inizio e la fine del giro | 0 m (la curva è chiusa) | 0 m |

La tabella della lunghezza d'arco è quindi abbastanza precisa: punti presi a passi uguali di
*s* sono davvero equidistanti.

### Sottotappa 4/2 – La massicciata

![Sottotappa 4/2](docs/img/tappa04_2.png)

#### Cosa aggiunge

- La **massicciata**: il letto di pietrisco su cui, nella Tappa 05, poggeranno traversine e
  rotaie. È un solido a sezione trapezoidale che segue tutta la curva (`make_ballast` in
  `track.hh`).
- La texture **Rocks 006** di ambientCG (licenza CC0, vedi la sezione 14).
- Le **guide del tracciato**: la linea gialla e le sfere sui punti di controllo della 4/1 ora
  sono nascoste all'avvio e si mostrano o nascondono con il tasto `G`.

#### Il ragionamento

Nella 4/1 il tracciato era solo una linea matematica. Per farlo diventare un oggetto della
scena ho seguito l'ordine in cui si costruisce una ferrovia vera: prima il **rilevato di
pietrisco** (la massicciata), poi traversine e rotaie appoggiate sopra. Le misure sono
ispirate a quelle reali di un binario singolo:

| | Misura |
|---|---|
| larghezza in cima | 3,4 m (le traversine, lunghe circa 2,6 m, ci staranno sopra con un po' di margine) |
| larghezza alla base | 4,8 m |
| altezza sopra il prato | 0,35 m |

Per realizzarla ho valutato tre strade:

1. **una striscia piatta appoggiata sul prato**, con la texture della ghiaia: la più semplice,
   ma senza spessore; da vicino sembrerebbe "dipinta" sul prato, e la striscia avrebbe la
   stessa profondità del terreno (*z-fighting*);
2. **"dipingere" la ghiaia direttamente nella texture del prato**, mescolando le due texture
   vicino alla curva: stesso problema, nessun volume;
3. **un solido estruso lungo la curva**: una sezione trasversale a trapezio viene fatta
   scorrere lungo il tracciato.

Ho scelto la terza. Il solido ha un volume vero: le due scarpate sono inclinate in modo
diverso rispetto al sole e quindi ricevono luce diversa (sfruttando l'illuminazione della
Tappa 03), e la massicciata si vede in rilievo anche di profilo. In più lo stesso procedimento,
"una sezione fatta scorrere lungo la curva", mi servirà di nuovo nella Tappa 05 per le rotaie,
che sono anch'esse un profilo estruso.

#### Come ho costruito il solido

**Il sistema di riferimento locale.** In ogni punto della curva mi servono tre direzioni:

- la **tangente** *t*, cioè la direzione di marcia (dalla classe `Track` della 4/1);
- l'**alto**, sempre (0, 1, 0) perché il plastico è piatto;
- la **destra**, orizzontale e perpendicolare alla marcia: è la tangente ruotata di 90° sul piano
  del terreno, `destra = (−t.z, 0, t.x)`.

Un punto della sezione con spostamento laterale *x* e quota *y* finisce nel mondo in
`punto_della_curva + x · destra + y · alto`.

**Le sezioni.** Prendo una sezione ogni 0,5 m di lunghezza d'arco (circa 640 sezioni) e unisco
ogni sezione con la successiva con due triangoli per faccia. Grazie alla lunghezza d'arco le
sezioni sono equidistanti in tutti i tratti, anche nelle curve.

**Tre facce, ognuna con le sue normali.** La sezione ha tre lati visibili: scarpata sinistra,
cima, scarpata destra (il fondo è sotto il prato e non serve). Come per il cubo della 3/3, ogni
faccia ha i suoi vertici: lungo uno spigolo tra cima e scarpata la normale cambia di colpo, e un
vertice condiviso avrebbe una normale "media" che arrotonderebbe lo spigolo. La normale di una
faccia, nel piano della sezione, è il lato della sezione ruotato di 90° verso l'esterno; poi la
porto nel mondo con la stessa combinazione di *destra* e *alto*.

**Il verso dei triangoli.** Per il back-face culling i triangoli devono essere antiorari visti
da fuori. Ho verificato il verso con il prodotto vettoriale: per i vertici A e B di un lato della
sezione e le sezioni consecutive *k* e *k+1*, il triangolo (A<sub>k</sub>, B<sub>k</sub>,
B<sub>k+1</sub>) ha normale proporzionale a (B − A) × *t*. Per la cima, (B − A) punta a destra, e
destra × tangente dà proprio l'alto; per le scarpate dà la direzione obliqua verso l'esterno.
Quindi l'ordine scelto è corretto per tutte le facce, in qualunque punto della curva.

**La base sotto il prato.** La base della massicciata parte 5 cm sotto il prato invece che
esattamente a quota zero: così non resta nessuna fessura tra massicciata e terreno, e lungo il
bordo non si crea *z-fighting* tra le due superfici.

#### La texture

**La scelta.** Ho confrontato tre texture CC0 di ambientCG:

| Texture | Aspetto | Scelta |
|---|---|---|
| Gravel 040 | grana molto fine e scura | no: da lontano sembra asfalto |
| Gravel 022 | ciottoli arrotondati di fiume | no: la massicciata è fatta di pietre spigolose |
| **Rocks 006** | pietrisco spigoloso grigio e marrone | **sì**: è il materiale tipico della massicciata |

**Le coordinate texture.**

- *Attraverso* la sezione, la coordinata u è la distanza percorsa lungo il contorno della
  sezione (scarpata, cima, scarpata): così la texture continua senza salti da una faccia
  all'altra.
- *Lungo* il tracciato, la coordinata v è la lunghezza d'arco divisa per il lato di una copia
  della texture (circa 1,5 m, così ogni pietra misura pochi centimetri).

**Il punto di chiusura.** Nel punto in cui il tracciato si chiude, la coordinata v passerebbe
dal valore finale (lunghezza / 1,5) a 0: se quel valore non è un numero intero di copie, la
texture fa un salto visibile. Per evitarlo ritocco il lato della texture in modo che nel giro ci
stia un numero intero di copie. Con il tracciato attuale il caso è fortunato: 798,0 m / 1,5 ≈
531,99, quindi 532 copie da circa 1,49997 m, un ritocco di pochi centesimi di millimetro; ma con
una lunghezza qualunque lo scarto può arrivare a mezza copia, e il calcolo resta necessario.
Inoltre l'ultima sezione è un **duplicato della prima** con v = 532 invece di 0: ha la stessa posizione, ma permette
all'ultimo tratto di avere coordinate texture crescenti come tutti gli altri.

**Un limite consapevole.** La coordinata v è misurata sull'asse del tracciato. Nelle curve il
bordo interno è più corto dell'asse e quello esterno più lungo: nella curva più stretta (raggio
circa 43 m) il bordo interno, a 2,4 m dall'asse, è più corto di circa il 6 %, quindi lì le pietre
risultano un po' "schiacciate" e sul bordo esterno un po' "allungate". Su un pietrisco
irregolare la differenza non si nota, e ho preferito non complicare il calcolo.

#### Le guide del tracciato

Con la massicciata la linea guida e le sfere della 4/1 non servono più per vedere il tracciato,
ma restano utili per verificare la geometria: nella Tappa 05 mi permetteranno di controllare che
le rotaie siano centrate sulla curva. Invece di cancellarle le ho rese **guide** che si mostrano
e nascondono con il tasto `G` (nascoste all'avvio). Ho dovuto alzare la linea guida sopra la cima
della massicciata (35 cm + 5 cm): alla quota della 4/1 sarebbe finita dentro il solido e non si
sarebbe più vista. Per lo stesso motivo le sfere ora sono appoggiate sulla massicciata.

#### Problemi riscontrati e soluzioni

**Un commento che "mangiava" la riga successiva.** Nel codice ho disegnato la sezione della
massicciata con un piccolo schema in caratteri. Il compilatore ha segnalato un avviso
(`multi-line comment`): una riga dello schema terminava con il carattere `\`, che in C++ unisce
la riga alla successiva, quindi anche la riga dopo diventava parte del commento. In questo caso
la riga successiva era anch'essa un commento e non c'erano effetti, ma avrebbe potuto
"nascondere" una riga di codice. Ho ridisegnato lo schema in modo che nessuna riga finisca con
`\`.

---

## 7. Tappa 05 – I binari

![Tappa 05](docs/img/tappa05.png)

L'obiettivo della tappa è completare il binario sopra la massicciata della Tappa 04: le
**traversine** di legno e le due **rotaie** d'acciaio. Ho cercato di farlo con poco codice
nuovo, riusando il più possibile quello che avevo già, senza perdere efficienza nel disegno.

### Cosa aggiunge

- **1330 traversine** di legno, una ogni 60 cm, perpendicolari alla direzione di marcia, con la
  texture **Wood 062** di ambientCG (licenza CC0, vedi la sezione 14).
- **Due rotaie** con un profilo a doppio T semplificato, a scartamento normale (1,435 m).
- Un nuovo file, `railway.hh`, con le misure del binario e la costruzione di massicciata,
  traversine e rotaie.
- `make_ballast` della Tappa 04 diventa `make_sweep`, una funzione di estrusione generica
  (in `track.hh`); `make_box` della Tappa 03 diventa `append_box` (in `mesh.hh`).

### Le misure

Come per la massicciata, ho usato misure reali, così il binario resta in proporzione con la
massicciata già costruita e con il treno che arriverà:

| Elemento | Misura | Quota dal prato |
|---|---|---|
| traversina | 2,6 m × 24 cm × 20 cm, affondata 5 cm nel pietrisco | da 0,30 a 0,50 m |
| rotaia | alta 15 cm, fungo largo 7 cm, piede largo 15 cm | da 0,50 a 0,65 m |
| scartamento | 1,435 m tra i bordi interni dei funghi | |

Le misure stanno in una struttura (`RailwayProfile`) e le quote dipendenti sono calcolate da
quelle: se cambio l'altezza della massicciata, traversine e rotaie la seguono.

### Le rotaie: di nuovo un estruso

Una rotaia è una barra con una sezione costante che segue la curva: la stessa situazione della
massicciata. Ho valutato tre strade:

1. **tanti spezzoni dritti**, un parallelepipedo per ogni tratto: nelle curve gli spezzoni
   lasciano piccole fessure all'esterno e si sovrappongono all'interno;
2. **un modello di rotaia ripetuto**: stesso problema, perché un pezzo rigido non si piega
   lungo la curva;
3. **un estruso**, come la massicciata: la sezione viene fatta scorrere lungo la curva, e
   sezioni consecutive sono unite da triangoli, senza fessure.

Ho scelto la terza. La funzione `make_ballast` della 4/2 conosceva solo il trapezio; l'ho
generalizzata in `make_sweep`, che riceve **la sezione come elenco di punti** (spostamento
laterale, quota), e ogni lato diventa una faccia con la normale ruotata di 90° come nella 4/2.
Massicciata e rotaie usano così la stessa funzione: per le rotaie il codice nuovo è solo la
sezione.

**Il profilo.** Tra una barra rettangolare (4 facce) e un **doppio T semplificato** (piede,
anima e fungo, 12 facce) ho scelto il secondo: il costo in più è trascurabile e con la camera
sul treno (Tappa 10) le rotaie si vedranno da vicino, dove una barra sembrerebbe una spranga.
Il profilo è simmetrico: descrivo la metà sinistra (6 punti) e ottengo la destra specchiandola.

**Una sezione chiusa.** La massicciata non ha bisogno della faccia inferiore, perché poggia sul
prato. La rotaia, invece, tra una traversina e l'altra resta sollevata: se la camera scende
molto in basso, senza faccia inferiore si vedrebbe l'interno della rotaia, che il back-face
culling rende trasparente. Per chiudere la sezione basta ripetere il primo punto in fondo
all'elenco: l'ultimo lato diventa la faccia inferiore, con la normale verso il basso.

**Dove sta ogni rotaia.** Lo scartamento si misura tra i **bordi interni** dei funghi, quindi
l'asse di ogni rotaia sta a mezzo scartamento più mezzo fungo dall'asse del binario
(0,7175 + 0,035 m). Le due rotaie sono la stessa sezione spostata a sinistra e a destra lungo il
vettore "destra", quindi restano parallele anche in curva. Prendo una sezione ogni 25 cm invece
di 50: sul fungo lucido, nelle curve strette, facce più lunghe mostrerebbero gli spigoli.

### Le traversine: una sola mesh

Le traversine sono 1330 parallelepipedi uguali, ognuno con la sua posizione e il suo
orientamento. Ho valutato tre modi per disegnarle:

| Modo | Chiamate di disegno per frame | Codice |
|---|---|---|
| un parallelepipedo disegnato 1330 volte, ognuno con la sua matrice di modello | 1330 | il minimo |
| **tutte le traversine in un'unica mesh, calcolata all'avvio** | **1** | poco di più |
| *instancing* (`glDrawElementsInstanced`) | 1 | un vertex shader nuovo e un buffer per le matrici |

Le traversine non si muovono mai, quindi ricalcolarne la posizione a ogni frame non serve: ho
scelto la seconda strada. All'avvio calcolo i vertici di tutte le traversine già nelle
coordinate del mondo e li metto in un'unica mesh, che si disegna con una sola chiamata.
L'*instancing* costerebbe uguale nel disegno, ma con più codice e uno shader nuovo.

**La matrice di ogni traversina.** In ogni punto del tracciato ho già il sistema di
riferimento locale della 4/2: sinistra, alto e direzione di marcia. Messi come colonne di una
matrice (nella prima versione la prima colonna era la *destra*: la matrice risultava una
riflessione invece di una rotazione, e le traversine erano disegnate "rovesciate"; corretto
durante la Tappa 07, dove racconto il problema), con il centro della traversina come ultima colonna, danno una **rotazione seguita da
una traslazione** che porta il parallelepipedo al suo posto. È la costruzione di una rotazione
a partire dagli assi vista a lezione. Siccome la matrice non contiene scale, le normali si
trasformano con la sua stessa parte 3×3: per una rotazione l'inversa trasposta (la matrice
delle normali della Tappa 03) coincide con la matrice stessa.

**Riusare il cubo.** Il cubo della 3/3 creava una mesh a sé; l'ho trasformato in `append_box`,
che **aggiunge** i vertici già trasformati di un parallelepipedo a due array esistenti. Le
dimensioni sono un parametro separato dalla matrice, così le coordinate texture sono in metri.

**Un numero intero di traversine.** Come per la texture della massicciata, nel giro deve starci
un numero intero di traversine, altrimenti nel punto di chiusura due traversine sarebbero
troppo vicine. Con 798,0 m di tracciato ne metto 1330, a 59,999 cm l'una dall'altra: anche qui la
lunghezza del tracciato è quasi un multiplo esatto del passo, ma il calcolo resta necessario.

### La texture del legno

Ho confrontato tre texture CC0 di ambientCG:

| Texture | Aspetto | Scelta |
|---|---|---|
| Wood 035 | legno scuro a macchie, sembra verniciato | no |
| Wood 060 | venatura fine, bruno-rossiccio | no: sembra legno da mobile |
| **Wood 062** | venatura fine, grigio-bruno | **sì**: ricorda il legno invecchiato e trattato delle traversine |

La venatura corre lungo la traversina, e una copia della texture è lunga quanto una traversina
(2,6 m). Perché le traversine non sembrino copie identiche, ognuna usa una striscia diversa
dell'immagine, spostata della parte frazionaria di *k* · 0,618 (*k* è il numero della
traversina): con la sezione aurea gli spostamenti si sparpagliano senza ripetersi a breve
distanza.

### I materiali

- **Traversine:** il legno della texture, quasi senza riflesso, come il prato.
- **Rotaie:** un colore uniforme grigio-bruno, da acciaio un po' arrugginito, con un riflesso
  netto (lucentezza 64), che fa risaltare il fungo quando la luce lo colpisce.

### Le guide del tracciato

La linea gialla della 4/2 stava 5 cm sopra la massicciata, quindi ora sarebbe finita dentro le
traversine. L'ho alzata 5 cm sopra le traversine: corre sull'asse del binario, in mezzo alle due
rotaie, e mostra che le rotaie sono centrate sulla curva. Le sfere ora poggiano sulle rotaie.

### Problemi riscontrati e soluzioni

**Lo stesso avviso della Tappa 04.** Nel commento iniziale di `railway.hh` ho disegnato la
sezione del binario con uno schema in caratteri, e una riga della scarpata terminava di nuovo con
`\`. Il compilatore ha segnalato lo stesso avviso (`multi-line comment`) della 4/2; ho aggiunto
una scritta in fondo alla riga, così il carattere `\` non è più l'ultimo.

### Limiti consapevoli

- Le rotaie hanno un solo materiale: in realtà il fungo, lucidato dalle ruote, è più chiaro e
  lucido dei fianchi arrugginiti.
- Mancano le piastre e gli attacchi che fissano le rotaie alle traversine.
- Il pietrisco resta sotto le traversine invece di riempire lo spazio tra l'una e l'altra.

---

## 8. Tappa 06 – Il treno

L'obiettivo della tappa è il **treno**, ancora fermo: dalla Tappa 07 percorrerà il tracciato.
È un'automotrice diesel ispirata all'**ALn 663**, letta da un modello 3D scaricato, ferma a
metà del rettilineo sud, dove andrà la stazione. La camera parte a pochi metri da lei.

<!-- immagine: docs/img/tappa06.png -->

### Cosa aggiunge

- Il modello **`risorse/models/aln663/`**: file `scene.gltf` e `scene.bin`, più le texture.
- La classe **`Model`** (`model.hh`), che legge un file glTF con la libreria **cgltf** e lo
  converte nelle strutture del progetto: `GPUMesh`, `Material` e `Texture`.
- **`track_frame`** in `track.hh`: il sistema di riferimento del binario in un punto, che prima
  era calcolato dentro `make_sleepers`. Ora lo usano sia le traversine sia il treno.
- cgltf in `CMakeLists.txt`, scaricata da CMake come SFML e GLM.

### Modello costruito o scaricato?

L'idea è che, seguendo anche il consiglio dei professori, per evitare di perdere tempo nella costruzione dell'oggetto tramite le primitive ho cercato un modello che mi potesse piacere

Il **grafo della scena** non va perso, perché il glTF ne contiene già uno: ogni nodo ha una
matrice relativa al padre. Nel modello scelto i carrelli, le ruote, le porte e i tergicristalli
sono nodi separati, quindi nella Tappa 07 potrò far girare le ruote e ruotare i carrelli
cambiando solo la matrice del nodo giusto.

### La scelta del modello

Avrei voluto una diesel italiana: la mia prima idea era la **D.445** nella livrea verde e
bianca. Non ho trovato però nessun modello della D.445, né di altre diesel FS, scaricabile
gratuitamente. Allargando la ricerca alle **automotrici** della famiglia ALn 668 ho trovato
*Simple Italian Train 3D model* di pasticcia su Sketchfab, ispirato all'ALn 663 e con la livrea
regionale verde, bianca e blu. Ha tre vantaggi:

| | |
|---|---|
| licenza | CC BY 4.0: si può usare liberamente citando l'autore |
| dimensioni | circa 24 500 triangoli, 45 mesh e 9 materiali, misure reali in metri (lungo 22,6 m) |
| struttura | carrelli, ruote e porte sono nodi separati |

Un'automotrice viaggia da sola: per questo le **carrozze** escono dal piano delle tappe, che
ora ne conta 11 invece di 12.

### Il formato: glTF invece di OBJ

Il professore aveva citato il formato **OBJ** come esempio di formato comune. Ho scelto
**glTF 2.0** perché nel mio caso era più comodo:

| | OBJ + tinyobjloader | **glTF + cgltf** |
|---|---|---|
| disponibilità su Sketchfab | solo se l'autore l'ha caricato; altrimenti serve una conversione (Blender o uno script) | **sempre**, Sketchfab converte ogni modello in glTF |
| pezzi del modello | gruppi senza gerarchia: le ruote non sanno di appartenere a un carrello | **grafo della scena** con matrici relative al padre |
| vertici | indici separati per posizione, normale e uv: vanno riuniti e re-indicizzati | **già indicizzati** come vuole OpenGL (un indice per vertice) |
| materiali | file `.mtl` a parte, modello di Phong | nel file stesso, modello PBR |

L'unico punto a favore dell'OBJ è il modello di Phong dei materiali, lo stesso del progetto. Con
il glTF i materiali vanno convertiti, ma la conversione è di poche righe (vedi sotto). Con l'OBJ
avrei invece dovuto convertire il file prima di usarlo e avrei perso la gerarchia dei pezzi.

cgltf è un parser in **un solo header** con licenza MIT: legge il file e i buffer binari, ma
non carica le immagini e non crea nulla in OpenGL. Tutto il resto lo fa `model.hh`.

### La conversione in `model.hh`

- **Vertici:** nel glTF ogni attributo (posizioni, normali, uv) sta in un *accessor* separato.
  Li riunisco vertice per vertice negli 8 float del progetto, e ogni *primitive* (una mesh
  con un solo materiale) diventa una `GPUMesh`.
- **Coordinate texture:** nel glTF v = 0 è il bordo **superiore** dell'immagine, mentre
  `Texture` ribalta le immagini perché v = 0 sia quello inferiore, come vuole OpenGL. Per questo
  uso 1 − v.
- **Materiali:** il glTF usa il modello PBR (metallicità e ruvidità *r*), il progetto Phong. Il
  colore viene dalla texture *baseColor*. Per il riflesso uso la corrispondenza classica tra
  l'esponente di Phong e la ruvidità, *n* = 2 / *r*⁴ − 2, limitata tra 4 e 256; l'intensità è
  0,5 · (1 − *r*). La carrozzeria (*r* = 0,5) ha *n* = 30, i vetri (*r* = 0,05) *n* = 256.
- **Grafo della scena:** salvo i nodi in un vettore in cui ogni padre viene prima dei figli. Così
  la matrice nel mondo di ogni nodo, cioè quella del padre per quella del nodo, si calcola con un
  solo passaggio.
- **Appoggio sul binario:** nel modello la cabina anteriore guarda verso −z e le ruote stanno a
  quota −1,888 m. La matrice del treno è quindi
  `track_frame · T(0; 1,888; 0) · R_y(180°)`: lo giro verso la direzione di marcia e lo alzo
  finché le ruote toccano la cima delle rotaie. La quota minima la calcola il programma durante
  il caricamento, non è scritta a mano.

Non uso le **normal map** del modello (servirebbe uno shader nuovo con le tangenti) e non le ho
messe nel repository, risparmiando circa 9 MB. Restano solo le texture del colore.

### Problemi riscontrati e soluzioni

**Facce visibili da un solo lato.** Il progetto elimina le facce posteriori (`GL_CULL_FACE`),
mentre tutti i materiali del modello sono *double sided*: alcune parti sottili, come porte e
tergicristalli, sono una sola superficie che deve vedersi da entrambi i lati. Disegno quindi il
treno con l'eliminazione spenta e la riaccendo subito dopo.

**I vetri trasparenti.** I vetri hanno una texture bianca con opacità circa 0,25 in ogni
punto, ma lo shader del progetto restituisce sempre opacità 1, e gli shader già pubblicati non
li modifico. Invece di scrivere un nuovo shader ho usato il **blending** con una costante:
`glBlendFunc(GL_CONSTANT_ALPHA, GL_ONE_MINUS_CONSTANT_ALPHA)` con `glBlendColor` ad alfa 0,25.
Ho tenuto conto di due cose:

- i vetri vanno disegnati **per ultimi**, quando dietro di loro c'è già tutto il resto;
- non scrivono nel depth buffer (`glDepthMask(GL_FALSE)`): così un vetro non nasconde quello
  sul lato opposto del treno.

**Il linker non trovava le funzioni di cgltf.** cgltf è un *single header*: le funzioni sono
compilate solo dove è definita la macro `CGLTF_IMPLEMENTATION`, e alla prima compilazione non
l'avevo definita. Ora la definisco in `model.hh`, che ogni tappa include in un solo file `.cpp`.

---

## 9. Tappa 07 – Il movimento

Il treno **percorre il tracciato** a velocità costante, 10 m/s (36 km/h): un giro dura circa
80 secondi. In curva la cassa poggia sui due carrelli, che ruotano per seguire il binario, e le
ruote girano attorno al loro asse. La guida da parte dell'utente arriva nella Tappa 08.

![Tappa 07: il treno in movimento](docs/img/tappa07.gif)

### Cosa aggiunge

| Elemento | Dove |
|---|---|
| classe `Train`: posizione, velocità, carrelli e ruote | `train.hh` (nuovo) |
| `frame_at`: sistema di riferimento da un punto e una direzione qualsiasi | `track.hh` (`track_frame` ora la usa) |
| `Scene::update`: avanzamento di camera e treno a ogni frame | `scene.hh`, `main.cpp` |

L'obiettivo che mi ero dato era il meccanismo **più semplice ed efficiente** possibile: tutto il
movimento sta in circa 50 righe di codice in `train.hh`, e a ogni frame costa quattro ricerche
binarie nella tabella del tracciato (posizione e tangente sotto ciascuno dei due perni).

### Scelta 1 – Lo stato del treno è un solo numero

La posizione del treno è **s**, i metri percorsi lungo il tracciato dal suo inizio. A ogni frame:

```
s = (s + velocità · dt) mod lunghezza
```

Ho scartato due alternative:

| Alternativa | Problema |
|---|---|
| far avanzare il parametro *u* della spline | la velocità cambierebbe da un tratto all'altro, perché i punti di controllo non sono equidistanti lungo la curva |
| integrare posizione e velocità nello spazio (fisica 3D) | il treno andrebbe tenuto sul binario con vincoli, molto più codice per lo stesso risultato |

Con *s* il treno non può uscire dal binario per costruzione, e la velocità è esattamente quella
voluta in ogni tratto. Il merito è della **tabella della lunghezza d'arco** costruita nella
Tappa 04, che converte *s* nel parametro della spline con una ricerca binaria. Nella Tappa 04
serviva a distribuire uniformemente traversine e texture; qui diventa la base del movimento.

Moltiplicare per **dt**, il tempo trascorso dall'ultimo frame (lo stesso già usato per la
camera), rende la velocità indipendente dal numero di frame al secondo: su un computer lento il
treno si muove a scatti più grandi, ma alla stessa velocità. Il resto della divisione
(`fmod`) tiene *s* sotto la lunghezza del giro: un numero che crescesse senza limite perderebbe
precisione dopo molti giri.

### Scelta 2 – La cassa poggia sui carrelli

Il modo più semplice di orientare il treno sarebbe usare la **tangente** nel punto *s*, come per
le traversine. Per un oggetto lungo 22,6 m però non funziona: in curva il treno resta dritto e
le sue estremità escono dal binario. Ho calcolato lo spostamento dei carrelli, che stanno a
8,3 m dal centro: è la *freccia* d² / (2R), cioè **0,69 m** nelle curve di raggio 50 m e
**0,81 m** dove il raggio scende a 43 m, più di metà dello scartamento.

Ho quindi fatto come nei treni veri: la cassa poggia su due **perni**, uno per carrello, e ogni
perno sta sull'asse del binario.

- I perni sono i punti del tracciato a **s + d** e **s − d**, con *d* = 8,3 m.
- La **cassa** è la corda tra i due perni: centro nel punto medio, direzione da un perno
  all'altro. In curva il centro della cassa sta quindi un po' all'interno, come si vede nei
  treni reali.
- Ogni **carrello** ruota attorno al suo perno fino ad allinearsi con la tangente del binario
  sotto di lui. L'angolo con segno tra la direzione della cassa **c** e la tangente **t** è
  `atan2((c × t)·y, c · t)`: il prodotto vettoriale dà il seno con il verso, quello scalare il
  coseno. Nelle curve di raggio 50 m vale circa 9,6°.

Per costruire la matrice della cassa da un punto e una direzione ho generalizzato `track_frame`
della Tappa 06 in **`frame_at`**: le colonne sono sinistra, alto e direzione, più l'origine.
`track_frame` ora è una riga che la chiama con il punto e la tangente del tracciato.

La distanza *d* non è scritta nel codice: la leggo dalla matrice del nodo del carrello nel
modello. Anche i nodi da muovere li trovo dal **nome** ("bogie…", "wheel…"), quindi il codice
non dipende dalla numerazione interna del file.

### Scelta 3 – Le ruote girano nel grafo della scena

Le ruote sono figlie dei carrelli nel grafo della scena del glTF. Per farle girare basta
moltiplicare la loro matrice originale per una rotazione attorno al loro asse (x):

```
locale_ruota = originale · R_x(−θ)
```

Il carrello porta la ruota con sé quando ruota in curva, e la cassa porta il carrello: è
l'esempio dell'auto e delle ruote delle slide, applicato a un modello scaricato.

L'angolo segue il **rotolamento senza strisciare**: se il treno avanza di Δs, la ruota di
raggio *r* = 0,43 m gira di Δs / *r* radianti. Il segno è negativo perché nel modello il
treno avanza verso −z.

L'angolo **θ** lo accumulo a parte, invece di ricavarlo da *s*. Il motivo è che *s* torna a
zero a ogni giro, mentre 798 m / 0,43 m non è un multiplo di 2π: ricavando θ da *s*, a ogni
giro le ruote farebbero un salto di 2,24 radianti. Anche θ è limitato con `fmod` a un giro.

### Problemi riscontrati e soluzioni

**I carrelli ruotavano nel verso sbagliato.** Alla prima prova, in curva i carrelli ruotavano
ma restavano visibilmente storti rispetto al binario. Il calcolo dell'angolo era giusto; l'errore
era nella matrice del sistema di riferimento, usata dalla Tappa 05. Le sue colonne erano
**destra**, alto e direzione di marcia, ma destra × alto = *indietro*: il determinante valeva
−1, quindi la matrice non era una rotazione ma una **riflessione**. Il treno era disegnato
specchiato, e in uno specchio una rotazione attorno all'asse verticale cambia verso: i carrelli
ruotavano di 9,6° dalla parte opposta.

Ho verificato il difetto con un programma di prova, che ripete la catena di matrici di
`train.hh` senza disegnare e misura gli assi delle ruote lungo tutto il tracciato:

| | Errore di direzione dei carrelli | Scostamento massimo degli assi dal binario |
|---|---|---|
| matrice con la destra (riflessione) | 19,4° | 43,5 cm |
| **matrice con la sinistra** (rotazione) | **0,03°** | **2,5 cm** |

La correzione è una riga: la prima colonna è la **sinistra**, (t.z, 0, −t.x), così sinistra ×
alto = avanti e la terna è destrorsa. È anche la convenzione del glTF: davanti +z, sinistra +x.
Il difetto c'era già prima, solo che non si notava: nella **Tappa 05** le traversine specchiate
avevano i triangoli in senso orario, quindi l'eliminazione delle facce posteriori scartava
quelle esterne e mostrava quelle interne, più scure; nella **Tappa 06** il treno, quasi
simmetrico, era specchiato senza che si vedesse. Ho corretto la riga anche in quelle tappe.

La lezione per me: una matrice costruita "dagli assi" è una rotazione solo se la terna è
destrorsa, e conviene controllarlo con il determinante.

**Treno e tracciato non accessibili da `main.cpp`.** Il ciclo principale aggiornava
direttamente la camera della scena, ma il treno e il tracciato sono privati in `Scene`. Invece
di renderli pubblici ho aggiunto un metodo `Scene::update(dt)`, che fa avanzare sia la camera
sia il treno: così `main.cpp` non deve sapere cosa contiene la scena.

### Limiti consapevoli

- In curva la corda tra i perni è un po' più corta dell'arco di binario tra loro, quindi i perni
  risultano spostati di circa **4–5 cm** lungo il binario rispetto al punto esatto. È
  invisibile, e correggerlo richiederebbe di cercare numericamente due punti del tracciato a
  distanza esatta 2*d* a ogni frame.
- Non c'è **sopraelevazione** in curva: il tracciato è piatto, quindi la cassa non si inclina.

---

## 10. Tappa 08 – La guida

Il treno ora è **guidato dall'utente**: parte fermo in stazione, accelera, frena, va per
inerzia e può invertire il verso di marcia. Il limite è 75 km/h in rettilineo, 50 km/h nelle
curve della rientranza a nord e 35 km/h nelle due grandi curve alle estremità; prima di un
tratto più lento il treno frena da solo se va troppo veloce.

![Tappa 08: la guida](docs/img/tappa08.gif)

### Cosa aggiunge

| Elemento | Dove |
|---|---|
| stato di guida: velocità, verso di marcia, comandi attivi, freno di emergenza | `train.hh` |
| fisica: trazione, frenatura, resistenza, limiti in curva con frenata anticipata | `Train::update`, `limit_ahead` |
| tabella dei limiti di velocità, un valore per metro, calcolata una volta all'avvio | costruttore di `Train` |
| tasti di guida | `input.hh` (`drive_flag`, come `motion_flag` della camera) |
| scritta della velocità con stb_easy_font | `Scene::draw_speed` |

| Tasto | Azione |
|---|---|
| `I` (tenuto) | accelera |
| `K` (tenuto) | frena |
| `Spazio` | freno di emergenza, attivo fino all'arresto |
| `V` | invertitore di marcia, solo a treno fermo |

### Una guida semplificata, di proposito

Una vera automotrice si guida con un **manipolatore**: una leva a più posizioni (trazione e
frenatura) che resta dove la si lascia. Per non aumentare la complessità del progetto ho
**semplificato** il sistema di guida e l'ho reso simile a quello di un'auto, "a pedali": si
tiene premuto un tasto per accelerare e un altro per frenare, e lasciandoli il treno va per
inerzia. Chi prova il programma per la prima volta lo capisce subito, il codice ha uno stato in
meno (la posizione della leva) e l'inerzia, che era il requisito, c'è comunque.

### Nessuna "modalità guida"

Ho valutato un tasto che trasformasse `W`/`S` da comandi della camera a comandi del treno. L'ho
scartato perché non permetterebbe di guidare e muovere la camera insieme, per esempio per
seguire il treno in curva, e aggiungerebbe uno stato da ricordare. I tasti di guida sono
**dedicati e sempre attivi**: la mano sinistra resta su `WASD` per la camera, la destra su
`I`/`K`. Sono lettere perché il MacBook di un docente non ha tastierino numerico né `PagSu`.

I comandi seguono lo stesso schema della camera: una struttura di flag (`Train::Controls`,
come `Camera::Motion`) messi a `true` e `false` dagli eventi di pressione e rilascio, e una
funzione che associa i tasti ai flag (`drive_flag`, come `motion_flag`). Quando la finestra
perde il focus i comandi si azzerano, come quelli della camera.

### Lo stato e la fisica

Allo stato della Tappa 07, cioè la posizione *s*, si aggiungono la **velocità** *v*, sempre
positiva o nulla, e il **verso di marcia**, +1 o −1. Ho tenuto separati modulo e verso invece di
usare una velocità con segno perché così "frenare" vuol dire sempre diminuire *v*, e il treno
non può ripartire all'indietro per errore tenendo premuto il freno. È lo stesso ruolo
dell'**invertitore** dei treni veri, che si cambia solo da fermo.

A ogni frame, con il passo di tempo *dt*:

```
a = trazione − frenatura − (0,05 + 0,0003 · v²)
v = max(0, v + a · dt)
s = s + verso · v · dt
```

- La **resistenza** ha un termine costante (attrito di rotolamento) e uno che cresce con *v²*
  (aria). Lasciando i comandi a 75 km/h, il treno scende a 69 km/h in 10 secondi: l'inerzia si
  sente, ma il treno non si ferma da solo in pochi metri.
- **Trazione** 1,2 m/s², **frenatura** 2 m/s², **emergenza** 3 m/s²: un po' più vivaci di
  un'automotrice reale, per le distanze ridotte del plastico (vedi i problemi riscontrati). Con
  il freno di emergenza il treno si ferma da 75 km/h in 6,7 s e 69 m.
- Il `max(0, …)` fa sì che la frenata fermi il treno senza mai invertirne il moto.

### I limiti in curva con frenata anticipata

Per i limiti in curva ho considerato tre comportamenti:

| Comportamento | Problema |
|---|---|
| limitare solo l'acceleratore | entrando in curva a 75 km/h si resta a 75 |
| frenare appena il treno è in curva | il treno entra veloce e rallenta dentro la curva, in modo brusco |
| **frenare prima della curva** | nessuno: è ciò che fanno i sistemi di sicurezza dei treni |

Ho scelto la **frenata anticipata**. Con il freno di servizio *b*, un limite *v*<sub>lim</sub>
che si trova *d* metri davanti al muso si rispetta ancora se la velocità attuale non supera

```
v_consentita = √(v_lim² + 2 · b · d)
```

(è la distanza di frenata d = (v² − v_lim²) / (2b) letta al contrario). A ogni frame il treno
prende il minimo di questi valori lungo il tracciato davanti a sé, fino alla distanza che gli
serve per scendere al limite più basso, e anche il limite dei metri che occupa, dalla coda al
muso. Se va più veloce del minimo, frena da solo. Il risultato è una **curva di frenata**: il
treno rallenta in modo graduale e arriva all'inizio di ogni tratto alla velocità giusta, e il
limite resta finché anche la coda non è uscita dalla curva.

Il limite di ogni punto dipende dal **raggio**: 35 km/h sotto i 55 m (le due grandi curve hanno
raggio 50 m), 50 km/h sotto i 150 m (le curve della rientranza a nord hanno raggio di almeno
64 m), 75 km/h altrove. I raccordi a clotoide, dove il raggio cala gradualmente, passano da 75 a
50 e poi a 35 km/h. Per non ricalcolare i raggi a ogni frame uso una **tabella** con un limite
per ogni metro del tracciato, calcolata una volta all'avvio: a ogni frame il controllo è una
semplice lettura.

### La velocità a schermo

In basso a sinistra una scritta mostra velocità, velocità consentita e verso di marcia, per
esempio «62 km/h   limite 75   AVANTI». Il limite mostrato è quello della curva di frenata:
avvicinandosi a una curva scende gradualmente, e si vede perché il treno sta frenando da solo.

Il testo di SFML (`sf::Text`) richiede il contesto OpenGL di compatibilità e non funziona con il
core profile 4.1, quindi su macOS non partirebbe. Ho valutato anche uno **sprite** di tachimetro
già pronto: su OpenGameArt ce ne sono con licenza CC0, ma con scale non adatte (0–280 km/h)
oppure senza numeri, e avrebbero richiesto uno shader nuovo per le texture trasparenti in 2D.
Ho scelto **stb_easy_font**, un header di pubblico dominio scaricato da CMake come cgltf: data
una stringa, restituisce i rettangolini che disegnano le lettere, senza file di font né texture.

- Ogni rettangolo diventa due triangoli, perché nel core profile `GL_QUADS` non esiste più.
- Li disegno con lo shader **`flat`** già esistente e una **proiezione ortografica** in pixel,
  costruita con le funzioni di `matrices.hh`: `T(−1, 1, 0) · S(2/larghezza, −2/altezza, 1)`
  porta x da [0, larghezza] a [−1, 1] e y da [0, altezza] a [1, −1], con l'origine in alto a
  sinistra come in stb.
- Il ribaltamento della y rende orari i rettangoli di stb: ne inverto l'ordine dei vertici,
  altrimenti l'eliminazione delle facce posteriori li nasconderebbe.
- La scritta si disegna per ultima con il **depth test spento**, così sta sopra la scena.
- La mesh si ricostruisce solo quando il testo cambia, non a ogni frame.

![Tappa 08: la velocità a schermo, con il treno in curva a 33 km/h e il limite a 35](docs/img/tappa08_2.png)

### Problemi riscontrati e soluzioni

**Il limite sfarfallava sul lato nord.** Nella prima versione misuravo di quanto gira la
tangente in **1 m**. Una simulazione della guida, senza grafica e con la stessa logica di
`update`, ha mostrato che lungo la rientranza a nord il raggio oscilla intorno alla soglia, e
la tabella alternava curve e rettilinei di 1–4 m: il treno avrebbe frenato e accelerato a
scatti. Misurando il raggio come **media su 10 m** le oscillazioni spariscono e i tratti
diventano pochi e netti: la curva est, cinque tratti della rientranza (curve di raggio fino a
64 m e brevi rettilinei), la curva ovest e il rettilineo sud di 226 m.

**La velocità massima non si raggiungeva.** La prima versione aveva 90 km/h in rettilineo e
50 km/h in curva, con trazione 1 m/s² e frenatura 1,5 m/s². La simulazione ha mostrato che il
treno non superava mai i 73 km/h: per accelerare da 50 a 90 km/h servono 216 m e per frenare di
nuovo a 50 altri 144 m, mentre il rettilineo più lungo misura 226 m. Ho abbassato il massimo a
75 km/h e il limite delle due grandi curve a 35 km/h, ma partendo da 35 km/h il treno arrivava
solo a 69 km/h. Ho quindi provato diverse coppie di trazione e frenatura:

| Trazione | Frenatura | Velocità massima raggiunta |
|---|---|---|
| 1,0 m/s² | 1,5 m/s² | 69,3 km/h |
| 1,2 m/s² | 1,5 m/s² | 72,6 km/h |
| 1,0 m/s² | 2,0 m/s² | 71,9 km/h |
| **1,2 m/s²** | **2,0 m/s²** | **75,0 km/h** |

Con la coppia scelta il treno accelera da 35 a 75 km/h in 141 m e frena di nuovo a 35 km/h in
85 m, e il limite viene raggiunto in fondo al rettilineo sud. Nella stessa simulazione la
velocità massima con il treno nelle grandi curve è 35,8 km/h e nelle curve della rientranza
50,5 km/h.

### Limiti consapevoli

- I limiti in curva possono essere superati di circa 0,5–1 km/h, perché la tabella ha un passo
  di 1 m.
- Trazione e frenatura sono più forti di quelle di un'automotrice reale, per far stare
  accelerazione e frenata nei rettilinei corti del plastico.
- Il tracciato è piatto: non ci sono salite né discese che cambino la resistenza.

---

## 11. Tappa 09 – Le camere del treno

Il tasto `C` alterna ora **tre camere**: quella libera delle tappe precedenti, la **cabina di
guida** e una camera di **inseguimento** che gira attorno al treno. La vista dalla cabina è la
visuale in prima persona chiesta dai docenti, e da lì si può anche guidare: sulle camere del
treno `W` e `S` accelerano e frenano, e i tasti della Tappa 08 restano attivi.

![Tappa 09: le camere del treno, dalla cabina di guida e all'inseguimento](docs/img/tappa09.gif)

### Cosa aggiunge

| Elemento | Dove |
|---|---|
| sistemi di riferimento della cabina e del centro del treno | `Train::cab`, `Train::middle` |
| posa del treno (cassa, carrelli, ruote) calcolata in `update` invece che in `draw` | `Train::pose` |
| vista agganciata al treno, limiti di rotazione, cambio di camera | `Camera::follow`, `turn_view`, `next_view`, `update_matrices` |
| tasto `C`; `W`/`S` guidano sulle camere del treno | `input.hh` (`drive_flag`) |
| prima il treno, poi la camera | `Scene::update` |

| Tasto | Azione |
|---|---|
| `C` | camera libera → cabina → inseguimento → camera libera |
| `W` / `S` (tenuti), sul treno | accelera / frena, come `I` / `K` |
| mouse e frecce, in cabina | girano la testa del macchinista: ±120° di lato, ±60° in alto e in basso |
| mouse e frecce, all'inseguimento | girano la camera attorno al treno, sempre sopra di lui |
| `R` | sul treno riporta lo sguardo in avanti; la camera libera torna al punto di partenza |
| `1` / `2` / `3`, rotella | obiettivi e zoom, come per la camera libera |

Sul treno `A`/`D`/`E`/`Q` non hanno effetto, perché la camera si muove con lui. `I`, `K`,
`Spazio` e `V` funzionano con tutte le camere.

### Scelta 1 – La camera è figlia del treno

La matrice di vista è l'**inversa** della matrice che porta la camera nel mondo (slide 05). Per
mettere la camera in cabina mi serviva quindi la sua posizione nel mondo, e ho valutato due
strade:

| Strada | Problema |
|---|---|
| ricavare occhio e direzione dal tracciato (punto *s* + 10 m e tangente) e costruire la vista con un *lookAt* | in curva il tracciato e la cassa non coincidono: la cassa è la corda tra i perni (Tappa 07), quindi la camera scivolerebbe rispetto alla cabina e si vedrebbero le pareti spostarsi |
| **agganciare la camera alla cassa**, come un nodo del grafo della scena | nessuno: la camera si muove esattamente come la cabina |

Ho scelto la seconda, che è anche il "trucco" della camera mobile delle slide 05: la camera è
figlia del treno, come le ruote sono figlie dei carrelli.

```
M_cabina = M_cassa · R_y(0° o 180°) · T(occhio)
V        = R_x(θ) · R_y(φ) · M_cabina⁻¹
```

È la stessa formula della camera libera, `R_x(θ) · R_y(φ) · T(−posizione)`, in cui la
traslazione è sostituita dall'inversa di `M_cabina`; gli angoli θ e φ diventano la rotazione
della testa. Per l'inversa uso `glm::inverse`. Trattandosi di una roto-traslazione, basterebbe
`Rᵀ · T(−E)`, ma sono due inverse per frame, dal costo trascurabile, e il codice resta di una
riga. La posizione dell'occhio, che serve al sole e al riflesso speculare, è l'ultima colonna
di `V⁻¹`: una sola formula per tutte e tre le camere.

Il treno fornisce i due sistemi di riferimento (`cab` e `middle`) e la camera li riceve a ogni
frame (`follow`). In questo modo la camera non conosce il treno e il treno non conosce la camera.

### Scelta 2 – Dove sta il macchinista

Ho misurato la cabina anteriore sul modello: pavimento a y = −0,64 m, parabrezza a z = −11,1 m,
parete verso il comparto passeggeri a z = −8,6 m. Il parabrezza è fatto di **due vetri
laterali**, tra 0,58 e 1,25 m dal centro su ciascun lato e tra 0,56 e 1,20 m di altezza; nel
mezzo c'è la porta frontale. Nella prima versione avevo messo l'occhio al centro della cabina,
ma lì si guardava attraverso la porta e non dal parabrezza. Del resto, nelle automotrici il
posto di guida non è al centro ma su un lato. Ho quindi spostato l'occhio **al posto di guida sul
lato sinistro**, allineato al vetro sinistro:

- **0,9 m a sinistra del centro**, a metà del vetro;
- **1,55 m sopra il pavimento**, un po' più in alto degli occhi di una persona seduta e a metà
  altezza del vetro, per vedere bene i binari davanti;
- **1,1 m dietro il parabrezza**;
- con lo sguardo iniziale **5° verso il basso**, sui binari.

In **marcia indietro** la camera passa nella cabina opposta, come il macchinista che cambia
cabina. Il modello è simmetrico, quindi basta ruotare il sistema di riferimento della cassa di
180° prima di spostarsi all'occhio: è la `R_y(0° o 180°)` della formula. La rotazione porta con
sé anche il lato, così l'occhio resta a sinistra rispetto al verso di marcia in entrambe le
cabine.

![Tappa 09: la vista dalla cabina di guida; il binario si vede dal vetro sinistro del parabrezza, a sinistra c'è il finestrino laterale](docs/img/tappa09_1.png)

### Scelta 3 – L'inseguimento è una camera orbitante

| Strada | Pro | Contro |
|---|---|---|
| camera fissa dietro il treno, agganciata alla cassa | una riga | non ci si può guardare intorno |
| punto del tracciato dietro il treno + *lookAt* sul treno | in curva si vede il treno girare | serve una funzione *lookAt*, e la camera non si può ruotare |
| **camera orbitante attorno al centro del treno** (slide 05) | il mouse gira attorno al treno; stessa formula della cabina | in curva gira insieme al treno |

Ho scelto la **camera orbitante**:

```
V = T(0, 0, −ρ) · R_x(θ) · R_y(φ) · M_centro⁻¹
```

Con ρ = 0 è esattamente la vista della cabina: le due camere del treno condividono lo stesso
codice e cambiano solo il sistema di riferimento, la distanza e i limiti degli angoli. Il centro
è a metà del treno, 1 m sopra il pavimento; ρ = 30 m, poco più della lunghezza del treno
(22,6 m), così all'inizio, con φ = 0° e θ = 15°, il treno si vede intero da dietro e dall'alto.
θ resta tra 5° e 80°, così la camera non scende mai sotto il treno né nel prato. φ invece è
libero e fa tutto il giro.

### Scelta 4 – Un tasto per tre camere

Ho valutato un tasto per ogni camera, ma un tasto solo che le alterna in sequenza è più facile
da ricordare. Cambiando camera, quella libera ritrova la posizione e gli angoli che aveva;
quelle del treno ripartono guardando in avanti. Per questo i loro angoli sono separati da quelli
della camera libera. I limiti di rotazione dipendono dalla camera e stanno in una sola funzione,
`turn_view`, usata sia dalle frecce sia dal mouse.

### Scelta 5 – Sul treno W e S guidano

Nella prima versione, sulle camere del treno `W`/`A`/`S`/`D` non facevano niente, perché la
camera si muove con il treno. Provando il programma ho deciso di sfruttarli: sul treno **`W`
accelera e `S` frena**, come `I` e `K`, così si guida con la stessa mano e con i tasti che
chiunque associa a "avanti" e "indietro". `A` e `D` restano senza effetto, perché un treno non
sterza. Non contraddice la scelta della Tappa 08 di non avere una "modalità guida": non c'è un
tasto in più da ricordare, è la camera attiva a dire se `W` muove la camera o il treno, e `I`/`K`,
`Spazio` e `V` funzionano sempre.

Nel codice basta un parametro in più a `drive_flag`, e alla pressione la guida si controlla
prima della camera. Il caso delicato è il **cambio di camera con il tasto premuto**: premendo `W`
in cabina, passando alla camera libera e poi rilasciandolo, il rilascio verrebbe letto come
"camera avanti" e il treno continuerebbe ad accelerare da solo. Per questo il rilascio spegne il
tasto in **entrambi** i significati.

### Problemi riscontrati e soluzioni

**L'ordine dell'aggiornamento.** Fino alla Tappa 08 `Scene::update` muoveva prima la camera e
poi il treno, e la posa del treno (cassa, carrelli, ruote) si calcolava in `draw`. Con la camera
agganciata al treno, così avrebbe usato la posizione del frame precedente: a 75 km/h e 60 frame
al secondo il treno avanza di 35 cm per frame, e la cabina si sarebbe spostata attorno
all'occhio. L'ho notato prima di scrivere il codice e ho invertito l'ordine: si aggiorna prima
il treno, che ora calcola la sua posa in `update` (`pose`); poi la camera riceve i sistemi di
riferimento e calcola la vista. `Train::draw` si limita a disegnare.

**La verifica senza grafica.** Prima di provare il programma ho controllato i conti con un piccolo
programma di prova che usa le stesse classi, senza finestra, in tutti e due i versi di marcia:

| Camera | Posizione rispetto al centro del treno | Altezza dal suolo | Sguardo |
|---|---|---|---|
| cabina | 10 m avanti nel verso di marcia, 0,9 m a sinistra | 3,3 m | in avanti, 5° verso il basso |
| inseguimento | 29 m indietro | 11,2 m | in avanti, 15° verso il basso |

### Limiti consapevoli

- Non ci sono ombre: l'interno della cabina è illuminato dal sole come l'esterno, e sembra più
  luminoso del vero.
- La cabina è vuota: il modello non ha banco di manovra né sedile, quindi il lato del posto di
  guida l'ho scelto io.
- La camera di inseguimento gira rigidamente con il treno, senza ritardo né ammortizzazione, e
  può attraversare gli oggetti: non c'è nessun controllo delle collisioni.
- Il parabrezza è il vetro semitrasparente della Tappa 06: da dentro tinge un po' la scena.

---

## 12. Tappa 10 – La stazione

L'obiettivo della tappa è una **stazione di campagna italiana** a metà del rettilineo sud, dove
il treno parte fermo: una banchina, un piccolo fabbricato viaggiatori, il cartello con il nome
della località e, a treno fermo, l'apertura delle porte. Volevo che restasse il più semplice
possibile, quindi niente pensilina, panchine o lampioni.

| Sottotappa | Contenuto |
|---|---|
| 10/1 | la banchina di calcestruzzo lungo il binario |
| 10/2 | il fabbricato viaggiatori |
| 10/3 | i dettagli: la linea gialla di sicurezza e il cartello «Castell'Arquato» |
| 10/4 | l'apertura delle porte del treno fermo in stazione |

### Sottotappa 10/1 – La banchina

![Sottotappa 10/1: la banchina di calcestruzzo lungo il rettilineo sud, con il treno fermo](docs/img/tappa10_1.png)

#### Cosa aggiunge

| Elemento | Dove |
|---|---|
| la stazione e la sua banchina | `station.hh` (struttura `Station`) |
| texture del calcestruzzo **Concrete 034** di ambientCG (CC0) | `risorse/textures/concrete034_color.jpg` |
| il treno parte centrato sulla banchina | costruttore di `Scene` |

#### Dove e quanto è grande

- **Posizione:** a metà del rettilineo sud, a tre quarti del giro (*s* = 598,5 m). Il treno
  parte già da lì dalla Tappa 07, e ora ci parte **centrato sulla banchina**: la posizione della
  stazione è anche quella iniziale del treno, scritta una volta sola.
- **Lato:** quello **esterno** del tracciato, cioè a sinistra nel verso di marcia. È lo stesso
  lato del posto di guida (Tappa 09), quindi dalla cabina la banchina scorre dalla parte del
  macchinista. Dalla camera libera, che parte dentro l'ovale, la stazione si vede dietro il treno.
- **Lunghezza 40 m**, poco meno del doppio del treno (22,6 m), come avevo deciso: una fermata di
  campagna non serve treni lunghi, e un marciapiede lungo quanto tutto il rettilineo (226 m)
  sarebbe stato sproporzionato.
- **Larghezza 4 m**, abbastanza per il fabbricato viaggiatori che le starà dietro.
- **Altezza e distanza dal binario:** ho usato le misure delle banchine italiane, **55 cm sopra
  il piano del ferro** (la cima delle rotaie) e il **bordo a 1,65 m dall'asse del binario**. Con
  le rotaie a 0,65 m dal prato, la banchina è alta 1,20 m. Il treno è largo 2,9 m, quindi tra la
  fiancata e il bordo restano circa 20 cm.

#### Come è costruita

Ho valutato due strade:

| Strada | Pro | Contro |
|---|---|---|
| estrudere una sezione lungo la curva con `make_sweep`, come massicciata e rotaie | funzionerebbe anche in curva | più vertici, e serve una sezione da descrivere punto per punto |
| **un parallelepipedo** (`append_box`) nel sistema di riferimento del binario | una chiamata, codice già esistente | funziona solo in rettilineo |

La banchina sta tutta sul rettilineo sud: ho controllato che lungo i suoi 40 m la tangente del
tracciato resti esattamente (1, 0, 0). Basta quindi **un parallelepipedo**, posizionato con la
stessa matrice delle traversine, `track_frame`, che ha l'asse x a sinistra del binario, y in
alto e z nel verso di marcia. Nel suo sistema di riferimento la banchina è semplicemente un
blocco spostato a sinistra di 1,65 m + 2 m (metà della larghezza):

```
place = track_frame(s, metà altezza) · T(1,65 + 2, 0, 0)
```

Come le traversine, i vertici si calcolano una volta all'avvio già nel mondo, e la banchina si
disegna con la matrice di modello identità. Come la massicciata, la base scende 5 cm sotto il
prato, così sul bordo non resta una fessura. La banchina copre la parte esterna della
massicciata, che sotto di lei non si vede.

#### Il materiale

Per il calcestruzzo ho scelto la texture **Concrete 034** di ambientCG (CC0, 1K), della stessa
fonte del prato, del pietrisco e del legno: un cemento chiaro e uniforme, come quello delle
banchine di campagna. Una copia copre 2 m; il riflesso speculare è debole (0,08), perché il
cemento è opaco. La stessa texture ricopre anche le pareti laterali, che nelle banchine vere
sono dello stesso calcestruzzo.

### Sottotappa 10/2 – Il fabbricato viaggiatori

![Sottotappa 10/2: il fabbricato viaggiatori sul suo basamento, dietro la banchina](docs/img/tappa10_2.png)

#### Cosa aggiunge

| Elemento | Dove |
|---|---|
| il modello **"Fermata Galdo"** di brunotag (CC BY 4.0) | `risorse/models/fermata/` |
| l'edificio nella stazione, girato verso il binario | `Station` (`building`, `building_place`) |
| il basamento di calcestruzzo, alla quota della banchina | `Station::make_platform` |
| esclusione di alcuni nodi del modello per nome | `Model` (parametro `skip`) |

#### Modello scaricato o primitive?

Come per il treno, ho seguito il consiglio del professore di scaricare i modelli invece di
costruirli, e di non spendere tempo dove la valutazione non lo premia. Le primitive (un
parallelepipedo e un prisma per il tetto) sarebbero state facili da scrivere, ma con porte e
finestre solo dipinte. Il caricatore glTF della Tappa 06 invece c'era già: con un modello
scaricato il codice nuovo è quasi nullo.

Su Sketchfab, tra i modelli scaricabili con licenza libera, le stazioni "generiche" erano
polacche, russe, indiane o inglesi, con architetture lontane da quella italiana. Ho trovato
invece una serie di **fermate reali delle Ferrovie Calabro Lucane**, modellate dall'utente
brunotag con licenza CC BY: sono il classico casello italiano a due piani, intonaco ocra e tetto
di coppi. Tra queste ho scelto la **Fermata Galdo**, la più semplice e riconoscibile.

#### Cosa tengo del modello

Il modello contiene, oltre all'edificio, il **terreno** attorno (295 × 214 m, con una foto
satellitare come texture), la **recinzione** del cortile (lunga 46 m) e due **annessi**, un forno
e un bagno. Tengo solo l'edificio con il tetto e i comignoli: il terreno coprirebbe il nostro
prato, e recinzione e annessi allargherebbero la stazione oltre la "piccola struttura" che
volevo.

Per escluderli ho aggiunto a `Model` un elenco di **nomi di nodi da saltare**: durante la
lettura del grafo della scena un nodo con uno di quei nomi viene ignorato insieme a tutti i suoi
figli, e le sue mesh non arrivano nemmeno alla GPU. Sono sei righe, e la classe resta la stessa
per il treno, che non salta niente. L'alternativa era togliere quei pezzi dal file con Blender:
un passaggio esterno al progetto, da ripetere se si cambia modello.

#### La quota: un basamento

La banchina è alta 1,20 m sul prato, perché le rotaie stanno sulla massicciata. Ho valutato tre
modi di appoggiare l'edificio:

| Soluzione | Problema |
|---|---|
| sul prato, dietro la banchina | la porta finisce dietro un muretto di 1,20 m |
| alla quota della banchina, senza niente sotto | l'edificio galleggia sul prato |
| **alla quota della banchina, su un basamento** | nessuno: è un parallelepipedo in più |

Il **basamento** è un secondo `append_box` nella stessa mesh della banchina, con lo stesso
calcestruzzo, attaccato al suo bordo interno e largo quanto l'edificio più 0,5 m sui lati
liberi. Così chi scende dal treno è già al livello della porta, come nelle stazioni vere, dove
il piazzale e il marciapiede sono alla stessa quota. L'edificio sta 1 cm sopra il basamento,
perché il suo pavimento non si contenda i pixel con la cima del basamento (z-fighting).

#### Orientamento e posizione

Nel file l'edificio non è allineato agli assi: è ruotato di **8°**, probabilmente per seguire
l'orientamento della fermata vera sul terreno. Raddrizzato, è lungo 12,7 m (asse x), profondo
8,2 m (asse z) e alto 10,8 m fino al colmo. La facciata sul binario è quella verso −z: nel
modello originale gli annessi e la
recinzione stanno dalla parte opposta, e campionando la texture sulle quattro facciate quella
verso −z ha la maggiore superficie di porte e persiane in legno (31 m², contro nessuna sul
retro). La matrice che porta l'edificio nel mondo si legge da destra a sinistra:

```
place = track_frame(s, quota banchina) · T(5,65 + 4,62, 0, 0) · R_y(90°) · T(−6,94, 0, 0) · R_y(8°)
```

1. `R_y(8°)` raddrizza l'edificio;
2. `T(−6,94, 0, 0)` lo centra lungo il suo lato lungo;
3. `R_y(90°)` lo gira: −z, la facciata, va verso −x, cioè verso il binario, e il lato lungo
   diventa parallelo ai binari;
4. `T(5,65 + 4,62, 0, 0)` porta lo zoccolo della facciata, che era a z = −4,62, sul bordo
   interno della banchina, a 5,65 m dall'asse;
5. `track_frame` porta tutto nel mondo, a metà della banchina.

Con un programma di prova senza grafica ho verificato gli spigoli. I due spigoli della facciata
sono alla stessa distanza dall'asse del binario (5,81 m; lo zoccolo sporge di 16 cm), quindi
l'edificio è parallelo alla banchina ed è centrato sulla stazione. La gronda del tetto sporge
fino a 3,8 m dall'asse: copre in parte la banchina, come una piccola pensilina, restando lontana
dal treno, che arriva a 1,46 m.

#### Problema riscontrato: l'edificio storto

Nella prima versione l'edificio risultava leggermente storto rispetto alla banchina. Avevo
misurato il corpo con il suo ingombro lungo gli assi del file (*bounding box*), senza accorgermi
che era ruotato: le misure erano quelle di un rettangolo inclinato, e la matrice non correggeva
l'inclinazione. Per trovarla ho calcolato la direzione delle normali delle pareti verticali,
pesate con l'area dei triangoli: tutte le pareti formano con gli assi un angolo di 82° (più un
multiplo di 90°), quindi l'edificio è ruotato di esattamente 8°. Ho aggiunto `R_y(8°)` come
prima trasformazione e ho rimisurato il corpo raddrizzato.

#### Limiti consapevoli

- I **coppi del tetto** sono modellati uno per uno: dell'edificio caricato, circa 262 000 vertici
  su 270 000 sono loro, circa dieci volte il treno intero (27 000). La scheda grafica li disegna senza fatica,
  ma il file `scene.bin` pesa 20 MB, perché contiene anche il terreno che non uso.
- Sulla facciata sono ancora dipinti il nome **"GALDO"** e il chilometro della linea originale:
  li sistemo nella 10/3, insieme al cartello «Castell'Arquato».

### Sottotappa 10/3 – I dettagli

Piccole aggiunte, che non richiedono un'immagine:

- **linea gialla** di sicurezza: un parallelepipedo largo 12 cm, a 1 m dal bordo della banchina,
  in rilievo di 2 cm. Alla stessa quota della banchina le due superfici avrebbero la stessa
  profondità e da lontano sfarfallerebbero (*z-fighting*);
- **cartello «CASTELL'ARQUATO»** sulla facciata, al posto della scritta «GALDO». La texture l'ho
  generata con uno script Python (Pillow) e la stendo una volta sola su un rettangolo di quattro
  vertici: `append_box` la ripeterebbe in metri;
- **«GALDO» cancellato**: le lettere sono triangoli dentro la mesh dell'edificio e non si
  possono escludere per nome. Ho ricolorato con il colore dell'intonaco i pixel della texture
  usati solo da loro; la modifica è dichiarata, come chiede la licenza CC BY. Il cartello del
  chilometro l'ho lasciato: è tipico delle stazioni italiane e non riporta il nome.

### Sottotappa 10/4 – Le porte

![Sottotappa 10/4: le porte si aprono verso l'interno, si richiudono e il treno riparte](docs/img/tappa10.gif)

#### Cosa aggiunge

Con il tasto **O** il treno apre e chiude le porte sul lato della banchina. Le regole:

- si aprono solo **a treno fermo** e con **tutta la sagoma sulla banchina**;
- si possono chiudere sempre;
- finché non sono chiuse del tutto, la **trazione è bloccata**: l'acceleratore non ha effetto,
  come nei treni veri, dove il consenso alla partenza arriva solo a porte chiuse.

#### Quando il treno è sulla banchina

La banchina è lunga 40 m e il treno 22,6 m: le porte si aprono se il centro del treno è a non
più di 20 − 11,5 = 8,5 m dal centro della stazione (11,5 m è la metà del treno, già usata per
i limiti di velocità). Il treno conosce il tratto della banchina come due numeri,
`platform_begin` e `platform_end`, che la scena gli passa all'avvio insieme alla posizione di
partenza. L'alternativa era far conoscere la stazione al codice della tastiera, che oggi riceve
solo camera e treno: avrebbe legato tra loro due parti che non hanno bisogno di conoscersi.

#### Come si muovono

Il modello ha le porte come nodi separati del grafo della scena, quindi uso la stessa tecnica
delle ruote: a ogni frame cambio la matrice locale del nodo. Sul lato -x del modello, che è
quello della banchina in entrambi i versi di marcia (la cassa è orientata dal tracciato, non
dal verso di marcia), ci sono due porte, ognuna con due ante da 40 cm, e ogni anta è un nodo a
sé.

Per scegliere il movimento ho misurato il vano con delle sezioni del modello. Le porte sono
rientrate di 18 cm rispetto alla fiancata. Dietro di loro c'è un vestibolo, con il gradino a
y = −0,90, mentre gli stipiti sono a |z| = 0,088 (il montante tra le due porte) e a 0,905.

| Movimento | Pro | Contro |
|---|---|---|
| scorrere all'esterno della cassa (rototraslante) | solo traslazioni | è il tipo di porta dei treni moderni: le ante escono verso la banchina |
| **ogni anta ruota verso l'interno su una cerniera** | è il movimento che suggerisce il modello, con due ante per porta, ciascuna larga metà vano | una rotazione attorno a un asse che non passa per l'origine del nodo |

Nella prima versione le ante uscivano dal vano e scorrevano all'esterno: provandola, si vedeva
subito che non era il movimento giusto per questo treno. Ora **ogni anta ruota di 90° verso
l'interno** attorno a una cerniera verticale sul suo bordo esterno: le due ante di una porta si
aprono in direzioni opposte, una verso il montante centrale e una verso la parete del
vestibolo. La cerniera sta 1,5 cm dentro lo stipite (metà spessore dell'anta più 5 mm), così
l'anta aperta resta parallela allo stipite senza toccarlo. Apertura e chiusura durano 2,5 s.

#### La rotazione nel sistema del padre

La cerniera h e la rotazione le misuro nel sistema del modello. Ruotare attorno a un asse che
non passa per l'origine richiede tre passi: portare la cerniera nell'origine, ruotare, riportarla
dov'era, cioè

```
M = T(h) · R_y(α) · T(−h)
```

La matrice di un nodo, però, è relativa al suo padre P, che qui contiene la rotazione che porta
il file da "z in alto" a "y in alto". Voglio che la matrice nel modello diventi M · P · L, con L
la matrice locale a riposo; siccome la matrice nel modello è sempre P · L', la nuova matrice
locale è

```
L' = P⁻¹ · M · P · L
```

P e la sua inversa le calcolo una volta all'avvio. Per leggere P ho aggiunto a `Model` un
accessore di una riga alle matrici a riposo, che calcolava già.

#### Verifica

Ho applicato la stessa matrice ai vertici delle ante con uno script:

- aperte, le ante vanno da x = −1,26 a −0,86, verso l'interno, e stanno tra gli stipiti:
  |z| tra 0,090 e 0,116 accanto al montante (0,088), tra 0,877 e 0,903 accanto alla parete
  del vestibolo (0,905);
- durante la rotazione lo spigolo vicino alla cerniera tocca lo stipite per pochi millimetri:
  da chiusa un'anta lo sovrappone già di 5 mm nel modello originale.

#### Limiti consapevoli

- Oltre x = −1,0 il pavimento è più alto del gradino: aperta, la parte bassa dell'anta finisce
  per 15 cm sotto il pavimento, dove non si vede.
- Se il tasto O viene ignorato, per esempio perché il treno non è tutto sulla banchina, a
  schermo non compare nessun avviso.

---

## 13. Tappa 11 – Il paesaggio

L'obiettivo della tappa è riempire il prato attorno al tracciato, che finora era vuoto: pochi
oggetti, ma abbastanza da dare profondità alla scena e un senso della scala al treno. Il
paesaggio è fatto di otto condomini, raccolti in un piccolo quartiere dietro la stazione come
un paese attorno alla sua fermata, di due strade che lo collegano al bordo del prato e di campi
coltivati, come nella pianura attorno a Castell'Arquato.

<!-- immagine: docs/img/tappa11.png -->

#### Cosa aggiunge

| Elemento | Dove |
|---|---|
| otto condomini in due file sfalsate, parallele al binario | `landscape.hh` (classe `Landscape`) |
| un marciapiede di calcestruzzo attorno a ogni condominio | `landscape.hh`, disegnato in `scene.hh` |
| due strade a T, dal quartiere al bordo del prato | `landscape.hh` |
| 75 campi di terra arata e di stoppie | `landscape.hh` |
| sei texture di ambientCG (CC0): tre facciate, la strada, due terreni | `risorse/textures/` |

#### Come sono fatti

| Strada | Pro | Contro |
|---|---|---|
| modello di condominio scaricato | balconi e rilievi veri | uno stile diverso da quello del resto della scena, e un modello di 10 000 poligoni per una scatola |
| parallelepipedo con una facciata disegnata da me | colori e finestre su misura | resta un disegno: da vicino si vede |
| **parallelepipedo con una foto di facciata ripetuta su tutta la superficie** | una sola primitiva già esistente, aspetto fotografico | niente rilievi; il tetto mostra la stessa facciata |

Ho scelto la terza strada, la stessa usata per i palazzi in un altro progetto del corso che ho
analizzato, un simulatore di volo. Lì le coordinate della texture si calcolano nel fragment
shader dalla posizione nel mondo, (x + z, y), e la normale dalle derivate dFdx e dFdy: serve uno
shader dedicato, e il trucco funziona solo per scatole allineate agli assi. Nel mio progetto
`append_box` assegna già a ogni faccia coordinate uv **in metri**, con v verso l'alto sulle
pareti e v = 0 a terra: ottengo lo stesso risultato con lo shader `lit` che uso per tutto il
resto, e anche per scatole ruotate, come qui, dove seguono il binario.

#### La scala delle facciate

Perché le finestre abbiano la grandezza giusta, una copia della texture deve coprire i metri
che rappresenta. Ho misurato il passo verticale delle finestre in ogni immagine (171 pixel su
1024 nella 018 A e nella 020 A, 85 nella 022 A): le immagini contengono 6 e 12 piani. Con 3 m
a piano, una copia copre 18 m e 36 m. Le altezze dei condomini (15–24 m, da 5 a 8 piani) sono
multipli di 3 m, così l'ultimo piano è sempre intero.

#### Dove stanno

I condomini sono descritti da una piccola tabella nel **sistema di riferimento della stazione**
(`track_frame`: x verso l'esterno del tracciato, z lungo i binari): centro della pianta,
profondità, lunghezza, altezza e facciata. Due file di quattro, parallele al binario, con 48 m
tra un condominio e il successivo; la seconda fila è sfalsata di mezzo passo, così da ogni
punto di vista gli edifici si vedono separati e non come un muro unico. La prima fila comincia
16 m dietro l'edificio della stazione. L'alternativa era una disposizione casuale: per otto
edifici una tabella è più semplice da leggere e da correggere, e dà un quartiere ordinato.

#### I marciapiedi

Un condominio piantato direttamente nel prato sembrava appoggiato lì per caso. Attorno a ogni
edificio ho messo un marciapiede largo 4 m: un altro parallelepipedo, ricoperto con lo stesso
calcestruzzo grigio della banchina, così non serve una texture in più. È alto 15 cm, come un
vero gradino. Un piano sottile appoggiato sul prato avrebbe avuto il problema dello
**z-fighting**: con il piano vicino a 0,1 m e quello lontano a 1000 m, a 300 m di distanza il
depth buffer distingue solo profondità che differiscono di circa 5 cm, e il prato avrebbe
tremolato attraverso il marciapiede. I marciapiedi sono una mesh sola per tutti.

#### Le strade

Con i soli condomini il resto del prato sembrava ancora vuoto, e il quartiere isolato. Ho
aggiunto due strade: la via tra le due file di condomini, che attraversa tutto il prato, e una
traversa che parte dalla via e arriva al bordo. Il bordo del prato non è più la fine di tutto:
le strade continuano oltre, come se il mondo proseguisse.

Sono parallelepipedi alti 10 cm con la texture Road007, una carreggiata a due corsie con le
linee bianche ai bordi e la tratteggiata al centro. Una copia dell'immagine è larga quanto la
strada (7,5 m), quindi il valore di `tile` di `append_box` è la larghezza della strada: le
linee cadono ai bordi giusti e si ripetono ogni 7,5 m lungo la strada. Sulla faccia superiore
la coordinata v segue l'asse z del parallelepipedo, e le linee dell'immagine sono lungo v: per
la traversa, che corre lungo x, ruoto il parallelepipedo di 90° invece di cambiare le uv.

La lunghezza delle strade si ricava dal cerchio del prato: una strada a distanza d dal centro
incontra il bordo a metà corda √(r² − d²) dal piede della perpendicolare. Così le estremità
toccano il bordo anche se cambio il raggio o la posizione della stazione.

#### I campi

Per il resto del prato ho scelto campi coltivati: due texture CC0 (terra arata e stoppie dopo
la mietitura), in rettangoli di 30 × 45 m separati da strisce di prato di 3 m. Ho valutato tre
modi di disporli:

| Strada | Pro | Contro |
|---|---|---|
| posizioni scritte a mano | controllo totale | 75 righe di numeri |
| posizioni casuali | aspetto naturale | rettangoli che si sovrappongono, da evitare con altri controlli |
| **griglia con esclusioni** | campi allineati come quelli veri, nessuna sovrapposizione | la regolarità si nota dall'alto |

Ho scelto la griglia: un campo resta solo se ha tutti e quattro gli angoli dentro il prato e se
dista almeno 12 m dal binario, dal quartiere (stazione compresa) e dalle strade. Per il binario
uso i suoi punti ogni 2 m, riportati nel sistema della stazione. Il tipo di campo viene da una
formula fissa sugli indici di riga e colonna, (7i + 11j + 3ij) mod 5: due valori danno terra
arata, due stoppie, uno lascia il prato. La disposizione sembra casuale, ma è uguale a ogni
avvio, senza generatori di numeri casuali. Anche i campi sono alti 10 cm, per lo stesso motivo
dei marciapiedi.

#### Efficienza

Tutto il paesaggio è costruito una volta all'avvio con i vertici già nel mondo, come le
traversine, e raccolto in una mesh per texture: tre facciate, marciapiedi, strade e due tipi di
campo fanno sette chiamate di disegno per circa 2200 vertici.

#### Verifica

Con un programma di prova ho misurato, per ogni marciapiede, la distanza dal binario lungo tutto
il giro: il minimo è 26 m, nella prima fila. Ho controllato anche che nessun condominio si
sovrapponga a un altro. Ho poi rifatto la disposizione di strade e campi in uno script e l'ho
disegnata dall'alto: 75 campi, nessuno sul binario, sul quartiere o sulle strade, e le strade
che finiscono a meno di un metro dal bordo del prato.

#### Limiti consapevoli

- Anche il tetto mostra la facciata: dall'alto si vedono finestre. L'ho accettato per avere una
  sola texture per edificio, come nel progetto di riferimento.
- Le facciate sono di edifici di città: un paese come Castell'Arquato avrebbe case più basse e
  intonacate, ma tra le texture CC0 non ne ho trovate.
- La via tra i condomini incrocia la traversa senza un vero incrocio: la linea bianca del bordo
  prosegue anche davanti alla traversa.
- Strade e campi finiscono di netto sul bordo del prato.

---

## 14. Risorse esterne e codice non sviluppato autonomamente

### Librerie

| Libreria | Uso |
|---|---|
| SFML 3.0.2 | finestra, contesto OpenGL, input; lettura delle immagini (`sf::Image`) |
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
| `mesh.hh` | classe `GPUMesh` | vertici generati nel codice invece che letti da file `.off`; coordinate uv; generatori della sfera e del cubo (Tappa 03); tipo di primitiva come parametro (Tappa 04); il cubo diventa `append_box`, che aggiunge un parallelepipedo a una mesh esistente (Tappa 05) |
| `input.hh` | gestori degli eventi di `05_raw_mouse_input.cc` | rotazione con trascinamento del mouse, tasti per posizione fisica; spostati in un file a parte nella Tappa 03 |
| `risorse/shaders/lit.*` | `shader_phong.vert` / `shader_phong.frag` | luce direzionale invece che puntiforme, colore di base da texture o da colore fisso (Tappa 03) |

### Risorse grafiche

| Risorsa | Fonte | Licenza |
|---|---|---|
| `risorse/textures/grass004_color.jpg` | [Grass 004](https://ambientcg.com/view?id=Grass004) di ambientCG, mappa *Color* 1K | CC0 1.0 (pubblico dominio) |
| `risorse/textures/rocks006_color.jpg` | [Rocks 006](https://ambientcg.com/view?id=Rocks006) di ambientCG, mappa *Color* 1K | CC0 1.0 (pubblico dominio) |
| `risorse/textures/wood062_color.jpg` | [Wood 062](https://ambientcg.com/view?id=Wood062) di ambientCG, mappa *Color* 1K | CC0 1.0 (pubblico dominio) |
| `risorse/textures/concrete034_color.jpg` | [Concrete 034](https://ambientcg.com/view?id=Concrete034) di ambientCG, mappa *Color* 1K | CC0 1.0 (pubblico dominio) |
| `risorse/textures/facade018a_color.jpg`, `facade020a_color.jpg`, `facade022a_color.jpg` | [Facade 018 A](https://ambientcg.com/view?id=Facade018A), [020 A](https://ambientcg.com/view?id=Facade020A) e [022 A](https://ambientcg.com/view?id=Facade022A) di ambientCG, mappe *Color* 1K | CC0 1.0 (pubblico dominio) |
| `risorse/textures/road007_color.jpg` | [Road 007](https://ambientcg.com/view?id=Road007) di ambientCG, mappa *Color* 1K | CC0 1.0 (pubblico dominio) |
| `risorse/textures/ground048_color.jpg`, `ground104_color.jpg` | [Ground 048](https://ambientcg.com/view?id=Ground048) e [Ground 104](https://ambientcg.com/view?id=Ground104) di ambientCG, mappe *Color* 1K | CC0 1.0 (pubblico dominio) |
| `risorse/models/aln663/` | [Simple Italian Train 3D model](https://sketchfab.com/3d-models/simple-italian-train-3d-model-2ce6f009744b4807a25ef5f7b4e36b8b) di [pasticcia](https://sketchfab.com/pasticciona), Sketchfab; senza le *normal map* | [CC BY 4.0](http://creativecommons.org/licenses/by/4.0/) |
| `risorse/models/fermata/` | [Fermata Galdo](https://sketchfab.com/3d-models/fermata-galdo-6f8b4289eea245a88df956bed04d5db8) di [brunotag](https://sketchfab.com/brunotag), Sketchfab; nella scena solo l'edificio; dalla 10/3 la scritta «GALDO» è cancellata dalla texture | [CC BY 4.0](http://creativecommons.org/licenses/by/4.0/) |
| `risorse/textures/cartello_castellarquato.png` | generata per il progetto con Pillow (Python), carattere DejaVu Sans Condensed Bold | carattere: [licenza DejaVu](https://dejavu-fonts.github.io/License.html) (libera) |

### Strumenti di intelligenza artificiale

Durante lo sviluppo ho usato un assistente di programmazione basato su AI (Claude, di
Anthropic) per:

- analizzare il codice del Lab07 e individuarne i difetti;
- proporre e scrivere parti del codice delle tappe, che ho poi verificato, compilato e provato;
- redigere la documentazione (README e questa relazione).

Le scelte di progetto (scena, piano delle tappe e delle sottotappe, comandi, organizzazione del
repository) le ho prese io, e ho esaminato e provato tutto il codice prima di inserirlo nel
repository.
