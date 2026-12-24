# Progetto Finale FCG – Simulatore di modellino di treno

Progetto finale del corso di **Fondamenti di Computer Graphics** (UniGe, a.a. 2025/26).

![Il risultato finale: il tracciato, la stazione con il treno fermo, il quartiere, le strade e i campi](docs/img/tappa11.png)

Applicazione di grafica 3D in C++ che simula un modellino di treno. Su un plastico circolare
ricoperto di prato corre un tracciato chiuso a forma di fagiolo; un'automotrice diesel, guidata
dall'utente, ferma alla stazione di «Castell'Arquato», dietro la quale c'è un piccolo quartiere
circondato da strade, campi coltivati e alberi. La scena si osserva con una camera libera, dalla cabina
di guida, dove c'è il banco di manovra con il tachimetro, o con una camera che insegue il treno.

Librerie: **SFML 3.0** (finestra, input, immagini e audio), **OpenGL 4.1 core** con **glad** (grafica),
**GLM** (calcoli), **cgltf** (modelli 3D in formato glTF), **stb_easy_font** (scritte a schermo).

## Funzionalità principali

- **Scena 3D:** plastico circolare di 300 m di raggio con il prato, cielo con il sole, una
  stazione con banchina e fabbricato viaggiatori, otto condomini, due strade, campi coltivati e
  circa 280 abeti in filari e boschetti.
- **Illuminazione:** il sole è una luce direzionale; modello di Phong calcolato per ogni pixel,
  con un unico shader e un materiale per ogni oggetto.
- **Binari:** tracciato lungo 798 m con rettilinei, curve e raccordi; massicciata, traversine e
  rotaie generate lungo la curva.
- **Treno:** un'automotrice ispirata all'ALn 663, da un modello 3D scaricato. La cassa poggia
  sui carrelli, che seguono le curve, e le ruote girano.
- **Guida:** accelerazione, frenata, inerzia, invertitore di marcia, limiti di velocità in curva
  con frenata automatica anticipata, velocità scritta a schermo; apertura delle porte in stazione.
- **Camere:** camera libera, cabina di guida e inseguimento attorno al treno, alternate con `C`.
- **Cabina di guida:** banco di manovra con il tachimetro, la cui lancetta segna la velocità.
- **Suono:** motore che sale di giri con la trazione, stridio dei freni e tromba, in audio 3D:
  l'ascoltatore è la camera.

La relazione sullo sviluppo (tappe, problemi incontrati, soluzioni adottate) è in
[RELAZIONE.md](RELAZIONE.md).

## Struttura del repository

```
Progetto_Finale_FCG/
├── .github/workflows/  compilazione automatica su Linux, macOS e Windows
├── CMakeLists.txt      un target per ogni tappa
├── README.md
├── RELAZIONE.md        relazione sulle tappe di sviluppo
├── docs/img/           immagini e animazioni usate da README e relazione
├── glad/               caricatore delle funzioni OpenGL 4.1 (libreria, come nei laboratori)
├── risorse/            shader, texture, modelli 3D e suoni, comuni a tutte le tappe
├── Tappa01/            sorgenti della tappa 1
├── Tappa02/            sorgenti della tappa 2
├── ...
└── Tappa12/            sorgenti della tappa 12 (versione finale)
```

Ogni cartella `TappaXX` contiene una versione completa e autonoma del progetto; ogni tappa
parte da una copia della precedente e aggiunge una funzionalità. Alcune tappe sono divise in
sottotappe (per esempio 3/1, 3/2, 3/3): sono passi successivi nella stessa cartella, salvati
di volta in volta con un commit.

## Tappe di sviluppo

