# Guida Operativa a Mano: Progetto 1945 (Step 1 e Step 3–10)

Questa guida completa il percorso iniziato in `guida_step2_aiv_collections.md`. Ogni step ti mostra **cosa scrivere a mano**, **perché funziona così in C**, come verificarlo da terminale e quando fare `git commit`.

---

## Step 1 — Struttura delle cartelle, Git e `.gitignore`

### 1. Crea l'albero del progetto
Apri il terminale nella cartella in cui tieni i tuoi progetti e crea subito la struttura pulita:

**Linux / macOS / Git Bash:**
```bash
mkdir -p game1945/assets game1945/extern/aiv-collections game1945/include game1945/src game1945/tests
cd game1945
git init
```

**Windows (PowerShell):**
```powershell
New-Item -ItemType Directory -Force -Path game1945\assets, game1945\extern\aiv-collections, game1945\include, game1945\src, game1945\tests
Set-Location game1945
git init
```

### 2. Crea `.gitignore` nella root (`game1945/.gitignore`)
Apri un file chiamato `.gitignore` e scrivi:
```gitignore
build/
cmake-build-*/
*.o
*.obj
*.exe
.DS_Store
.vscode/
```
**Perché:** la cartella `build/` conterrà `raylib` scaricato, i file oggetto `.o` e gli eseguibili. Caricarli su GitHub sporca il repository e causa conflitti tra sistemi operativi diversi.

### 3. Primo commit
```bash
git add .gitignore
git commit -m "Step 1: struttura cartelle e .gitignore"
```

---

## Step 2 — `aiv-collections`
> Segui tutti i passaggi dettagliati già presenti in **`guida_step2_aiv_collections.md`** (copia in `extern/aiv-collections/`, aggiunta di `aiv_vector_remove_swap` e `aiv_vector_clear`, fix dei due bug in `aiv_dictionary.c` e compilazione di prova con `gcc -c`).

---

## Step 3 — Automatizzare la build (`CMakeLists.txt`)

Crea `CMakeLists.txt` nella root `game1945/` e costruiscilo in 5 blocchi logici.

### Blocco 1: Intestazione e standard C99
```cmake
cmake_minimum_required(VERSION 3.16)
project(game1945 C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

include(FetchContent)
```
**Cosa stai imparando:** `CMAKE_C_EXTENSIONS OFF` forza lo standard puro (`-std=c99`), così eviti di usare per sbaglio estensioni proprietarie di GCC che poi non compilano su MSVC o Clang.

### Blocco 2: Scaricamento automatico di `raylib` e `clove-unit`
```cmake
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES    OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG        5.5
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(raylib)

FetchContent_Declare(
    clove_unit
    GIT_REPOSITORY https://github.com/fdefelici/clove-unit.git
    GIT_TAG        master
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(clove_unit)
```
**Perché `GIT_SHALLOW TRUE`:** scarica solo l'ultimo commit invece dell'intera storia Git, velocizzando moltissimo la prima configurazione.

### Blocco 3: Le due librerie statiche (`aiv_collections` e `game1945_core`)
```cmake
add_library(aiv_collections STATIC
    extern/aiv-collections/aiv_vector.c
    extern/aiv-collections/aiv_list.c
    extern/aiv-collections/aiv_dictionary.c
)
target_include_directories(aiv_collections PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/extern/aiv-collections
)

add_library(game1945_core STATIC
    src/game.c
    src/entities.c
)
target_include_directories(game1945_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(game1945_core PUBLIC
    raylib
    aiv_collections
)

if (UNIX AND NOT APPLE)
    target_link_libraries(game1945_core PUBLIC m)
endif()

if (MSVC)
    target_compile_options(game1945_core PRIVATE /W4)
else()
    target_compile_options(game1945_core PRIVATE -Wall -Wextra -Wpedantic)
endif()
```
**Perché separare `game1945_core` dal `main.c`?**
Se compilassi `game.c` ed `entities.c` direttamente dentro l'eseguibile `game1945`, poi i test non potrebbero riutilizzarli senza duplicare la compilazione o scontrarsi con la funzione `main()` del gioco. Con una libreria statica, sia il gioco sia i test fanno link contro lo stesso core.

### Blocco 4 e 5: Eseguibile del gioco, copia degli asset e Unit Test
```cmake
add_executable(game1945
    src/main.c
)
target_link_libraries(game1945 PRIVATE game1945_core)

if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets")
    add_custom_command(TARGET game1945 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:game1945>/assets"
    )
endif()

option(BUILD_TESTS "Compila gli unit test con clove-unit" ON)

if (BUILD_TESTS)
    enable_testing()

    add_executable(game1945_tests
        tests/main_test.c
        tests/test_entities.c
    )
    target_include_directories(game1945_tests PRIVATE
        ${clove_unit_SOURCE_DIR}
    )
    target_link_libraries(game1945_tests PRIVATE
        game1945_core
    )

    add_test(NAME Game1945UnitTests COMMAND game1945_tests)
endif()
```
> **Nota:** lanceremo `cmake -B build` allo Step 8 (quando esisteranno tutti i file `.c` elencati qui). Intanto fai commit:
```bash
git add CMakeLists.txt
git commit -m "Step 3: configurazione CMake con raylib, aiv-collections e clove-unit"
```

