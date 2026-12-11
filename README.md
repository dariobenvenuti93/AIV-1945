# 1945 — Arcade Vertical Shoot 'em Up (C99 + Raylib)

<img width="480" height="374" alt="menu_start" src="https://github.com/user-attachments/assets/d561b314-1f22-42e1-92bc-7cad2e02648f" />
<img width="480" height="374" alt="combat" src="https://github.com/user-attachments/assets/4ff7bc9f-245d-4d10-8702-01ebdaaab441" />
<img width="480" height="374" alt="boss" src="https://github.com/user-attachments/assets/9c80cbd0-8ca3-495c-9458-a4352afb02ba" />

Ho realizzato questo progetto come clone del classico shoot 'em up arcade verticale **1945**, sviluppato in **C99 puro** con **raylib**, **CMake** e la libreria di strutture dati **aiv-collections**.

L'obiettivo principale che mi sono posto non è stato solo replicare 
il gameplay arcade, ma costruire un'architettura pulita, modulare, testabile in modalità headless e priva di allocazioni dinamiche superflue durante il game loop.

---

## Funzionalità implementate

- **Risoluzione logica 640×480 scalata 2.5× (configurabile):** tutta la logica di gioco gira nello spazio virtuale `640×480` (area di gioco `640×412` + **barra HUD inferiore** da `68 px`), renderizzato su una `RenderTexture2D` con filtro *Point* e scalato sulla finestra per mantenere una pixel art nitida anche su monitor moderni ad alta densità.
- **Macchina a stati (`GameState`):** Menu principale navigabile da tastiera (`PLAY` / `EXIT`), fase di gioco attiva e schermata di Game Over con riavvio rapido.
- **Sistema Vite ed Energia:** 3 vite iniziali (espandibili fino a 5) e barra energia (`100 HP`). Alla perdita di una vita il giocatore esegue il respawn al centro con **blocco dei controlli per 3 secondi**, invulnerabilità temporanea, azzeramento del potenziamento arma ed effetto *blink*.
- **4 tipologie di nemici:**
  - `ENEMY_FIGHTER`: discesa lineare con mira verso il giocatore.
  - `ENEMY_DIAGONAL`: traiettoria obliqua con rimbalzo ai bordi laterali.
  - `ENEMY_ZIGZAG`: movimento sinusoidale calcolato con `sinf()`.
  - `ENEMY_BOMBER`: lento, resistente e dotato di fuoco a ventaglio a 3 colpi.
- **Boss Fight (ogni 3 wave):**
  - Entra dall'alto con animazione dedicata e sospende lo spawn dei nemici normali finché è in campo.
  - Dispone di **due fasi di combattimento**: nella Fase 2 (sotto il $50\%$ di HP) aumenta la velocità di pattugliamento, passa da un ventaglio di 5 colpi a 7 e accelera la doppia raffica mirata dai motori laterali.
  - Barra vita dedicata in cima allo schermo, effetto *hit flash* ai colpi subiti, scaling di HP e velocità per le wave successive, esplosione multipla alla sconfitta, $+1500$ punti e drop garantito di un `PERK_LIFE`.
- **Sistema Perks / Power-Up:** i nemici abbattuti possono rilasciare potenziamenti raccoglibili ($100\%$ di drop dai `ENEMY_BOMBER`, $18\%$ dagli altri nemici) con movimento oscillante e aura pulsante:
  - `PERK_LIFE`: aggiunge $+1$ vita (fino a un massimo di 5; se già al massimo assegna $+250$ punti).
  - `PERK_HEAL`: ripristina $+40$ HP sulla barra energia.
  - `PERK_WEAPON` (`POW`): attiva per $8$ secondi lo **sparo triplo a ventaglio** con cadenza di fuoco potenziata e barra timer dedicata nell'HUD.
