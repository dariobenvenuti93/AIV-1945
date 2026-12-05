/*
 * ============================================================================
 * src/game.c - Gestione degli stati di gioco, Menu Selection, sfondo e HUD 1945
 * ============================================================================
 */
#include "game.h"
#include "entities.h"
#include <stdio.h>
#include <string.h>

/* ============================================================================
 * FUNZIONI HELPER PRIVATE (static = visibili solo in game.c)
 * ============================================================================ */

static void InitClouds(aiv_vector_t *clouds, int count) {
    aiv_vector_clear(clouds);
    for (int i = 0; i < count; i++) {
        Cloud c = {
            .pos = (Vector2){
                (float)GetRandomValue(0, SCREEN_WIDTH),
                (float)GetRandomValue(0, PLAYFIELD_HEIGHT)
            },
            .speed = (float)GetRandomValue(30, 75),
            .scale = (float)GetRandomValue(22, 50),
            .alpha = (float)GetRandomValue(16, 36) / 100.0f
        };
        aiv_vector_add(clouds, &c);
    }
}

static void UpdateBackground(Game *g, float dt) {
    g->seaScroll += 80.0f * dt;
    if (g->seaScroll >= 48.0f) {
        g->seaScroll -= 48.0f;
    }

    for (size_t i = 0; i < g->clouds.count; i++) {
        Cloud *c = (Cloud *)aiv_vector_at(&g->clouds, i);
        c->pos.y += c->speed * dt;
        if (c->pos.y - c->scale > PLAYFIELD_HEIGHT) {
            c->pos.y = -c->scale * 2.0f;
            c->pos.x = (float)GetRandomValue(0, SCREEN_WIDTH);
        }
    }
}

static void DrawBackground(const Game *g) {
    ClearBackground((Color){ 12, 74, 158, 255 });

    for (int y = -48; y < PLAYFIELD_HEIGHT + 48; y += 48) {
        float drawY = (float)y + g->seaScroll;
        DrawLineEx((Vector2){ 0.0f, drawY }, (Vector2){ SCREEN_WIDTH, drawY }, 1.5f, Fade(SKYBLUE, 0.14f));
    }

    for (size_t i = 0; i < g->clouds.count; i++) {
        const Cloud *c = (const Cloud *)aiv_vector_at(&g->clouds, i);
        Color col = Fade(WHITE, c->alpha);
        DrawCircleV(c->pos, c->scale, col);
        DrawCircleV((Vector2){ c->pos.x - c->scale * 0.6f, c->pos.y + 6.0f }, c->scale * 0.7f, col);
        DrawCircleV((Vector2){ c->pos.x + c->scale * 0.6f, c->pos.y + 4.0f }, c->scale * 0.75f, col);
    }
}

static void DrawLifeIcon(int cx, int cy) {
    DrawRectangle(cx - 10, cy - 2, 20, 4, (Color){ 215, 165, 65, 255 });
    DrawRectangle(cx - 3,  cy - 8, 6, 14, (Color){ 235, 185, 80, 255 });
    DrawRectangle(cx - 6,  cy + 4, 12, 3, (Color){ 170, 120, 40, 255 });
}

/* Pannello HUD inferiore ispirato allo screenshot delle slide (p. 11 & p. 13) */
static void DrawHUD(const Game *g) {
    int hudY = PLAYFIELD_HEIGHT;

    DrawRectangle(0, hudY, SCREEN_WIDTH, HUD_HEIGHT, (Color){ 58, 58, 56, 255 });
    DrawLine(0, hudY, SCREEN_WIDTH, hudY, LIGHTGRAY);

    /* 1. Sinistra: icone Vite + barra Energia */
    for (int i = 0; i < g->player.lives; i++) {
        DrawLifeIcon(32 + i * 28, hudY + 18);
    }

    float hpRatio = (float)g->player.hp / (float)g->player.maxHp;
    if (hpRatio < 0.0f) hpRatio = 0.0f;
    Color barColor = (hpRatio > 0.4f) ? (Color){ 46, 195, 76, 255 } : ((hpRatio > 0.2f) ? ORANGE : RED);
    DrawRectangle(16, hudY + 38, 134, 16, BLACK);
    DrawRectangleLines(16, hudY + 38, 134, 16, GRAY);
    DrawRectangle(18, hudY + 40, (int)(130.0f * hpRatio), 12, barColor);

    /* 2. Centro: SCORE e WAVE */
    DrawText("SCORE:", 215, hudY + 8, 18, GOLD);
    char scoreBuf[32];
    snprintf(scoreBuf, sizeof(scoreBuf), "%d", g->score);
    DrawText(scoreBuf, 215, hudY + 32, 22, YELLOW);

    char waveBuf[32];
    snprintf(waveBuf, sizeof(waveBuf), "WAVE %d", g->wave);
    DrawText(waveBuf, 345, hudY + 10, 16, SKYBLUE);

    char highBuf[32];
    snprintf(highBuf, sizeof(highBuf), "HI %d", g->highScore);
    DrawText(highBuf, 345, hudY + 34, 16, LIGHTGRAY);

    /* 3. Destra: badge 1945 (placeholder pronto per lo sprite della barra) */
    DrawRectangle(SCREEN_WIDTH - 134, hudY + 8, 120, 52, (Color){ 28, 102, 190, 255 });
    DrawRectangleLines(SCREEN_WIDTH - 134, hudY + 8, 120, 52, LIGHTGRAY);
    DrawText("1945", SCREEN_WIDTH - 104, hudY + 20, 26, GOLD);
}