---

## Step 4 — Il contratto dei dati (`include/game.h`)

Crea `include/game.h`. Questo file non contiene codice eseguibile: descrive **la forma dei dati** e **l'interfaccia pubblica** del gioco.

### 1. Include guard, dipendenze e costanti
```c
#ifndef GAME_H
#define GAME_H

#include "raylib.h"
#include "aiv_vector.h"
#include <stdbool.h>

#define SCREEN_WIDTH       600
#define SCREEN_HEIGHT      800
#define INITIAL_CLOUDS     10

#define PLAYER_SPEED       320.0f
#define PLAYER_FIRE_RATE   0.14f
#define PLAYER_RADIUS      16.0f
```
**Ricorda dai quiz:** mettiamo il suffisso `f` sui decimali (`320.0f`) perché raylib lavora in `float`, non in `double`.

### 2. Enum degli stati e dei tipi di nemici
```c
typedef enum {
    STATE_MENU = 0,
    STATE_PLAYING,
    STATE_GAMEOVER
} GameState;

typedef enum {
    ENEMY_FIGHTER = 0,
    ENEMY_ZIGZAG,
    ENEMY_BOMBER
} EnemyType;
```

### 3. Le struct delle entità e la struct `Game`
```c
typedef struct {
    Vector2 pos;
    int hp;
    int maxHp;
    float fireCooldown;
    float invulnTimer;
    float propAnim;
} Player;

typedef struct {
    Vector2 pos;
    Vector2 vel;
    float radius;
    bool fromPlayer;
} Bullet;

typedef struct {
    Vector2 pos;
    Vector2 vel;
    float baseX;
    float age;
    float radius;
    int hp;
    int maxHp;
    float fireTimer;
    EnemyType type;
} Enemy;

typedef struct {
    Vector2 pos;
    Vector2 vel;
    float life;
    float maxLife;
    float size;
    Color color;
} Particle;

typedef struct {
    Vector2 pos;
    float speed;
    float scale;
    float alpha;
} Cloud;

typedef struct {
    GameState state;
    Player player;

    aiv_vector_t bullets;   /* Bullet */
    aiv_vector_t enemies;   /* Enemy */
    aiv_vector_t particles; /* Particle */
    aiv_vector_t clouds;    /* Cloud */

    int score;
    int highScore;
    int wave;
    float spawnTimer;
    float seaScroll;
} Game;
```
**Cosa stai imparando:** nessuna variabile globale! Tutto lo stato del gioco vive dentro un'unica struct `Game`, che passeremo per puntatore (`Game *g`). Questo rende facilissimo testare il gioco negli unit test (Step 9).

### 4. Prototipi pubblici e chiusura della guard
```c
void InitGame(Game *g);
void ResetGame(Game *g);
void UpdateGame(Game *g, float dt);
void DrawGame(const Game *g);
void DestroyGame(Game *g);

#endif /* GAME_H */
```
Commit:
```bash
git add include/game.h
git commit -m "Step 4: definizione tipi, struct e interfaccia in game.h"
```

---

## Step 5 — L'interfaccia delle entità (`include/entities.h`)

Crea `include/entities.h` e dividilo mentalmente in 3 blocchi (Spawn, Update, Draw):

```c
#ifndef ENTITIES_H
#define ENTITIES_H

#include "game.h"

/* 1. Spawn: aggiungono elementi ai vettori */
void SpawnBullet(aiv_vector_t *bullets, Vector2 pos, Vector2 vel, float radius, bool fromPlayer);
void SpawnExplosion(aiv_vector_t *particles, Vector2 pos, Color baseColor, int amount);
void SpawnEnemy(Game *g);

/* 2. Update: modificano lo stato di gioco */
void UpdatePlayer(Game *g, float dt);
void UpdateEnemies(Game *g, float dt);
void UpdateBullets(Game *g, float dt);
void UpdateParticles(aiv_vector_t *particles, float dt);

/* 3. Draw: sola lettura (const pointer!) */
void DrawPlayer(const Player *p);
void DrawEnemy(const Enemy *e);
void DrawBullets(const aiv_vector_t *bullets);
void DrawParticles(const aiv_vector_t *particles);

#endif /* ENTITIES_H */
```
**Regola chiave:** nota come tutte le `Draw*` prendono `const ... *`. Se per errore scrivessi `p->hp = 0;` dentro `DrawPlayer`, il compilatore ti fermerebbe subito.

Commit:
```bash
git add include/entities.h
git commit -m "Step 5: dichiarazioni entita in entities.h"
```

---

## Step 6 — Scrivere la logica delle entità (`src/entities.c`)

Crea `src/entities.c`. È il file più lungo: scrivilo un blocco alla volta capendo bene ogni dettaglio.