- **Collisioni AABB (`CheckCollisionRecs`):** gestione completa di proiettili giocatore $\leftrightarrow$ nemici/boss, proiettili nemici $\leftrightarrow$ giocatore, nemici/boss $\leftrightarrow$ giocatore, **proiettili nemici $\leftrightarrow$ proiettili giocatore** e raccolta dei **Perks**.
- **Sprite Atlas unico e Window Icon:** rendering basato su `assets/1945_atlas.png` (aerei, bombardiere boss, proiettili, perk, mare a tile, isole randomizzate, esplosioni animate a frame, icone HUD, logo menu e icona della finestra).
- **Audio completo:** musica di sottofondo in streaming loop, SFX separati per esplosione nemica, danno al giocatore e sparo (caricati da file, con sintesi procedurale in memoria come fallback per lo sparo) e tasto di mute rapido.
- **Unit Test automatici:** suite di **14 test** con **CLove-Unit** integrata in **CTest**.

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
│       ├── snd_explosion2.wav
│       └── snd_shoot.mp3
├── extern/
│   └── aiv-collections/       # Strutture dati generiche (aiv_vector_t)
├── include/
│   ├── assets.h               # Gestione Sprite Atlas e Window Icon
│   ├── audio.h                # Gestione musica ed effetti sonori
│   ├── entities.h             # Logica e rendering di Player, Nemici, Boss, Proiettili, Perks, Esplosioni
│   └── game.h                 # Stato centrale (Game), struct Boss, costanti e lifecycle
├── src/
│   ├── assets.c
│   ├── audio.c
│   ├── entities.c
│   ├── game.c
│   └── main.c                 # Init finestra/audio, RenderTexture scalata, game loop e shutdown ordinato
└── tests/
    ├── main_test.c            # Entry point CLove-Unit (CLOVE_IMPLEMENTATION)
    └── test_entities.c        # Suite di 14 unit test su logica, collisioni, perk, boss e pooling