| Tappa | Titolo | Cosa aggiunge |
|-------|--------|---------------|
| 01 | La tela | finestra, cielo, terreno piatto, camera libera |
| 02 | Il prato | texture sul terreno |
| 03 | La luce | sole nel cielo (3/1), luce direzionale con Phong (3/2), solidi di prova (3/3) |
| 04 | Il tracciato | curva chiusa a fagiolo come linea guida (4/1), massicciata lungo la curva (4/2) |
| 05 | I binari | traversine di legno e rotaie d'acciaio sulla massicciata |
| 06 | Il treno | automotrice diesel da un modello glTF scaricato, ferma sul binario |
| 07 | Il movimento | il treno percorre il tracciato a velocità costante; la cassa poggia sui carrelli, che seguono le curve, e le ruote girano |
| 08 | La guida | guida "a pedali" con inerzia, invertitore di marcia, 75 km/h in rettilineo, 50 e 35 in curva con frenata automatica anticipata |
| 09 | Le camere del treno | tre camere alternate con `C`: libera, dalla cabina di guida (in marcia indietro da quella opposta), all'inseguimento attorno al treno |
| 10 | La stazione | banchina (10/1), fabbricato viaggiatori (10/2), linea gialla e cartello «Castell'Arquato» (10/3), apertura delle porte del treno (10/4) |
| 11 | Il paesaggio | otto condomini dietro la stazione, due strade e i campi coltivati (11/1), alberi in filari e boschetti (11/2) |
| 12 | La cabina di guida | banco di manovra nelle due cabine, con il tachimetro che segna la velocità (12/1); suono del treno: motore, freni e tromba (12/2) |

## Compilazione

Requisiti: un compilatore C++20, **CMake ≥ 3.28** e git. SFML, GLM, cgltf e stb vengono scaricate
automaticamente da CMake al primo build.

Su Linux servono in più le librerie di sistema usate da SFML; su Ubuntu/Debian:

```bash
sudo apt install libxrandr-dev libxcursor-dev libxi-dev libudev-dev libfreetype-dev \
  libflac-dev libvorbis-dev libgl1-mesa-dev libegl1-mesa-dev
```

### Compilazione verificata su Linux, macOS e Windows

A ogni push, GitHub compila automaticamente tutte le tappe sui tre sistemi
(file `.github/workflows/build.yml`). L'esito è nella scheda **Actions** del repository.

Dalla cartella principale del progetto, un solo comando compila **tutte le tappe**:

```bash
cmake -B build
cmake --build build
```

Gli eseguibili si trovano in `build/bin/`.

Per compilare una sola tappa (per esempio la 03):

```bash
cmake --build build --target Tappa03
```

## Esecuzione

I programmi cercano le risorse nel percorso relativo `../risorse/`, quindi vanno lanciati
**dalla cartella `build`**:

```bash
cd build
./bin/Tappa01        # su Windows (Visual Studio): .\bin\Debug\Tappa01.exe
```

La versione finale del progetto è la **Tappa 12** (`./bin/Tappa12`).

## Comandi

### Camera libera (dalla Tappa 01)

| Comando | Azione |
|---------|--------|
| `W` / `S` | avanti / indietro |
| `A` / `D` | sinistra / destra |
| `E` / `Q` | sali / scendi |
| trascinamento con il tasto sinistro del mouse | ruota la vista (destra/sinistra, alto/basso) |
| `←` / `→` | gira a sinistra / destra |
| `↑` / `↓` | alza / abbassa lo sguardo |
| rotella del mouse | zoom avanti / indietro |
| `1` / `2` / `3` | obiettivo grandangolo / normale / teleobiettivo |
| `R` | riporta la camera alla posizione iniziale |
| `Esc` | chiude il programma |

### Guide del tracciato (dalla Tappa 04)

| Comando | Azione |
|---------|--------|
| `G` | mostra / nasconde la linea guida del tracciato e i suoi punti di controllo |

Nella sottotappa 4/1 le guide sono sempre visibili; dalla 4/2 sono nascoste all'avvio.

### Guida del treno (dalla Tappa 08)