### 6A. Include e funzioni di Spawn
```c
#include "entities.h"
#include <math.h>

void SpawnBullet(aiv_vector_t *bullets, Vector2 pos, Vector2 vel, float radius, bool fromPlayer) {
    Bullet b = {
        .pos = pos,
        .vel = vel,
        .radius = radius,
        .fromPlayer = fromPlayer
    };
    aiv_vector_add(bullets, &b);
}

void SpawnExplosion(aiv_vector_t *particles, Vector2 pos, Color baseColor, int amount) {
    for (int i = 0; i < amount; i++) {
        float angle = (float)GetRandomValue(0, 359) * DEG2RAD;
        float speed = (float)GetRandomValue(45, 220);
        float life  = (float)GetRandomValue(25, 65) / 100.0f;

        Particle pt = {
            .pos = pos,
            .vel = (Vector2){ cosf(angle) * speed, sinf(angle) * speed },
            .life = life,
            .maxLife = life,
            .size = (float)GetRandomValue(3, 8),
            .color = baseColor
        };
        aiv_vector_add(particles, &pt);
    }
}
```
**Perché `b` e `pt` locali sullo stack funzionano con `aiv_vector_add`?**
Perché `aiv_vector_add` usa `memcpy` per **copiare** i byte della struct dentro lo heap del vettore. Quindi quando `b` sparisce al `return`, la sua copia nel vettore resta viva!

Ora aggiungi `SpawnEnemy` usando `switch` (ricordando sempre `break;` per evitare il *fall-through*):
```c
void SpawnEnemy(Game *g) {
    int roll = GetRandomValue(0, 99);
    EnemyType type = ENEMY_FIGHTER;

    if (roll > 80 && g->wave >= 2) {
        type = ENEMY_BOMBER;
    } else if (roll > 45) {
        type = ENEMY_ZIGZAG;
    }

    float startX = (float)GetRandomValue(50, SCREEN_WIDTH - 50);
    Enemy e = { 0 };
    e.pos = (Vector2){ startX, -40.0f };
    e.baseX = startX;
    e.type = type;

    switch (type) {
        case ENEMY_FIGHTER:
            e.vel = (Vector2){ 0.0f, 165.0f + g->wave * 10.0f };
            e.radius = 16.0f;
            e.maxHp = 20;
            e.fireTimer = (float)GetRandomValue(9, 18) / 10.0f;
            break;

        case ENEMY_ZIGZAG:
            e.vel = (Vector2){ 0.0f, 125.0f + g->wave * 8.0f };
            e.radius = 17.0f;
            e.maxHp = 30;
            e.fireTimer = (float)GetRandomValue(10, 20) / 10.0f;
            break;

        case ENEMY_BOMBER:
            e.vel = (Vector2){ 0.0f, 75.0f + g->wave * 4.0f };
            e.radius = 28.0f;
            e.maxHp = 90 + g->wave * 15;
            e.fireTimer = 1.4f;
            break;

        default:
            break;
    }

    e.hp = e.maxHp;
    aiv_vector_add(&g->enemies, &e);
}
```

### 6B. `UpdatePlayer`
```c
void UpdatePlayer(Game *g, float dt) {
    Player *p = &g->player;

    Vector2 dir = { 0.0f, 0.0f };
    if (IsKeyDown(KEY_LEFT)  || IsKeyDown(KEY_A)) dir.x -= 1.0f;
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) dir.x += 1.0f;
    if (IsKeyDown(KEY_UP)    || IsKeyDown(KEY_W)) dir.y -= 1.0f;
    if (IsKeyDown(KEY_DOWN)  || IsKeyDown(KEY_S)) dir.y += 1.0f;

    /* Normalizzazione diagonale: 1 / sqrt(2) ~= 0.7071 */
    if (dir.x != 0.0f && dir.y != 0.0f) {
        dir.x *= 0.7071f;
        dir.y *= 0.7071f;
    }

    p->pos.x += dir.x * PLAYER_SPEED * dt;
    p->pos.y += dir.y * PLAYER_SPEED * dt;

    /* Clamp dentro la finestra */
    if (p->pos.x < 24.0f) p->pos.x = 24.0f;
    if (p->pos.x > SCREEN_WIDTH - 24.0f) p->pos.x = SCREEN_WIDTH - 24.0f;
    if (p->pos.y < 40.0f) p->pos.y = 40.0f;
    if (p->pos.y > SCREEN_HEIGHT - 30.0f) p->pos.y = SCREEN_HEIGHT - 30.0f;

    if (p->fireCooldown > 0.0f) p->fireCooldown -= dt;
    if (p->invulnTimer > 0.0f)  p->invulnTimer -= dt;
    p->propAnim += 30.0f * dt;

    if ((IsKeyDown(KEY_SPACE) || IsKeyDown(KEY_Z)) && p->fireCooldown <= 0.0f) {
        Vector2 leftGun  = { p->pos.x - 11.0f, p->pos.y - 16.0f };
        Vector2 rightGun = { p->pos.x + 11.0f, p->pos.y - 16.0f };
        Vector2 vel      = { 0.0f, -640.0f };

        SpawnBullet(&g->bullets, leftGun, vel, 4.0f, true);
        SpawnBullet(&g->bullets, rightGun, vel, 4.0f, true);
        p->fireCooldown = PLAYER_FIRE_RATE;
    }
}
```
**Perché moltiplichiamo per `0.7071f`?** Senza questo fattore, muovendoti in diagonale (es. `W + D`) la velocità risultante sarebbe $\sqrt{1^2 + 1^2} = \sqrt{2} \approx 1.414$ volte più veloce!

