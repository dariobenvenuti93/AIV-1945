# 1945 — Arcade Vertical Shoot 'em Up (C99 + Raylib)

Ho realizzato questo progetto come clone del classico shoot 'em up arcade verticale **1945**, sviluppato in **C99 puro** con **raylib**, **CMake** e la libreria di strutture dati **aiv-collections**.

L'obiettivo principale che mi sono posto non è stato solo replicare il gameplay arcade, ma costruire un'architettura pulita, modulare, testabile in modalità headless e priva di allocazioni dinamiche superflue durante il game loop.

---

## Funzionalità implementate

* **Finestra target 640×480** con area di gioco superiore (`640×412`) e **barra HUD inferiore** (`68 px`) in stile 1945 (icone vite residue, barra energia, punteggio, wave e logo).
* **Macchina a stati (`GameState`):** Menu principale navigabile da tastiera (`PLAY` / `EXIT`), fase di gioco attiva e schermata di Game Over con riavvio rapido.
* **Sistema Vite ed Energia:** 3 vite iniziali e barra energia (`100 HP`). Alla perdita di una vita il giocatore esegue il respawn al centro con **blocco dei controlli per 3 secondi**, invulnerabilità temporanea ed effetto *blink*.
* **4 tipologie di nemici:**
  * `ENEMY_FIGHTER`: discesa lineare con mira verso il giocatore.
  * `ENEMY_DIAGONAL`: traiettoria obliqua con rimbalzo ai bordi laterali.
  * `ENEMY_ZIGZAG`: movimento sinusoidale calcolato con `sinf()`.
  * `ENEMY_BOMBER`: lento, resistente e dotato di fuoco a ventaglio a 3 colpi.
* **Collisioni AABB (`CheckCollisionRecs`):** gestione completa di proiettili giocatore $\leftrightarrow$ nemici, proiettili nemici $\leftrightarrow$ giocatore, nemici $\leftrightarrow$ giocatore e **proiettili nemici $\leftrightarrow$ proiettili giocatore**.
* **Sprite Atlas unico e Window Icon:** rendering basato su `assets/1945_atlas.png` (aerei, proiettili, mare a tile, isole randomizzate, esplosioni animate a frame, icone HUD, logo menu e icona della finestra).
* **Audio completo:** musica di sottofondo in streaming loop, SFX separati per esplosione nemica e danno al giocatore, effetto sparo (caricato da file o sintetizzato proceduralmente in memoria come fallback) e tasto di mute rapido.
* **Unit Test automatici:** suite di test con **CLove-Unit** integrata in **CTest**.

---

## Architettura del progetto

Ho strutturato il repository separando nettamente la logica di gioco dal punto di ingresso grafico e dai test:

```text
game1945/
├── CMakeLists.txt
├── assets/
│   ├── 1945_atlas.png
│   └── audio/
│       ├── background.mp3
│       ├── snd_explosion1.wav
│       └── snd_explosion2.wav
├── extern/
│   └── aiv-collections/       # Strutture dati generiche (aiv_vector_t)
├── include/
│   ├── assets.h               # Gestione Sprite Atlas e Window Icon
│   ├── audio.h                # Gestione musica ed effetti sonori
│   ├── entities.h             # Logica e rendering di Player, Nemici, Proiettili, Esplosioni
│   └── game.h                 # Stato centrale (Game), costanti e lifecycle
├── src/
│   ├── assets.c
│   ├── audio.c
│   ├── entities.c
│   ├── game.c
│   └── main.c                 # Solo init finestra/audio, game loop e shutdown ordinato
└── tests/
    ├── main_test.c            # Entry point CLove-Unit (CLOVE_IMPLEMENTATION)
    └── test_entities.c        # Suite di unit test su logica, collisioni e pooling
```

### Separazione in libreria statica (`game1945_core`)

In `CMakeLists.txt` ho scelto di compilare tutti i moduli di logica (`game.c`, `entities.c`, `audio.c`, `assets.c`) in una **libreria statica** chiamata `game1945_core`, mantenendo `src/main.c` separato:

* L'eseguibile del gioco (`game1945`) collega `src/main.c` + `game1945_core`.
* L'eseguibile dei test (`game1945_tests`) collega `tests/` + `game1945_core`.

Questo mi permette di testare direttamente la logica reale del gioco senza duplicare file e senza conflitti tra le due funzioni `main()`, oltre a incorporare il core direttamente negli eseguibili senza dipendenze `.dll`/`.so` esterne a runtime.

### Incapsulamento e visibilità in C

* Tutte le funzioni di supporto interne ai singoli moduli (come `UpdateBackground`, `DrawBackground`, `DrawHUD` o gli helper di disegno dell'atlas) sono dichiarate `static` per garantire *internal linkage* ed evitare inquinamento dello spazio dei nomi globale.
* Le funzioni di sola lettura (come tutte le `Draw*`) accettano puntatori `const` (`const Game *`, `const Player *`, `const Enemy *`, `const aiv_vector_t *`) per evitare copie inutili delle struct e garantire a tempo di compilazione l'immutabilità dello stato durante il rendering.

---

## Scelte tecniche principali

### 1. Strutture dati contigue e Pooling esplicito (`aiv_vector_t`)

Per gestire collezioni dinamiche ad alta frequenza di aggiornamento (proiettili, nemici, particelle, esplosioni, isole e nuvole) ho scelto `aiv_vector_t` (array dinamico contiguo) invece di liste concatenate:

* **Cache locality:** gli elementi sono adiacenti in memoria, rendendo molto più efficienti le scansioni a 60 FPS.
* **Zero allocazioni in gameplay:** ho esteso `aiv_vector` con `aiv_vector_reserve()` e pre-allocato in `InitGame` la capacità dei pool (`128` proiettili, `64` nemici, `256` particelle, `32` esplosioni animate, oltre a isole e nuvole). Durante la partita non avvengono `malloc`/`realloc`, ma in caso di picchi eccezionali i vettori possono comunque espandersi in sicurezza invece di scartare entità.
* **Rimozione in $O(1)$:** poiché l'ordine relativo di proiettili, nemici e particelle non è vincolante, uso `aiv_vector_remove_swap()` (copia dell'ultimo elemento nello slot rimosso e decremento di `count`). Nei cicli di update avanzo l'indice `i` solo quando non avviene una rimozione, così da non saltare mai l'elemento appena spostato nello slot corrente, e salvo sempre i campi necessari (es. `deathPos`, `deathType`) prima di mutare il vettore per evitare puntatori invalidati.
* **Reset senza deallocazioni:** `ResetGame` richiama `aiv_vector_clear()` (che azzera `count` mantenendo la `capacity` già riservata), così il riavvio di una partita è istantaneo e non frammenta lo heap.

### 2. Gestione della memoria e ordine di chiusura (Zero Leak)

Ogni risorsa GPU, audio o heap ha una coppia esplicita `Load*` / `Unload*` e un ciclo di vita deterministico:

* In `src/assets.c`, l'immagine `1945_atlas.png` caricata in RAM con `LoadImage` viene convertita in texture GPU (`LoadTextureFromImage`) e immediatamente liberata dalla RAM con `UnloadImage`. Lo stesso vale per l'immagine ritagliata usata per `SetWindowIcon`.
* In `src/audio.c`, la musica di sottofondo (`LoadMusicStream`) e tutti gli SFX (`LoadSound` / `LoadSoundFromWave`) vengono rilasciati in `UnloadGameAudio`, e il buffer temporaneo della `Wave` procedurale dello sparo viene liberato subito dopo la creazione del `Sound`.
* In `src/main.c`, allo spegnimento rispetto rigorosamente l'ordine imposto dai contesti OpenGL e miniaudio:
  1. `UnloadGameAssets(&game.assets)` (richiede contesto OpenGL attivo)
  2. `UnloadGameAudio(&game.audio)` (richiede device audio attivo)
  3. `DestroyGame(&game)` (libera tutti gli `aiv_vector_t` con `aiv_vector_destroy`)
  4. `CloseAudioDevice()`
  5. `CloseWindow()`

### 3. Rendering da Sprite Atlas e fallback headless

