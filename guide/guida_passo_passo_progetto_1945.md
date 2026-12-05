# Guida Passo Passo: Costruire 1945 in C + raylib + aiv-collections

Questa guida segue un ordine **bottom-up** (dalle fondamenta fino all'eseguibile e ai test), così ogni file che scrivi poggia su qualcosa che hai già capito e costruito.

---

## Step 1 — Struttura delle cartelle e Git
Prima di scrivere codice C, prepara l'albero del repository. Separare header, sorgenti, librerie esterne e test rende `CMake` pulito e professionale.

1. Crea le cartelle:
   ```bash
   mkdir -p game1945/{assets,extern/aiv-collections,include,src,tests}
   cd game1945
   git init
   ```
2. Crea un file `.gitignore` nella root con almeno:
   ```text
   build/
   *.o
   *.exe
   .DS_Store
   ```
   **Perché:** la cartella `build/` contiene file generati da CMake e binari compilati che non vanno mai caricati su GitHub.

---

## Step 2 — Le strutture dati (`extern/aiv-collections/`)
Copia i tuoi file di `aiv-collections` (`aiv_vector.h/.c`, `aiv_list.h/.c`, `aiv_dictionary.h/.c`) dentro `extern/aiv-collections/`.

### Cosa imparare mentre rivedi `aiv_vector.h` e `aiv_vector.c`
- **Genericità con `void*`:** il vettore non sa se contiene `Bullet` o `Enemy`; conosce solo `item_size` (quanti byte occupa un elemento).
- **Aritmetica in byte:** per calcolare l'indirizzo dell'elemento `index`, si converte `items` in `uint8_t*` (1 byte) e si somma `index * item_size`.
- **`realloc` sicuro:** salva sempre il risultato in un puntatore temporaneo (`void *new_items = realloc(...)`) prima di sovrascrivere `vec->items`, così eviti memory leak se l'allocazione fallisce.
- **Rimozione in $O(1)$ (`aiv_vector_remove_swap`):** in un gioco non importa l'ordine dei proiettili. Invece di spostare tutti gli elementi successivi a sinistra ($O(n)$), si copia l'**ultimo** elemento sopra quello da eliminare e si decrementa `count`.
- **Reset veloce (`aiv_vector_clear`):** azzera solo `count = 0` mantenendo la `capacity` già allocata, così al riavvio della partita non devi fare nuove `malloc`.

> **Mini-esercizio:** prima di usare `aiv_dictionary.c`, correggi il bug su `node->key = malloc(sizeof(key_size));` sostituendolo con `malloc(key_size);` (altrimenti allochi sempre `sizeof(size_t)` = 8 byte invece della lunghezza reale della chiave!).

---

## Step 3 — Il Build System (`CMakeLists.txt`)
Scrivi `CMakeLists.txt` nella root del progetto.

### Cosa imparare mentre lo scrivi
- **`FetchContent`:** scarica automaticamente `raylib` e `clove-unit` da GitHub, così chiunque cloni il repo può compilare con due comandi.
- **Architettura a 3 target:**
  1. `aiv_collections` (libreria statica): compila `aiv_vector.c`, `aiv_list.c`, `aiv_dictionary.c`.
  2. `game1945_core` (libreria statica): compila `src/game.c` e `src/entities.c` e li collega a `raylib` e `aiv_collections`.
  3. `game1945` (eseguibile del gioco) e `game1945_tests` (eseguibile dei test): entrambi si collegano a `game1945_core`.
- **Perché `game1945_core` è fondamentale:** ti evita di compilare due volte gli stessi `.c` e permette agli unit test di chiamare `InitGame`, `SpawnBullet`, `UpdateBullets` senza avere conflitti con il `main()` del gioco.

---

## Step 4 — Il contratto dei dati (`include/game.h`)
Prima di scrivere qualsiasi logica, definisci **quali dati esistono** nel gioco.

### Cosa scrivere in `include/game.h`
1. **Include guard:** `#ifndef GAME_H` / `#define GAME_H` / `#endif` per impedire ridefinizioni quando più `.c` includono questo header.
2. **Costanti:** `SCREEN_WIDTH`, `SCREEN_HEIGHT`, `PLAYER_SPEED`, `PLAYER_FIRE_RATE`, `PLAYER_RADIUS`.
3. **Enum:**
   - `GameState` (`STATE_MENU`, `STATE_PLAYING`, `STATE_GAMEOVER`) per la macchina a stati.
   - `EnemyType` (`ENEMY_FIGHTER`, `ENEMY_ZIGZAG`, `ENEMY_BOMBER`).
4. **Struct delle entità:** `Player`, `Bullet`, `Enemy`, `Particle`, `Cloud`.
5. **Struct principale `Game`:** raccoglie lo stato, il `Player`, i contatori (`score`, `highScore`, `wave`, `spawnTimer`, `seaScroll`) e i quattro `aiv_vector_t` (`bullets`, `enemies`, `particles`, `clouds`).
6. **Prototipi pubblici:** `InitGame`, `ResetGame`, `UpdateGame`, `DrawGame`, `DestroyGame`.

> **Regola d'oro:** mai definire variabili globali o corpi di funzione qui dentro; solo tipi, `#define` e prototipi.

---

## Step 5 — L'interfaccia delle entità (`include/entities.h`)
Dichiara le funzioni dedicate alle entità, dividendole mentalmente in tre gruppi:

1. **Spawn (creazione):** `SpawnBullet`, `SpawnExplosion`, `SpawnEnemy` — aggiungono struct ai `aiv_vector_t` tramite `aiv_vector_add`.
2. **Update (logica):** `UpdatePlayer`, `UpdateEnemies`, `UpdateBullets`, `UpdateParticles` — ricevono puntatori mutabili (`Game *g` o `aiv_vector_t *`) e `float dt`.
3. **Draw (rendering):** `DrawPlayer`, `DrawEnemy`, `DrawBullets`, `DrawParticles` — ricevono **puntatori `const`** (`const Player *p`, `const aiv_vector_t *bullets`) per evitare copie e garantire che il disegno non modifichi mai lo stato del gioco.

---

## Step 6 — La logica delle entità (`src/entities.c`)
Questo è il file più ricco di logica C pratica. Scrivine una funzione alla volta:

1. **Funzioni `Spawn*`:** crea una struct locale (usando designated initializers C99 come `.pos = pos`) e passane l'indirizzo a `aiv_vector_add`.
2. **`UpdatePlayer`:**
   - Leggi input con `IsKeyDown`.
   - Normalizza il movimento diagonale moltiplicando per `0.7071f` ($\approx 1/\sqrt{2}$) così l'aereo non va più veloce in diagonale.
   - Applica il *clamp* ai bordi dello schermo.
   - Gestisci `fireCooldown` e `invulnTimer` sottraendo `dt`.
3. **`UpdateEnemies`, `UpdateBullets`, `UpdateParticles`:**
   - **Attenzione al ciclo con `aiv_vector_remove_swap`!** Usa un ciclo `while (i < vec.count)` invece di `for`:
     ```c
     size_t i = 0;
     while (i < vec.count) {
         if (da_rimuovere) {
             aiv_vector_remove_swap(&vec, i);
             continue; /* NON incrementare i: al posto i ora c'è l'ex ultimo elemento! */
         }
         i++;
     }
     ```
   - Usa `sinf()` e `atan2f()` (con suffisso `f` per restare in `float`).
   - Usa `CheckCollisionCircles` di raylib per colpire nemici e giocatore.
4. **Funzioni `Draw*`:** inizia con le forme geometriche di raylib (`DrawRectangle`, `DrawTriangle`, `DrawCircleV`) per testare subito il gameplay; in un secondo momento sostituirai solo queste 4 funzioni con `DrawTexturePro` usando `1945-assets.zip`.

---

## Step 7 — Stato di gioco, sfondo e HUD (`src/game.c`)
Collega tutto insieme in `src/game.c`.

### Cosa imparare mentre lo scrivi
- **Incapsulamento con `static`:** dichiara `static void InitClouds(...)`, `UpdateBackground(...)`, `DrawBackground(...)` e `DrawHUD(...)` così restano private dentro `game.c`.
- **Ciclo di vita della memoria:**
  - `InitGame`: azzera `Game` con `memset(g, 0, sizeof(*g))` e chiama `aiv_vector_init` per ogni vettore.
  - `ResetGame`: svuota i vettori con `aiv_vector_clear` e reinizializza `Player`, `score = 0`, `wave = 1`.
  - `DestroyGame`: libera tutto lo heap con `aiv_vector_destroy` prima di chiudere il programma.
- **Macchina a stati (`switch`):** in `UpdateGame` gestisci `STATE_MENU`, `STATE_PLAYING` e `STATE_GAMEOVER`, ricordando sempre `break;` alla fine di ogni `case`.
- **HUD sicuro:** usa `snprintf(buf, sizeof(buf), "SCORE: %06d", g->score)` per evitare buffer overflow e cast `(float)g->player.hp / (float)g->player.maxHp` per evitare la divisione intera.

---

## Step 8 — L'entry point (`src/main.c`)
Grazie alla separazione dei moduli, `src/main.c` diventa di appena ~25 righe:
1. `InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "1945 - C + raylib");`
2. `SetTargetFPS(60);`
3. `InitGame(&game);`
4. Game loop: `while (!WindowShouldClose()) { UpdateGame(&game, GetFrameTime()); DrawGame(&game); }`
5. Pulizia finale: `DestroyGame(&game); CloseWindow();`

### Verifica intermedia
Compila e lancia il gioco per vedere il primo risultato funzionante:
```bash
cmake -B build
cmake --build build
./build/game1945
```

---

## Step 9 — Gli Unit Test (`tests/main_test.c` e `tests/test_entities.c`)
Ora verifica automaticamente la logica senza aprire finestre grafiche:

1. **`tests/main_test.c`:** contiene solo `#define CLOVE_IMPLEMENTATION`, `#include "clove-unit.h"` e `CLOVE_RUNNER()`.
2. **`tests/test_entities.c`:**
   - `CLOVE_SUITE_SETUP()` chiama `InitGame` e `ResetGame` prima di ogni test.
   - `CLOVE_SUITE_TEARDOWN()` chiama `DestroyGame` dopo ogni test (così anche i test non hanno memory leak).
   - Scrivi test mirati: stato iniziale dopo `ResetGame`, aggiunta con `SpawnBullet`, rimozione fuori schermo in `UpdateBullets`, danno/distruzione nemico + punteggio, scadenza particelle.
3. Esegui i test:
   ```bash
   ctest --test-dir build --output-on-failure
   ```

---

## Step 10 — Completamento per la consegna AIV
Una volta che il gioco gira e tutti i test sono verdi:
1. **Asset (`1945-assets.zip`):** estrai immagini e suoni in `assets/`, aggiungi un modulo `assets.h/.c` (magari usando `aiv_dictionary_t` come cache!) e sostituisci il disegno procedurale in `DrawPlayer`/`DrawEnemy`/`DrawBackground`.
2. **Documentazione:** aggiorna il `README.md` con screenshot e istruzioni finali.
3. **GitHub:** fai commit piccoli e frequenti (uno per step!), crea una **Release** con i binari compilati e registra il video dimostrativo.