### 6C. `UpdateEnemies`, `UpdateBullets` e `UpdateParticles`
Qui impari **due trappole classiche del C con i vettori dinamici**:
1. Quando rimuovi un elemento con `aiv_vector_remove_swap(&vec, i)`, al posto `i` arriva l'ex ultimo elemento: quindi devi fare `continue` **senza incrementare `i`**, altrimenti salti un elemento!
2. **Copia i dati prima di rimuovere!** Se `b` punta al proiettile all'indice `i` e chiami `aiv_vector_remove_swap(&g->bullets, i)`, la memoria puntata da `b` viene subito sovrascritta. Per questo salviamo `Vector2 hitPos = b->pos;` *prima* di rimuovere.

```c
void UpdateEnemies(Game *g, float dt) {
    g->spawnTimer -= dt;
    if (g->spawnTimer <= 0.0f) {
        SpawnEnemy(g);
        float baseDelay = 1.25f - (g->wave * 0.08f);
        if (baseDelay < 0.35f) baseDelay = 0.35f;
        g->spawnTimer = baseDelay;
    }

    size_t i = 0;
    while (i < g->enemies.count) {
        Enemy *e = (Enemy *)aiv_vector_at(&g->enemies, i);

        e->age += dt;
        e->pos.y += e->vel.y * dt;

        if (e->type == ENEMY_ZIGZAG) {
            e->pos.x = e->baseX + sinf(e->age * 3.5f) * 75.0f;
        } else {
            e->pos.x += e->vel.x * dt;
        }

        if (e->pos.y > SCREEN_HEIGHT + 50.0f) {
            aiv_vector_remove_swap(&g->enemies, i);
            continue;
        }

        e->fireTimer -= dt;
        if (e->fireTimer <= 0.0f && e->pos.y > 0.0f && e->pos.y < SCREEN_HEIGHT - 160.0f) {
            if (e->type == ENEMY_BOMBER) {
                SpawnBullet(&g->bullets, e->pos, (Vector2){ -80.0f, 240.0f }, 5.0f, false);
                SpawnBullet(&g->bullets, e->pos, (Vector2){   0.0f, 260.0f }, 5.0f, false);
                SpawnBullet(&g->bullets, e->pos, (Vector2){  80.0f, 240.0f }, 5.0f, false);
                e->fireTimer = 1.9f;
            } else {
                float dx = g->player.pos.x - e->pos.x;
                float dy = g->player.pos.y - e->pos.y;
                float angle = atan2f(dy, dx);
                Vector2 vel = { cosf(angle) * 260.0f, sinf(angle) * 260.0f };
                SpawnBullet(&g->bullets, e->pos, vel, 4.5f, false);
                e->fireTimer = 1.6f;
            }
        }

        if (g->player.invulnTimer <= 0.0f &&
            CheckCollisionCircles(e->pos, e->radius, g->player.pos, PLAYER_RADIUS)) {
            g->player.hp -= 25;
            g->player.invulnTimer = 1.0f;
            e->hp -= 40;
            SpawnExplosion(&g->particles, g->player.pos, ORANGE, 18);

            if (e->hp <= 0) {
                Vector2 deathPos = e->pos; /* Salva PRIMA di remove_swap! */
                aiv_vector_remove_swap(&g->enemies, i);
                SpawnExplosion(&g->particles, deathPos, RED, 24);
                continue;
            }
        }

        i++;
    }
}

void UpdateBullets(Game *g, float dt) {
    size_t i = 0;
    while (i < g->bullets.count) {
        Bullet *b = (Bullet *)aiv_vector_at(&g->bullets, i);

        b->pos.x += b->vel.x * dt;
        b->pos.y += b->vel.y * dt;

        if (b->pos.x < -20.0f || b->pos.x > SCREEN_WIDTH + 20.0f ||
            b->pos.y < -20.0f || b->pos.y > SCREEN_HEIGHT + 20.0f) {
            aiv_vector_remove_swap(&g->bullets, i);
            continue;
        }

        bool bulletRemoved = false;

        if (b->fromPlayer) {
            for (size_t j = 0; j < g->enemies.count; j++) {
                Enemy *e = (Enemy *)aiv_vector_at(&g->enemies, j);

                if (CheckCollisionCircles(b->pos, b->radius, e->pos, e->radius)) {
                    Vector2 hitPos = b->pos;
                    aiv_vector_remove_swap(&g->bullets, i);
                    bulletRemoved = true;

                    e->hp -= 10;
                    SpawnExplosion(&g->particles, hitPos, YELLOW, 5);

                    if (e->hp <= 0) {
                        Vector2 deathPos = e->pos;
                        EnemyType deathType = e->type;
                        aiv_vector_remove_swap(&g->enemies, j);

                        int pts = (deathType == ENEMY_BOMBER) ? 300 : ((deathType == ENEMY_ZIGZAG) ? 150 : 100);
                        g->score += pts;
                        if (g->score > g->highScore) g->highScore = g->score;
                        g->wave = 1 + (g->score / 1000);
                        SpawnExplosion(&g->particles, deathPos, ORANGE, 22);
                    }
                    break;
                }
            }
        } else {
            if (g->player.invulnTimer <= 0.0f &&
                CheckCollisionCircles(b->pos, b->radius, g->player.pos, PLAYER_RADIUS)) {
                Vector2 hitPos = b->pos;
                aiv_vector_remove_swap(&g->bullets, i);
                bulletRemoved = true;

                g->player.hp -= 15;
                g->player.invulnTimer = 0.7f;
                SpawnExplosion(&g->particles, hitPos, RED, 14);
            }
        }

        if (!bulletRemoved) i++;
    }
}

void UpdateParticles(aiv_vector_t *particles, float dt) {
    size_t i = 0;
    while (i < particles->count) {
        Particle *pt = (Particle *)aiv_vector_at(particles, i);

        pt->life -= dt;
        if (pt->life <= 0.0f) {
            aiv_vector_remove_swap(particles, i);
            continue;
        }

        pt->pos.x += pt->vel.x * dt;
        pt->pos.y += pt->vel.y * dt;
        pt->vel.x *= 0.96f;
        pt->vel.y *= 0.96f;
        i++;
    }
}
```