* **Un solo draw source:** tutti gli sprite sono ritagliati tramite `DrawTexturePro` da un'unica texture `1945_atlas.png`, riducendo i cambi di stato OpenGL.
* **Rotazione centrata:** gli sprite dei nemici nell'atlas puntano verso l'alto, quindi li disegno tramite un helper dedicato (`DrawAtlasCenteredRot`) che imposta `origin` al centro dello sprite e applica una rotazione di $180^\circ$.
* **Prevenzione del texture bleeding:** i rettangoli sorgente delle isole sono stati rifilati di 1–2 pixel rispetto alle linee bianche della griglia dell'atlas per eliminare artefatti sui bordi.
* **Modalità headless sicura:** sia `assets` sia `audio` espongono flag di stato (`loaded` / `initialized`) e controllano se il device è attivo. Quando eseguo gli unit test senza finestra né scheda audio, il gioco non va in crash e tutte le funzioni di rendering dispongono comunque di un fallback procedurale.

### 4. Indipendenza dal framerate e collisioni

* Tutti gli spostamenti, i cooldown di fuoco, i timer di invulnerabilità/respawn e le animazioni a frame dipendono da `dt = GetFrameTime()` (espressi in pixel/secondo e secondi).
* La fisica delle collisioni usa rettangoli centrati sulla posizione dell'entità (`GetEntityRect`) testati con `CheckCollisionRecs`. In `UpdateBullets` la risoluzione è divisa in 3 passaggi ordinati (1. movimento e culling fuori schermo, 2. collisione proiettile-proiettile, 3. collisione proiettile-nemico / proiettile-giocatore) per evitare conflitti di indici durante le rimozioni multiple.

---

## Testing

Ho configurato una suite di unit test con **CLove-Unit** (con `#define CLOVE_IMPLEMENTATION` isolata in `tests/main_test.c` per rispettare la One Definition Rule).

Ogni test in `tests/test_entities.c` è isolato grazie a `CLOVE_SUITE_SETUP` (`InitGame`) e `CLOVE_SUITE_TEARDOWN` (`DestroyGame`) e verifica automaticamente:

* Pre-allocazione corretta delle capacità di pooling (`aiv_vector_reserve`).
* Spawn e movimento di proiettili, nemici e particelle.
* Collisioni rettangolari (inclusa la distruzione reciproca proiettile giocatore $\leftrightarrow$ proiettile nemico).
* Gestione del danno al giocatore, invulnerabilità, perdita vite, blocco controlli di 3 secondi e transizione a `STATE_GAMEOVER`.
* Pulizia completa dello stato e dei vettori al `ResetGame`.

---

## Controlli

| Azione | Tasti |
| :--- | :--- |
| Movimento | `W A S D` oppure Frecce direzionali |
| Sparo | `Spazio` oppure `Z` |
| Navigazione Menu | `W / S` o `Su / Giù` + `Invio` |
| Riavvio (Game Over) | `Invio` oppure `R` |
| Muta / Riattiva Audio | `M` |
| Esci | `ESC` |

---

## Compilazione ed esecuzione

### Requisiti

* Compilatore C99 (es. MinGW-w64 / GCC o Clang)
* **CMake** ($\ge$ 3.16) e **Ninja** (o altro generatore compatibile)
* Connessione internet alla prima configurazione (CMake scarica `raylib` e `clove-unit` automaticamente tramite `FetchContent`)

### Build Debug + Unit Test

```powershell
cmake -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
.\build\game1945.exe
```

### Build Release

```powershell
cmake -B build-release -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTS=OFF
cmake --build build-release
.\build-release\game1945.exe
```

*(CMake copia automaticamente la cartella `assets/` accanto all'eseguibile in fase di `POST_BUILD`, quindi il gioco può essere avviato sia dalla root del progetto sia direttamente dalla cartella di build.)*

---

## Crediti

* **Sprite Atlas (`1945_atlas.png`):** Ari Feldman (classic 1945 sprite sheet).
* **Librerie:** [raylib](https://www.raylib.com/), [CLove-Unit](https://github.com/fdefelici/clove-unit), `aiv-collections`.