```

### Separazione in libreria statica (`game1945_core`)

In `CMakeLists.txt` ho scelto di compilare tutti i moduli di logica (`game.c`, `entities.c`, `audio.c`, `assets.c`) in una **libreria statica** chiamata `game1945_core`, mantenendo `src/main.c` separato:

- L'eseguibile del gioco (`game1945`) collega `src/main.c` + `game1945_core`.
- L'eseguibile dei test (`game1945_tests`) collega `tests/` + `game1945_core`.

Questo mi permette di testare direttamente la logica reale del gioco senza duplicare file e senza conflitti tra le due funzioni `main()`, oltre a incorporare il core direttamente negli eseguibili senza dipendenze `.dll`/`.so` esterne a runtime.

### Incapsulamento e visibilità in C

- Tutte le funzioni di supporto interne ai singoli moduli (come `UpdateBackground`, `DrawBackground`, `DrawHUD` o gli helper di disegno dell'atlas) sono dichiarate `static` per garantire *internal linkage* ed evitare inquinamento dello spazio dei nomi globale.
- Le funzioni di sola lettura (come tutte le `Draw*`) accettano puntatori `const` (`const Game *`, `const Player *`, `const Enemy *`, `const Boss *`, `const aiv_vector_t *`) per evitare copie inutili delle struct e garantire a tempo di compilazione l'immutabilità dello stato durante il rendering.

---

## Scelte tecniche principali

### 1. Strutture dati contigue, Pooling esplicito (`aiv_vector_t`) e stato del Boss

Per gestire collezioni dinamiche ad alta frequenza di aggiornamento (proiettili, nemici, particelle, esplosioni, perk, isole e nuvole) ho scelto `aiv_vector_t` (array dinamico contiguo) invece di liste concatenate:

- **Cache locality:** gli elementi sono adiacenti in memoria, rendendo molto più efficienti le scansioni a 60 FPS.
- **Zero allocazioni in gameplay:** ho esteso `aiv_vector` con `aiv_vector_reserve()` e pre-allocato in `InitGame` la capacità dei pool (`128` proiettili, `64` nemici, `256` particelle, `32` esplosioni animate, `16` perk, oltre a isole e nuvole). Il **Boss**, essendo un'entità singola, è invece memorizzato direttamente come `struct Boss` inline dentro `Game`, evitando qualsiasi allocazione dinamica aggiuntiva.
- **Rimozione in $O(1)$:** poiché l'ordine relativo di proiettili, nemici, perk e particelle non è vincolante, uso `aiv_vector_remove_swap()` (copia dell'ultimo elemento nello slot rimosso e decremento di `count`). Nei cicli di update avanzo l'indice `i` solo quando non avviene una rimozione, così da non saltare mai l'elemento appena spostato nello slot corrente, e salvo sempre i campi necessari (es. `deathPos`, `deathType`, `picked`) prima di mutare il vettore per evitare puntatori invalidati.
- **Reset senza deallocazioni:** `ResetGame` richiama `aiv_vector_clear()` (che azzera `count` mantenendo la `capacity` già riservata) e azzera `g->boss`, così il riavvio di una partita è istantaneo e non frammenta lo heap.

### 2. Gestione della memoria e ordine di chiusura (Zero Leak)

Ogni risorsa GPU, audio o heap ha una coppia esplicita `Load*` / `Unload*` e un ciclo di vita deterministico:

- In `src/assets.c`, l'immagine `1945_atlas.png` caricata in RAM con `LoadImage` viene convertita in texture GPU (`LoadTextureFromImage`) e immediatamente liberata dalla RAM con `UnloadImage`. Lo stesso vale per l'immagine ritagliata usata per `SetWindowIcon`.
- In `src/audio.c`, la musica di sottofondo (`LoadMusicStream`) e tutti gli SFX (`LoadSound` / `LoadSoundFromWave`) vengono rilasciati in `UnloadGameAudio`, e il buffer temporaneo della `Wave` procedurale dello sparo viene liberato subito dopo la creazione del `Sound`.
- In `src/main.c`, il buffer di rendering off-screen (`LoadRenderTexture`) e tutte le risorse vengono rilasciati rispettando rigorosamente l'ordine imposto dai contesti OpenGL e miniaudio:
  1. `UnloadRenderTexture(target)` (richiede contesto OpenGL attivo)
  2. `UnloadGameAudio(&game.audio)` (richiede device audio attivo)
  3. `UnloadGameAssets(&game.assets)` (richiede contesto OpenGL attivo)
  4. `DestroyGame(&game)` (libera tutti gli `aiv_vector_t` con `aiv_vector_destroy`)
  5. `CloseAudioDevice()`
  6. `CloseWindow()`

### 3. Rendering off-screen, Sprite Atlas e fallback headless

- **Scaling con `RenderTexture2D`:** in `src/main.c` tutto il gioco viene disegnato in un buffer virtuale `640×480` tra `BeginTextureMode` e `EndTextureMode` (con `DrawGame` privo di chiamate `BeginDrawing`/`EndDrawing` per evitare doppi swap e sfarfallii), poi proiettato sulla finestra scalata con `TEXTURE_FILTER_POINT` e altezza sorgente negativa (`-(float)target.texture.height`) per compensare l'origine Y invertita dei framebuffer OpenGL.
- **Un solo draw source:** tutti gli sprite (incluso il bombardiere del Boss) sono ritagliati tramite `DrawTexturePro` da un'unica texture `1945_atlas.png`, riducendo i cambi di stato OpenGL.
- **Rotazione centrata:** gli sprite dei nemici e del boss nell'atlas puntano verso l'alto, quindi li disegno impostando `origin` al centro dello sprite e applicando una rotazione di $180^\circ$.
- **Prevenzione del texture bleeding e continuità dello sfondo:** i rettangoli sorgente di isole, perk e boss sono stati rifilati rispetto alle linee della griglia dell'atlas per eliminare artefatti sui bordi. Inoltre il mare, le isole e le nuvole coprono l'intera `SCREEN_HEIGHT` con margini di wrap completi, evitando tagli visivi nel menu principale.
- **Modalità headless sicura:** sia `assets` sia `audio` espongono flag di stato (`loaded` / `initialized`) e controllano se il device è attivo. Quando eseguo gli unit test senza finestra né scheda audio, il gioco non va in crash e tutte le funzioni di rendering dispongono comunque di un fallback procedurale.

### 4. Indipendenza dal framerate e collisioni

- Tutti gli spostamenti, i cooldown di fuoco, i timer di invulnerabilità/respawn, la durata del perk `POW`, i pattern del Boss e le animazioni a frame dipendono da `dt = GetFrameTime()` (con clamp a `0.05f` per evitare tunneling durante il trascinamento della finestra).
- La fisica delle collisioni usa rettangoli centrati sulla posizione dell'entità (`GetEntityRect`) testati con `CheckCollisionRecs`. In `UpdateBullets` la risoluzione è divisa in 3 passaggi ordinati (1. movimento e culling fuori schermo, 2. collisione proiettile-proiettile, 3. collisione proiettile-boss/nemico e proiettile-giocatore) per evitare conflitti di indici durante le rimozioni multiple.

---

## Testing

Ho configurato una suite di **14 unit test** con **CLove-Unit** (con `#define CLOVE_IMPLEMENTATION` isolata in `tests/main_test.c` per rispettare la One Definition Rule).

