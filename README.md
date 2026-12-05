# Progetto Finale FCG – Simulatore di modellino di treno

Progetto finale del corso di **Fondamenti di Computer Graphics** (UniGe, a.a. 2025/26).

Applicazione di grafica 3D in C++ che simula un modellino di treno: un plastico piatto con un
tracciato chiuso a forma di fagiolo, una locomotiva con due carrozze guidata dall'utente, una
stazione e alcuni alberi e case come punti di riferimento. La scena si può osservare con una
camera libera oppure con una camera in terza persona che segue il treno.

Librerie: **SFML 3.0** (finestra e input), **OpenGL 4.1 core** con **glad** (grafica), **GLM** (calcoli).

La relazione sullo sviluppo (tappe, problemi incontrati, soluzioni adottate) è in
[RELAZIONE.md](RELAZIONE.md).

## Struttura del repository

```
Progetto_Finale_FCG/
├── CMakeLists.txt      un target per ogni tappa
├── README.md
├── RELAZIONE.md        relazione sulle tappe di sviluppo
├── glad/               caricatore delle funzioni OpenGL 4.1 (libreria, come nei laboratori)
├── risorse/            shader e texture, comuni a tutte le tappe
├── Tappa01/            sorgenti della tappa 1
├── Tappa02/            sorgenti della tappa 2
└── ...
```

Ogni cartella `TappaXX` contiene una versione completa e autonoma del progetto; ogni tappa
parte da una copia della precedente e aggiunge una funzionalità.

## Tappe di sviluppo

| Tappa | Titolo | Cosa aggiunge |
|-------|--------|---------------|
| 01 | La tela | finestra, cielo, terreno piatto, camera libera |
| 02 | Il prato | texture sul terreno |
| 03 | La luce | luce direzionale (sole) |
| 04 | Il tracciato | curva chiusa a fagiolo (linea guida) |
| 05 | I binari | rotaie e traversine lungo la curva |
| 06 | La locomotiva | modello da primitive + texture, ferma |
| 07 | Il movimento | la locomotiva percorre il tracciato |
| 08 | La guida | accelera, frena, retromarcia con inerzia |
| 09 | Le carrozze | due carrozze agganciate |
| 10 | Camera in terza persona | camera che segue il treno + tasto per cambiare camera |
| 11 | La stazione | abitazione + banchina |
| 12 | Il paesaggio | alberi e case sparsi + rifiniture |

## Compilazione

Requisiti: un compilatore C++20, **CMake ≥ 3.28** e git. SFML viene scaricata e compilata
automaticamente da CMake al primo build.

Dalla cartella principale del progetto, un solo comando compila **tutte le tappe**:

```bash
cmake -B build
cmake --build build
```

Gli eseguibili si trovano in `build/bin/`.

## Esecuzione

I programmi cercano le risorse nel percorso relativo `../risorse/`, quindi vanno lanciati
**dalla cartella `build`**:

```bash
cd build
./bin/Tappa01        # su Windows (Visual Studio): .\bin\Debug\Tappa01.exe
```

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

I tasti si riferiscono alla posizione fisica sulla tastiera (layout QWERTY).

## Crediti delle risorse esterne

### Texture del prato (dalla Tappa 02)

| Voce | Dettaglio |
|------|-----------|
| File | `risorse/textures/grass004_color.jpg` |
| Fonte | [Grass 004](https://ambientcg.com/view?id=Grass004) di ambientCG, mappa *Color* a 1K (1024×1024) |
| Licenza | [CC0 1.0](https://docs.ambientcg.com/license/) (pubblico dominio) |
| Uso | ricopre il terreno, ripetuta ogni 4 m |

## Relazione

La relazione è nel file [RELAZIONE.md](RELAZIONE.md): descrive lo scopo del progetto, cosa
aggiunge ogni tappa, i problemi incontrati, le soluzioni adottate e le risorse esterne usate
(compreso il codice scritto con l'aiuto di strumenti di AI). Viene aggiornata a ogni tappa.