### 6D. Funzioni di Rendering (`Draw*`)
Aggiungi in fondo a `src/entities.c` le 4 funzioni di disegno procedurale (che allo Step 10 potrai rimpiazzare con gli sprite di `1945-assets.zip` senza toccare la logica di gioco):
```c
void DrawPlayer(const Player *p) {
    /* Lampeggio durante i frame di invulnerabilità */
    if (p->invulnTimer > 0.0f && ((int)(p->invulnTimer * 16.0f) % 2 == 0)) return;

    float x = p->pos.x, y = p->pos.y;
    DrawRectangle((int)x - 18, (int)y + 18, 36, 10, Fade(BLACK, 0.25f));
    DrawRectangle((int)x - 24, (int)y - 4,  48, 10, (Color){ 195, 210, 225, 255 });
    DrawRectangle((int)x - 13, (int)y - 16, 5,  32, (Color){ 170, 185, 200, 255 });
    DrawRectangle((int)x + 8,  (int)y - 16, 5,  32, (Color){ 170, 185, 200, 255 });
    DrawRectangle((int)x - 14, (int)y + 13, 28, 4,  (Color){ 150, 165, 180, 255 });
    DrawRectangle((int)x - 5,  (int)y - 20, 10, 24, (Color){ 220, 230, 240, 255 });
    DrawRectangle((int)x - 3,  (int)y - 12, 6,  10, (Color){ 60,  180, 255, 255 });

    float propW = 4.0f + fabsf(sinf(p->propAnim)) * 6.0f;
    DrawLineEx((Vector2){ x - 11.0f - propW, y - 18.0f }, (Vector2){ x - 11.0f + propW, y - 18.0f }, 2.0f, LIGHTGRAY);
    DrawLineEx((Vector2){ x + 11.0f - propW, y - 18.0f }, (Vector2){ x + 11.0f + propW, y - 18.0f }, 2.0f, LIGHTGRAY);
}

void DrawEnemy(const Enemy *e) {
    float x = e->pos.x, y = e->pos.y;
    switch (e->type) {
        case ENEMY_FIGHTER:
            DrawRectangle((int)x - 18, (int)y - 4,  36, 8,  (Color){ 190, 55, 55, 255 });
            DrawRectangle((int)x - 4,  (int)y - 16, 8,  30, (Color){ 150, 35, 35, 255 });
            DrawCircle((int)x, (int)y + 2, 3.5f, YELLOW);
            break;

        case ENEMY_ZIGZAG:
            DrawTriangle(
                (Vector2){ x, y + 18.0f },
                (Vector2){ x + 20.0f, y - 12.0f },
                (Vector2){ x - 20.0f, y - 12.0f },
                (Color){ 75, 165, 85, 255 }
            );
            break;

        case ENEMY_BOMBER: {
            DrawRectangle((int)x - 34, (int)y - 8,  68, 16, (Color){ 95, 105, 90, 255 });
            DrawRectangle((int)x - 8,  (int)y - 26, 16, 50, (Color){ 75, 85, 70, 255 });
            /* Cast esplicito a float per evitare la divisione intera! */
            float ratio = (float)e->hp / (float)e->maxHp;
            DrawRectangle((int)x - 26, (int)y - 36, 52, 5, DARKGRAY);
            DrawRectangle((int)x - 26, (int)y - 36, (int)(52.0f * ratio), 5, RED);
            break;
        }
        default: break;
    }
}

void DrawBullets(const aiv_vector_t *bullets) {
    for (size_t i = 0; i < bullets->count; i++) {
        const Bullet *b = (const Bullet *)aiv_vector_at(bullets, i);
        if (b->fromPlayer) {
            DrawRectangle((int)b->pos.x - 2, (int)b->pos.y - 8, 4, 14, YELLOW);
        } else {
            DrawCircleV(b->pos, b->radius, ORANGE);
        }
    }
}

void DrawParticles(const aiv_vector_t *particles) {
    for (size_t i = 0; i < particles->count; i++) {
        const Particle *pt = (const Particle *)aiv_vector_at(particles, i);
        float alpha = pt->life / pt->maxLife;
        DrawCircleV(pt->pos, pt->size * alpha, Fade(pt->color, alpha));
    }
}
```