Ogni test in `tests/test_entities.c` è isolato grazie a `CLOVE_SUITE_SETUP` (`InitGame` + `ResetGame`) e `CLOVE_SUITE_TEARDOWN` (`DestroyGame`) e verifica automaticamente:

- Pre-allocazione corretta delle capacità di pooling (`aiv_vector_reserve`) e riutilizzo della memoria senza `realloc` (incluso il pool dei perks).
- Spawn e movimento di proiettili, nemici e particelle.
- Collisioni rettangolari (inclusa la distruzione reciproca proiettile giocatore $\leftrightarrow$ proiettile nemico).
- Raccolta dei 3 perks (`PERK_LIFE`, `PERK_HEAL`, `PERK_WEAPON`) e applicazione dei relativi effetti su vite, energia e timer arma.
- Spawn del **Boss** (stato attivo, fase di ingresso, HP base, wave registrata) e sconfitta tramite proiettili del giocatore con punteggio bonus e drop del `PERK_LIFE`.
- Gestione del danno al giocatore, invulnerabilità, perdita vite, blocco controlli di 3 secondi e transizione a `STATE_GAMEOVER`.
- Pulizia completa dello stato e dei vettori al `ResetGame`.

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

## Compilazione, Test ed Esecuzione

### Requisiti

- Compilatore C99 (es. MinGW-w64 / GCC o Clang)
- **CMake** ($\ge 3.16$) e **Ninja** (o altro generatore compatibile)
- Connessione internet alla prima configurazione (CMake scarica `raylib` e `clove-unit` automaticamente tramite `FetchContent`)

### 1. Compilazione (Debug con Unit Test)

Dalla root del progetto (`game1945/`), configura e compila sia il gioco sia la suite di test:

```powershell
cmake -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTS=ON
cmake --build build
```

### 2. Esecuzione degli Unit Test

Puoi lanciare i test tramite **CTest** (usa `-V` per vedere il dettaglio di tutti i 14 test):

```powershell
ctest --test-dir build --output-on-failure -V
```

Oppure avviare direttamente l'eseguibile della suite CLove-Unit:

```powershell
.\build\game1945_tests.exe
```

### 3. Avvio del gioco

Una volta verificati i test, avvia il gioco:

```powershell
.\build\game1945.exe
```

### Build Release (ottimizzata, pronta per la distribuzione)

```powershell
cmake -B build-release -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTS=OFF
cmake --build build-release
.\build-release\game1945.exe
```

*(CMake copia automaticamente la cartella `assets/` accanto all'eseguibile in fase di `POST_BUILD`, quindi il gioco può essere avviato sia dalla root del progetto sia direttamente dalla cartella di build.)*

---

### Nota per Visual Studio / MSVC (Windows)

Se CMake utilizza il generatore **Visual Studio** (*multi-config*), l'opzione `-DCMAKE_BUILD_TYPE` viene ignorata e gli eseguibili (insieme alla cartella `assets/`) vengono creati nella sottocartella della configurazione scelta (`build/Debug/` o `build/Release/`) anziché direttamente in `build/`.

**Build ed esecuzione in Debug:**
```powershell
cmake -B build -DBUILD_TESTS=ON
cmake --build build --config Debug
.\build\Debug\game1945.exe
```

**Esecuzione degli Unit Test (CTest):**
```powershell
ctest --test-dir build -C Debug --output-on-failure
```

**Build ed esecuzione in Release:**
```powershell
cmake --build build --config Release
.\build\Release\game1945.exe
```

---

## Crediti

- **Sprite Atlas (`1945_atlas.png`):** Ari Feldman (classic 1945 sprite sheet).
- **Librerie:** [raylib](https://www.raylib.com/), [CLove-Unit](https://github.com/fdefelici/clove-unit), `aiv-collections`.