| Comando | Azione |
|---------|--------|
| `I` (tenuto) | accelera |
| `K` (tenuto) | frena |
| `Spazio` | freno di emergenza, attivo fino all'arresto |
| `V` | inverte il verso di marcia (solo a treno fermo) |

Lasciando `I` e `K` il treno va per inerzia. Il limite è 75 km/h in rettilineo, 50 km/h nelle
curve della rientranza a nord e 35 km/h nelle due grandi curve alle estremità: prima di un
tratto più lento il treno frena da solo se va troppo veloce. In basso a sinistra sono scritti
velocità, velocità consentita e verso di marcia.

### Camere del treno (dalla Tappa 09)

| Comando | Azione |
|---------|--------|
| `C` | camera libera → cabina di guida → inseguimento → camera libera |
| `W` / `S` (tenuti), sul treno | accelera / frena, come `I` / `K` |
| trascinamento del mouse, frecce | in cabina girano la testa del macchinista (±120° di lato, ±60° in alto e in basso); all'inseguimento girano la camera attorno al treno |
| `R` | riporta lo sguardo in avanti |
| `1` / `2` / `3`, rotella del mouse | obiettivi e zoom, come per la camera libera |

Sul treno `W` accelera e `S` frena, come `I` e `K`, che restano attivi insieme a `Spazio` e `V`;
`A`/`D`/`E`/`Q` non hanno effetto. In marcia indietro la vista passa alla cabina opposta.

### Porte del treno (dalla Tappa 10)

| Comando | Azione |
|---------|--------|
| `O` | apre / chiude le porte sul lato della banchina |

