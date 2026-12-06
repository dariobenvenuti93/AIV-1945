# Checklist Progetto 1945

Elenco aggiornato delle attività ancora aperte rispetto alle specifiche.

---

## 1. Requisiti Obbligatori (Priorità Alta)

### Grafica e Rendering (`1945-assets.zip`)
- [x] Estrarre `1945-assets.zip` nella cartella `assets`
- [x] Creare il modulo `include/assets.h` e `src/assets.c` per caricare e scaricare tutte le risorse
- [x] Sostituire il disegno procedurale con gli **sprite reali**:
  - [x] Player (con animazione eliche/volo)
  - [x] Nemici (caccia, diagonale, zig-zag, bombardiere)
  - [x] Proiettili (giocatore e nemici)
  - [x] Esplosioni animate a frame (al posto delle sole particelle)
  - [x] Sfondo mare a scorrimento verticale continuo (tile)
  - [x] Elementi grafici della barra HUD inferiore (icone vite, badge `1945`)
- [x] Aggiungere le **isole randomizzate** sullo sfondo a scorrimento verticale (usando `aiv_vector_t`)

### Audio 
- [x] Inizializzare e chiudere il dispositivo audio (`InitAudioDevice()` / `CloseAudioDevice()`)
- [x] Caricare e riprodurre la **musica di sottofondo** in loop (`LoadMusicStream` / `UpdateMusicStream`)
- [x] Caricare e riprodurre gli **effetti sonori (FX)**:
  - [x] Sparo giocatore
  - [x] Esplosione nemico
  - [x] Esplosione / perdita vita giocatore

### Gestione Memoria Asset
- [x] Object Pooling
- [x] Verificare che ogni `LoadTexture`, `LoadSound`, `LoadMusicStream` e `LoadImage` abbia il corrispettivo `Unload*` prima di `CloseAudioDevice()` e `CloseWindow()`

---

## 2. Requisiti BONUS (Per il massimo punteggio)

- [x] **Window Icon**: impostare l'icona della finestra con `LoadImage` $\rightarrow$ `SetWindowIcon` $\rightarrow$ `UnloadImage`
- [x] **Splash Screen con Menu grafico**: arricchire `STATE_MENU` con logo/sfondo di `1945`
- [x] **Sprite Atlas**: usare un unico spritesheet/atlas con `DrawTextureRec`/`DrawTexturePro` invece di immagini singole
- [x] **Perks**:
  - [x] Aggiungere `aiv_vector_t perks` (pooling/spawning casuale alla distruzione dei nemici)
  - [x] Perk **Life +1** (aggiunge una vita fino a un tetto massimo)
  - [x] Perk **Special Bullets** (potenzia lo sparo, es. triplo/potenziato, con animazione di sparo dedicata)
  - [x] Aggiungere unit test in `tests/test_entities.c` per la raccolta e gli effetti dei Perks
- [x] **Boss Fight**:
  - [x] Spawn del Boss a fine ondata/soglia punteggio
  - [x] Pattern di movimento e attacco dedicati + barra vita del Boss
  - [x] Aggiungere unit test per danno e sconfitta del Boss

---

## 3. Consegna Finale GitHub

- [x] Eseguire tutta la suite di unit test (`ctest --test-dir build --output-on-failure`) con 100% pass
- [x] Aggiornare `README.md` (descrizione, controlli definitivi, guida sviluppatori, screenshot/GIF)
- [x] Compilare in modalità **Release** (`cmake -B build-release -DCMAKE_BUILD_TYPE=Release && cmake --build build-release --config Release`)
- [x] Creare una **GitHub Release** (es. `v1.0.0`) allegando lo zip con `game1945.exe` + cartella `assets` pronti da giocare
- [x] Registrare il **video dimostrativo** del gameplay completo (menu, gioco, collisioni, perks/boss, game over)
-[x] Condividere video, release zippata e link al github sulla cartella condivisa Google Drive.
---

### Extra

- [x] Aggiungere icona all'eseguibile che viene creato.

---

## Già Completato
- [x] Struttura modulare C99 (`include`, `src/`, `tests/`, `extern/aiv-collections/`)
- [x] Migrazione a `aiv-collections` (`aiv_vector_t` + fix bug di `aiv_dictionary.c`)
- [x] Build automatica con `CMake` + `FetchContent` (`raylib` e `clove-unit`)
- [x] Finestra `640x480` con barra HUD inferiore (Vite, Energia, Score, Wave)
- [x] Sistema **Vite + Energia** con respawn, **blocco controlli 3 secondi** e **blink**
- [x] Collisioni rettangolari (`CheckCollisionRecs`), inclusa **Enemy Bullet $\leftrightarrow$ Player Bullet**
- [x] Movimenti nemici (dritto, diagonale, zig-zag, bombardiere)
- [x] Bonus **Menu Selection** (`PLAY` / `EXIT`) e **Game Over Screen**
- [x] Suite iniziale di 9 unit test con `clove-unit` + audit memoria zero-leak