Commit:
```bash
git add src/entities.c
git commit -m "Step 6: logica di spawn, update, collisioni e rendering entita"
```

---

## Step 7 — Stato di gioco, sfondo e HUD (`src/game.c`)

Crea `src/game.c` in 3 parti ordinate.

### 7A. Helper privati (`static`) per sfondo e HUD
```c
#include "game.h"
#include "entities.h"
#include <stdio.h>
#include <string.h>

static void InitClouds(aiv_vector_t *clouds, int count) {
    aiv_vector_clear(clouds);
    for (int i = 0; i < count; i++) {
        Cloud c = {
            .pos = (Vector2){ (float)GetRandomValue(0, SCREEN_WIDTH), (float)GetRandomValue(0, SCREEN_HEIGHT) },
            .speed = (float)GetRandomValue(35, 85),
            .scale = (float)GetRandomValue(28, 64),
            .alpha = (float)GetRandomValue(18, 42) / 100.0f
        };
        aiv_vector_add(clouds, &c);
    }
}

static void UpdateBackground(Game *g, float dt) {
    g->seaScroll += 90.0f * dt;
    if (g->seaScroll >= 64.0f) g->seaScroll -= 64.0f;

    for (size_t i = 0; i < g->clouds.count; i++) {
        Cloud *c = (Cloud *)aiv_vector_at(&g->clouds, i);
        c->pos.y += c->speed * dt;
        if (c->pos.y - c->scale > SCREEN_HEIGHT) {
            c->pos.y = -c->scale * 2.0f;
            c->pos.x = (float)GetRandomValue(0, SCREEN_WIDTH);
        }
    }
}

static void DrawBackground(const Game *g) {
    ClearBackground((Color){ 18, 62, 118, 255 });

    for (int y = -64; y < SCREEN_HEIGHT + 64; y += 64) {
        float drawY = (float)y + g->seaScroll;
        DrawLineEx((Vector2){ 0.0f, drawY }, (Vector2){ SCREEN_WIDTH, drawY }, 1.5f, Fade(SKYBLUE, 0.12f));
    }

    for (size_t i = 0; i < g->clouds.count; i++) {
        const Cloud *c = (const Cloud *)aiv_vector_at(&g->clouds, i);
        Color col = Fade(WHITE, c->alpha);
        DrawCircleV(c->pos, c->scale, col);
        DrawCircleV((Vector2){ c->pos.x - c->scale * 0.6f, c->pos.y + 8.0f }, c->scale * 0.7f, col);
        DrawCircleV((Vector2){ c->pos.x + c->scale * 0.6f, c->pos.y + 6.0f }, c->scale * 0.75f, col);
    }
}

static void DrawHUD(const Game *g) {
    char buf[64];

    snprintf(buf, sizeof(buf), "SCORE: %06d", g->score);
    DrawText(buf, 16, 14, 22, WHITE);

    snprintf(buf, sizeof(buf), "HIGH: %06d", g->highScore);
    DrawText(buf, SCREEN_WIDTH - 175, 14, 20, GOLD);

    snprintf(buf, sizeof(buf), "WAVE %d", g->wave);
    DrawText(buf, SCREEN_WIDTH / 2 - 42, 14, 20, SKYBLUE);

    float hpRatio = (float)g->player.hp / (float)g->player.maxHp;
    Color barColor = (hpRatio > 0.4f) ? GREEN : ((hpRatio > 0.2f) ? ORANGE : RED);
    DrawText("HP", 16, SCREEN_HEIGHT - 34, 18, WHITE);
    DrawRectangle(48, SCREEN_HEIGHT - 32, 160, 14, Fade(BLACK, 0.55f));
    DrawRectangle(50, SCREEN_HEIGHT - 30, (int)(156.0f * hpRatio), 10, barColor);
}
```
**Cosa stai applicando:** `static` nasconde queste 4 funzioni agli altri file `.c` (internal linkage), mentre `snprintf` previene buffer overflow nella formattazione del testo.