/* ============================================================================
 * FUNZIONI PUBBLICHE (dichiarate in game.h)
 * ============================================================================ */

void InitGame(Game *g) {
    memset(g, 0, sizeof(*g));
    g->state = STATE_MENU;
    g->menuSelection = 0;
    g->shouldQuit = false;

    aiv_vector_init(&g->bullets, sizeof(Bullet));
    aiv_vector_init(&g->enemies, sizeof(Enemy));
    aiv_vector_init(&g->particles, sizeof(Particle));
    aiv_vector_init(&g->clouds, sizeof(Cloud));

    /* Pre-allocazione (pooling): zero malloc/realloc durante il gameplay normale */
    aiv_vector_reserve(&g->bullets, POOL_BULLETS_CAPACITY);
    aiv_vector_reserve(&g->enemies, POOL_ENEMIES_CAPACITY);
    aiv_vector_reserve(&g->particles, POOL_PARTICLES_CAPACITY);
    aiv_vector_reserve(&g->clouds, INITIAL_CLOUDS);

    InitClouds(&g->clouds, INITIAL_CLOUDS);
}

void ResetGame(Game *g) {
    aiv_vector_clear(&g->bullets);
    aiv_vector_clear(&g->enemies);
    aiv_vector_clear(&g->particles);

    g->player = (Player){
        .pos = (Vector2){ SCREEN_WIDTH * 0.5f, PLAYFIELD_HEIGHT - 56.0f },
        .size = (Vector2){ 40.0f, 34.0f },
        .lives = PLAYER_START_LIVES,
        .hp = PLAYER_MAX_HP,
        .maxHp = PLAYER_MAX_HP,
        .fireCooldown = 0.0f,
        .invulnTimer = 0.0f,
        .disabledTimer = 0.0f,
        .propAnim = 0.0f
    };

    g->score = 0;
    g->wave = 1;
    g->spawnTimer = 1.0f;
    g->state = STATE_PLAYING;
}

void UpdateGame(Game *g, float dt) {

    UpdateGameAudio(&g->audio);
    if (IsKeyPressed(KEY_M)) {
        ToggleAudioMute(&g->audio);
    }

    UpdateBackground(g, dt);
    UpdateParticles(&g->particles, dt);

    switch (g->state) {
        case STATE_MENU:
            if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W) ||
                IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
                g->menuSelection = (g->menuSelection == 0) ? 1 : 0;
            }
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
                if (g->menuSelection == 0) {
                    ResetGame(g);
                } else {
                    g->shouldQuit = true;
                }
            }
            break;

        case STATE_PLAYING:
            UpdatePlayer(g, dt);
            UpdateEnemies(g, dt);
            UpdateBullets(g, dt);
            break;

        case STATE_GAMEOVER:
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_R)) {
                ResetGame(g);
            } else if (IsKeyPressed(KEY_M)) {
                g->state = STATE_MENU;
                g->menuSelection = 0;
            }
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
            const Enemy *e = (const Enemy *)aiv_vector_at(&g->enemies, i);
            DrawEnemy(e);
        }
        if (g->state == STATE_PLAYING) {
            DrawPlayer(&g->player);
        }
        DrawBullets(&g->bullets);
        DrawParticles(&g->particles);
        DrawHUD(g);
    }

    if (g->state == STATE_MENU) {
        const char *title = "1945";
        DrawText(title, (SCREEN_WIDTH - MeasureText(title, 72)) / 2, 110, 72, GOLD);

        const char *playTxt = (g->menuSelection == 0) ? "> PLAY <" : "PLAY";
        const char *exitTxt = (g->menuSelection == 1) ? "> EXIT <" : "EXIT";

        DrawText(playTxt, (SCREEN_WIDTH - MeasureText(playTxt, 28)) / 2, 230, 28,
                 (g->menuSelection == 0) ? YELLOW : WHITE);
        DrawText(exitTxt, (SCREEN_WIDTH - MeasureText(exitTxt, 28)) / 2, 276, 28,
                 (g->menuSelection == 1) ? YELLOW : WHITE);

        const char *ctrl = "WASD / FRECCE: Muovi   |   SPAZIO: Spara   |   M: Muta";
        DrawText(ctrl, (SCREEN_WIDTH - MeasureText(ctrl, 16)) / 2, 360, 16, LIGHTGRAY);
    } else if (g->state == STATE_GAMEOVER) {
        DrawRectangle(0, 0, SCREEN_WIDTH, PLAYFIELD_HEIGHT, Fade(BLACK, 0.55f));

        const char *over = "GAME OVER";
        DrawText(over, (SCREEN_WIDTH - MeasureText(over, 50)) / 2, 130, 50, RED);

        char finalScore[64];
        snprintf(finalScore, sizeof(finalScore), "SCORE: %d   |   HIGH: %d", g->score, g->highScore);
        DrawText(finalScore, (SCREEN_WIDTH - MeasureText(finalScore, 22)) / 2, 205, 22, WHITE);

        const char *retry = "INVIO / R: Rigioca   |   M: Menu";
        DrawText(retry, (SCREEN_WIDTH - MeasureText(retry, 18)) / 2, 260, 18, GOLD);
    }

    EndDrawing();
}

void DestroyGame(Game *g) {
    aiv_vector_destroy(&g->bullets);
    aiv_vector_destroy(&g->enemies);
    aiv_vector_destroy(&g->particles);
    aiv_vector_destroy(&g->clouds);
}