Le porte si aprono solo a treno fermo con tutto il treno sulla banchina (all'avvio lo è);
finché non sono chiuse il treno non riparte.

### Suono (dalla Tappa 12)

| Comando | Azione |
|---------|--------|
| `T` | tromba |
| `M` | toglie / rimette l'audio |

Il motore è sempre acceso e sale di giri quando c'è trazione; i freni si sentono frenando con
`K`/`S` o con `Spazio`. Il suono viene dal treno: con la camera libera si sente più piano da
lontano.

I tasti si riferiscono alla posizione fisica sulla tastiera (layout QWERTY).

## Crediti delle risorse esterne

### Librerie

| Libreria | Uso | Licenza |
|---|---|---|
| [SFML 3.0.2](https://www.sfml-dev.org/) | finestra, contesto OpenGL, input, lettura delle immagini, audio (dalla Tappa 12) | zlib |
| glad (dai laboratori del corso) | caricamento delle funzioni OpenGL 4.1 | (WTFPL o CC0-1.0) e Apache-2.0 |
| [GLM 1.0.3](https://github.com/g-truc/glm) | vettori e matrici | MIT |
| [cgltf 1.15](https://github.com/jkuhlmann/cgltf) (dalla Tappa 06) | lettura dei modelli glTF | MIT |
| [stb_easy_font](https://github.com/nothings/stb) (dalla Tappa 08) | scritta della velocità | pubblico dominio / MIT |

Tutte tranne glad vengono scaricate da CMake al primo build.

### Texture del prato (dalla Tappa 02)

| Voce | Dettaglio |
|------|-----------|
| File | `risorse/textures/grass004_color.jpg` |
| Fonte | [Grass 004](https://ambientcg.com/view?id=Grass004) di ambientCG, mappa *Color* a 1K (1024×1024) |
| Licenza | [CC0 1.0](https://docs.ambientcg.com/license/) (pubblico dominio) |
| Uso | ricopre il terreno, ripetuta ogni 4 m |

### Texture della massicciata (dalla Tappa 04)

| Voce | Dettaglio |
|------|-----------|
| File | `risorse/textures/rocks006_color.jpg` |
| Fonte | [Rocks 006](https://ambientcg.com/view?id=Rocks006) di ambientCG, mappa *Color* a 1K (1024×1024) |
| Licenza | [CC0 1.0](https://docs.ambientcg.com/license/) (pubblico dominio) |
| Uso | ricopre la massicciata del tracciato, ripetuta circa ogni 1,5 m |

### Texture delle traversine (dalla Tappa 05)

| Voce | Dettaglio |
|------|-----------|
| File | `risorse/textures/wood062_color.jpg` |
| Fonte | [Wood 062](https://ambientcg.com/view?id=Wood062) di ambientCG, mappa *Color* a 1K (1024×1024) |
| Licenza | [CC0 1.0](https://docs.ambientcg.com/license/) (pubblico dominio) |
| Uso | ricopre le traversine; una copia è lunga quanto una traversina (2,6 m) |

### Texture della banchina (dalla Tappa 10)

| Voce | Dettaglio |
|------|-----------|
| File | `risorse/textures/concrete034_color.jpg` |
| Fonte | [Concrete 034](https://ambientcg.com/view?id=Concrete034) di ambientCG, mappa *Color* a 1K (1024×1024) |
| Licenza | [CC0 1.0](https://docs.ambientcg.com/license/) (pubblico dominio) |
| Uso | ricopre la banchina della stazione; una copia copre 2 m |

### Texture dei condomini (dalla Tappa 11)

| Voce | Dettaglio |
|------|-----------|
| File | `risorse/textures/facade018a_color.jpg`, `facade020a_color.jpg`, `facade022a_color.jpg` |
| Fonte | [Facade 018 A](https://ambientcg.com/view?id=Facade018A), [Facade 020 A](https://ambientcg.com/view?id=Facade020A) e [Facade 022 A](https://ambientcg.com/view?id=Facade022A) di ambientCG, mappe *Color* a 1K (1024×1024) |
| Licenza | [CC0 1.0](https://docs.ambientcg.com/license/) (pubblico dominio) |
| Uso | le facciate degli otto condomini; una copia copre 18 m (36 m la 022 A), cioè 3 m per piano |

### Texture di strade e campi (dalla Tappa 11)

| Voce | Dettaglio |
|------|-----------|
| File | `risorse/textures/road007_color.jpg`, `ground048_color.jpg`, `ground104_color.jpg` |
| Fonte | [Road 007](https://ambientcg.com/view?id=Road007), [Ground 048](https://ambientcg.com/view?id=Ground048) e [Ground 104](https://ambientcg.com/view?id=Ground104) di ambientCG, mappe *Color* a 1K (1024×1024) |
| Licenza | [CC0 1.0](https://docs.ambientcg.com/license/) (pubblico dominio) |
| Uso | la strada (una copia è larga quanto la carreggiata, 7,5 m) e i campi di terra arata e di stoppie (una copia ogni 2 m) |

### Texture degli alberi (dalla Tappa 11)

| Voce | Dettaglio |
|------|-----------|
| File | `risorse/textures/moss004_color.jpg`, `bark014_color.jpg` |
| Fonte | [Moss 004](https://ambientcg.com/view?id=Moss004) e [Bark 014](https://ambientcg.com/view?id=Bark014) di ambientCG, mappe *Color* a 1K (1024×1024) |
| Licenza | [CC0 1.0](https://docs.ambientcg.com/license/) (pubblico dominio) |
| Uso | la chioma a cono degli abeti (una copia ogni 2 m) e il tronco (una copia ogni metro) |

### Modello del treno (dalla Tappa 06)

| Voce | Dettaglio |
|------|-----------|
| Cartella | `risorse/models/aln663/` (`scene.gltf`, `scene.bin`, texture del colore di base, `license.txt`) |
| Fonte | [Simple Italian Train 3D model](https://sketchfab.com/3d-models/simple-italian-train-3d-model-2ce6f009744b4807a25ef5f7b4e36b8b) di [pasticcia](https://sketchfab.com/pasticciona), su Sketchfab |
| Licenza | [CC BY 4.0](http://creativecommons.org/licenses/by/4.0/): uso libero citando l'autore |
| Uso | il treno: un'automotrice diesel ispirata all'ALn 663 |
| Modifiche | nessuna al modello; le *normal map* non sono incluse nel repository perché il progetto non le usa |

This work is based on "Simple Italian Train 3D model"
(https://sketchfab.com/3d-models/simple-italian-train-3d-model-2ce6f009744b4807a25ef5f7b4e36b8b)
by pasticcia (https://sketchfab.com/pasticciona) licensed under CC-BY-4.0
(http://creativecommons.org/licenses/by/4.0/).

### Modello della stazione (dalla Tappa 10)

| Voce | Dettaglio |
|------|-----------|
| Cartella | `risorse/models/fermata/` (`scene.gltf`, `scene.bin`, texture del colore di base, `license.txt`) |
| Fonte | [Fermata Galdo](https://sketchfab.com/3d-models/fermata-galdo-6f8b4289eea245a88df956bed04d5db8) di [brunotag](https://sketchfab.com/brunotag), su Sketchfab |
| Licenza | [CC BY 4.0](http://creativecommons.org/licenses/by/4.0/): uso libero citando l'autore |
| Uso | il fabbricato viaggiatori della stazione |
| Modifiche | dalla Tappa 10/3 la texture `galdo_atlas_baseColor.jpeg` è modificata: la scritta «GALDO» è ricolorata come l'intonaco. Il programma non carica terreno, recinzione e annessi |

This work is based on "Fermata Galdo"
(https://sketchfab.com/3d-models/fermata-galdo-6f8b4289eea245a88df956bed04d5db8)
by brunotag (https://sketchfab.com/brunotag) licensed under CC-BY-4.0
(http://creativecommons.org/licenses/by/4.0/).

### Cartello della stazione (dalla Tappa 10)

| Voce | Dettaglio |
|------|-----------|
| File | `risorse/textures/cartello_castellarquato.png` |
| Fonte | generato per il progetto con uno script Python (Pillow) |
| Carattere | DejaVu Sans Condensed Bold, [licenza DejaVu](https://dejavu-fonts.github.io/License.html) (libera) |
| Uso | il cartello «CASTELL'ARQUATO» sulla facciata della stazione |

### Quadrante del tachimetro (dalla Tappa 12)

| Voce | Dettaglio |
|------|-----------|
| File | `risorse/textures/tachimetro.png` |
| Fonte | generato per il progetto con uno script Python (Pillow) |
| Carattere | DejaVu Sans Condensed Bold, [licenza DejaVu](https://dejavu-fonts.github.io/License.html) (libera) |
| Uso | il quadrante del tachimetro sul banco di manovra |

### Suoni del treno (dalla Tappa 12)

| Voce | Dettaglio |
|------|-----------|
| File | `risorse/sounds/motore.wav`, `freno.wav`, `tromba.wav` |
| Fonte | da [Freesound](https://freesound.org): [Taiwan Alishan forest railway Zhaoping Station – Diesel Train Idling](https://freesound.org/people/BayTsai/sounds/860233/) di BayTsai (motore), [Train braking](https://freesound.org/people/jankooiker/sounds/237939/) di jankooiker (freni), [Diesel Locomotive Horn – 2300 Class](https://freesound.org/people/JotrainG/sounds/662553/) di JotrainG (tromba) |
| Licenza | [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) (pubblico dominio) |
| Uso | motore e freni tagliati, convertiti in mono e resi ripetibili senza salti; la tromba così com'è |

## Relazione

La relazione è nel file [RELAZIONE.md](RELAZIONE.md): descrive lo scopo del progetto, cosa
aggiunge ogni tappa, i problemi incontrati, le soluzioni adottate e le risorse esterne usate
(compreso il codice scritto con l'aiuto di strumenti di AI), con immagini e animazioni di ogni tappa.