### 7B. Ciclo di vita (`InitGame`, `ResetGame`, `DestroyGame`)
```c
void InitGame(Game *g) {
    memset(g, 0, sizeof(*g));
    g->state = STATE_MENU;

    aiv_vector_init(&g->bullets, sizeof(Bullet));
    aiv_vector_init(&g->enemies, sizeof(Enemy));
    aiv_vector_init(&g->particles, sizeof(Particle));
    aiv_vector_init(&g->clouds, sizeof(Cloud));

    InitClouds(&g->clouds, INITIAL_CLOUDS);
}

void ResetGame(Game *g) {
    aiv_vector_clear(&g->bullets);
    aiv_vector_clear(&g->enemies);
    aiv_vector_clear(&g->particles);

    g->player = (Player){
        .pos = (Vector2){ SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT - 100.0f },
        .hp = 100,
        .maxHp = 100
    };

    g->score = 0;
    g->wave = 1;
    g->spawnTimer = 1.0f;
    g->state = STATE_PLAYING;
}

void DestroyGame(Game *g) {
    aiv_vector_destroy(&g->bullets);
    aiv_vector_destroy(&g->enemies);
    aiv_vector_destroy(&g->particles);
    aiv_vector_destroy(&g->clouds);
}
```

### 7C. Macchina a stati (`UpdateGame` e `DrawGame`)
```c
void UpdateGame(Game *g, float dt) {
    UpdateBackground(g, dt);
    UpdateParticles(&g->particles, dt);

    switch (g->state) {
        case STATE_MENU:
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) ResetGame(g);
            break;

        case STATE_PLAYING:
            UpdatePlayer(g, dt);
            UpdateEnemies(g, dt);
            UpdateBullets(g, dt);

            if (g->player.hp <= 0) {
                g->player.hp = 0;
                SpawnExplosion(&g->particles, g->player.pos, RED, 45);
                g->state = STATE_GAMEOVER;
            }
            break;

        case STATE_GAMEOVER:
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_R)) ResetGame(g);
            break;

        default:
            break;
    }
}

void DrawGame(const Game *g) {
    BeginDrawing();
    DrawBackground(g);

    if (g->state == STATE_PLAYING || g->state == STATE_GAMEOVER) {
        for (size_t i = 0; i < g->enemies.count; i++) {
            DrawEnemy((const Enemy *)aiv_vector_at(&g->enemies, i));
        }
        if (g->state == STATE_PLAYING) DrawPlayer(&g->player);
        DrawBullets(&g->bullets);
        DrawParticles(&g->particles);
        DrawHUD(g);
    }

    if (g->state == STATE_MENU) {
        const char *title = "1945 STRIKER";
        DrawText(title, (SCREEN_WIDTH - MeasureText(title, 52)) / 2, 240, 52, GOLD);
        const char *sub = "PREMI INVIO O SPAZIO PER INIZIARE";
        DrawText(sub, (SCREEN_WIDTH - MeasureText(sub, 20)) / 2, 340, 20, WHITE);
    } else if (g->state == STATE_GAMEOVER) {
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.55f));
        const char *over = "GAME OVER";
        DrawText(over, (SCREEN_WIDTH - MeasureText(over, 54)) / 2, 280, 54, RED);
        const char *retry = "PREMI INVIO O R PER RIGIOCARE";
        DrawText(retry, (SCREEN_WIDTH - MeasureText(retry, 20)) / 2, 380, 20, GOLD);
    }

    EndDrawing();
}
```
Commit:
```bash
git add src/game.c
git commit -m "Step 7: implementazione game loop, sfondo, HUD e stati in game.c"
```

---

## Step 8 — L'entry point (`src/main.c`) e prima compilazione

Crea `src/main.c`:
```c
#include "raylib.h"
#include "game.h"

int main(void) {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "1945 - C + raylib");
    SetTargetFPS(60);

    Game game;
    InitGame(&game);

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        UpdateGame(&game, dt);
        DrawGame(&game);
    }

    DestroyGame(&game);
    CloseWindow();
    return 0;
}
```

### Verifica subito il gioco (prima dei test)
Se non hai ancora scritto i file in `tests/`, puoi già compilare e giocare disattivando temporaneamente i test con `-DBUILD_TESTS=OFF`:

```bash
cmake -B build -DBUILD_TESTS=OFF
cmake --build build
./build/game1945
```
*(Su Windows con Visual Studio l'eseguibile sarà in `.\build\Debug\game1945.exe`.)*

Appena vedi la finestra aprirsi e l'aereo sparare, fai commit:
```bash
git add src/main.c
git commit -m "Step 8: entry point main.c e prima build giocabile"
```

---

## Step 9 — Unit Test a mano con `clove-unit`

### 1. Crea `tests/main_test.c`
```c
#define CLOVE_IMPLEMENTATION
#include "clove-unit.h"

CLOVE_RUNNER()
```
**Perché serve questo file separato?** `clove-unit` è una libreria *single-header*: la macro `CLOVE_IMPLEMENTATION` genera il codice del runner. Se la mettessi in più file `.c`, il linker darebbe errore di *multiple definition*!

### 2. Crea `tests/test_entities.c`
```c
#define CLOVE_SUITE_NAME EntitiesSuite
#include "clove-unit.h"

#include "game.h"
#include "entities.h"

static Game testGame;

CLOVE_SUITE_SETUP() {
    InitGame(&testGame);
    ResetGame(&testGame);
}

CLOVE_SUITE_TEARDOWN() {
    DestroyGame(&testGame);
}

CLOVE_TEST(ResetGameInitializesPlayerAndEmptyCollections) {
    CLOVE_INT_EQ(STATE_PLAYING, testGame.state);
    CLOVE_INT_EQ(100, testGame.player.hp);
    CLOVE_SIZET_EQ(0, testGame.bullets.count);
    CLOVE_SIZET_EQ(0, testGame.enemies.count);
}

CLOVE_TEST(SpawnBulletAppendsToVector) {
    SpawnBullet(&testGame.bullets, (Vector2){ 100.0f, 200.0f }, (Vector2){ 0.0f, -500.0f }, 4.0f, true);
    CLOVE_SIZET_EQ(1, testGame.bullets.count);

    Bullet *b = (Bullet *)aiv_vector_at(&testGame.bullets, 0);
    CLOVE_IS_TRUE(b->fromPlayer);
    CLOVE_FLOAT_EQ(100.0f, b->pos.x);
}

CLOVE_TEST(UpdateBulletsRemovesOutOfBoundsBullet) {
    SpawnBullet(&testGame.bullets, (Vector2){ 100.0f, -15.0f }, (Vector2){ 0.0f, -100.0f }, 4.0f, true);
    UpdateBullets(&testGame, 0.1f); /* y scende a -25.0f */
    CLOVE_SIZET_EQ(0, testGame.bullets.count);
}

CLOVE_TEST(PlayerBulletDamagesAndDestroysEnemy) {
    Enemy e = { .pos = { 200.0f, 200.0f }, .radius = 16.0f, .hp = 10, .maxHp = 20, .type = ENEMY_FIGHTER };
    aiv_vector_add(&testGame.enemies, &e);

    SpawnBullet(&testGame.bullets, (Vector2){ 200.0f, 200.0f }, (Vector2){ 0.0f, 0.0f }, 4.0f, true);
    UpdateBullets(&testGame, 0.016f);

    CLOVE_SIZET_EQ(0, testGame.bullets.count);
    CLOVE_SIZET_EQ(0, testGame.enemies.count);
    CLOVE_INT_EQ(100, testGame.score);
}
```

### 3. Riattiva i test, compila ed esegui
```bash
cmake -B build -DBUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```
Se vuoi vedere l'output dettagliato di ogni singolo test:
```bash
./build/game1945_tests
```
Commit:
```bash
git add tests/
git commit -m "Step 9: aggiunta suite unit test con clove-unit"
```

---

## Step 10 — Asset (`1945-assets.zip`), `README.md`, Release e Video

### 1. Integra gli sprite e i suoni di `1945-assets.zip`
1. Estrai il contenuto di `1945-assets.zip` dentro `game1945/assets/`.
2. Aggiungi una struct `Assets` (in `include/assets.h` / `src/assets.c` o dentro `Game`) con le `Texture2D` e i `Sound` necessari.
3. **Regola d'oro di raylib:**
   - Chiama `LoadTexture("assets/...")` **solo dopo** `InitWindow(...)`!
   - Chiama `InitAudioDevice()` prima di `LoadSound(...)`!
   - Prima di `CloseWindow()`, libera tutto con `UnloadTexture(...)`, `UnloadSound(...)` e `CloseAudioDevice()`.
4. Sostituisci i `DrawRectangle`/`DrawTriangle` in `DrawPlayer`, `DrawEnemy` e `DrawBackground` con `DrawTexturePro(...)`.

### 2. Completa `README.md`
Assicurati che nella root ci sia il `README.md` con:
- Descrizione breve del gioco e screenshot/GIF.
- Guida utente (controlli e regole).
- Linee guida sviluppatori (prerequisiti, comandi CMake e CTest, struttura cartelle).

### 3. Pubblica su GitHub, crea la Release e registra il video
```bash
git add README.md assets/
git commit -m "Step 10: asset grafici e documentazione README"

git branch -M main
git remote add origin https://github.com/<tuo-utente>/game1945.git
git push -u origin main
```
Poi per creare la **Release** richiesta da AIV:
1. Compila in modalità Release (`cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release`).
2. Crea uno zip contenente l'eseguibile `game1945` (o `game1945.exe`) e la cartella `assets/` accanto.
3. Su GitHub vai su **Releases → Draft a new release**, crea il tag `v1.0.0`, allega lo zip dei binari pronti da giocare e pubblica.
4. Registra un breve video (30–60 secondi con OBS Studio) che mostri menu, gameplay, collisioni, Game Over e riavvio.