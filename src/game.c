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

static void InitIslands(aiv_vector_t *islands, int count) {
    aiv_vector_clear(islands);
    for (int i = 0; i < count; i++) {
        Island isl = {
            .pos = (Vector2){
                (float)GetRandomValue(48, SCREEN_WIDTH - 48),
                (float)GetRandomValue(-60, PLAYFIELD_HEIGHT)
            },
            .speed = 60.0f,
            .spriteIndex = GetRandomValue(0, ISLAND_SPRITE_COUNT - 1)
        };
        aiv_vector_add(islands, &isl);
    }
}

static void UpdateBackground(Game *g, float dt) {
    g->seaScroll += 80.0f * dt;
    if (g->seaScroll >= 48.0f) {
        g->seaScroll -= 48.0f;
    }

    /* Isole (sprite 64x64 centrato -> mezza altezza 32px, margine sicuro 48px) */
    for (size_t i = 0; i < g->islands.count; i++) {
        Island *isl = (Island *)aiv_vector_at(&g->islands, i);
        isl->pos.y += isl->speed * dt;
        if (isl->pos.y > SCREEN_HEIGHT + 48.0f) {
            isl->pos.y = -48.0f;
            isl->pos.x = (float)GetRandomValue(40, SCREEN_WIDTH - 40);
            isl->spriteIndex = GetRandomValue(0, ISLAND_SPRITE_COUNT - 1);
        }
    }

    /* Nuvole (raggio proporzionale a scale -> margine sicuro 80px) */
    for (size_t i = 0; i < g->clouds.count; i++) {
        Cloud *c = (Cloud *)aiv_vector_at(&g->clouds, i);
        c->pos.y += c->speed * dt;
        if (c->pos.y > SCREEN_HEIGHT + 80.0f) {
            c->pos.y = -80.0f;
            c->pos.x = (float)GetRandomValue(0, SCREEN_WIDTH);
        }
    }
}

static void DrawBackground(const Game *g) {
    ClearBackground((Color){ 10, 78, 168, 255 });

    /* Mare a scorrimento verticale con tile dall'atlas */
    if (g->assets.loaded) {
        const int tileSize = 32;
        int offsetY = (int)g->seaScroll;
        for (int y = -tileSize; y < SCREEN_HEIGHT + tileSize; y += tileSize) {
            for (int x = 0; x < SCREEN_WIDTH; x += tileSize) {
                Rectangle dst = { (float)x, (float)(y + offsetY), (float)tileSize, (float)tileSize };
                DrawTexturePro(g->assets.atlas, g->assets.seaTile, dst, (Vector2){ 0.0f, 0.0f }, 0.0f, WHITE);
            }
        }

        /* Isole randomizzate sopra il mare */
        for (size_t i = 0; i < g->islands.count; i++) {
            const Island *isl = (const Island *)aiv_vector_at(&g->islands, i);
            Rectangle src = g->assets.islands[isl->spriteIndex % ISLAND_SPRITE_COUNT];
            Rectangle dst = { isl->pos.x, isl->pos.y, 64.0f, 64.0f };
            DrawTexturePro(g->assets.atlas, src, dst, (Vector2){ 32.0f, 32.0f }, 0.0f, WHITE);
        }
    } else {
        for (int y = -32; y < PLAYFIELD_HEIGHT + 32; y += 32) {
            float drawY = (float)y + g->seaScroll;
            DrawLineEx((Vector2){ 0.0f, drawY }, (Vector2){ SCREEN_WIDTH, drawY }, 1.5f, Fade(SKYBLUE, 0.14f));
        }
    }

    /* Leggere nuvole semitrasparenti in parallasse */
    for (size_t i = 0; i < g->clouds.count; i++) {
        const Cloud *c = (const Cloud *)aiv_vector_at(&g->clouds, i);
        Color col = Fade(WHITE, c->alpha);
        DrawCircleV(c->pos, c->scale, col);
        DrawCircleV((Vector2){ c->pos.x - c->scale * 0.6f, c->pos.y + 6.0f }, c->scale * 0.7f, col);
        DrawCircleV((Vector2){ c->pos.x + c->scale * 0.6f, c->pos.y + 5.0f }, c->scale * 0.75f, col);
    }
}

/* Pannello HUD inferiore */
static void DrawHUD(const Game *g) {
    int hudY = PLAYFIELD_HEIGHT;

    /* Pannello inferiore stile 1945 */
    DrawRectangle(0, hudY, SCREEN_WIDTH, HUD_HEIGHT, (Color){ 58, 58, 62, 255 });
    DrawLine(0, hudY, SCREEN_WIDTH, hudY, (Color){ 120, 120, 128, 255 });

    /* Icone vite (in alto a sinistra nel pannello) */
    for (int i = 0; i < g->player.lives; i++) {
        int ix = 28 + i * 30;
        int iy = hudY + 18;
        if (g->assets.loaded) {
            Rectangle dst = { (float)ix, (float)iy, 26.0f, 26.0f };
            DrawTexturePro(g->assets.atlas, g->assets.lifeIcon, dst, (Vector2){ 13.0f, 13.0f }, 0.0f, WHITE);
        } else {
            DrawRectangle(ix - 10, iy - 2, 20, 4, (Color){ 215, 165, 65, 255 });
            DrawRectangle(ix - 3,  iy - 8,  6, 16, (Color){ 235, 185, 80, 255 });
        }
    }

    /* Barra energia (sotto le vite) */
    float hpRatio = (g->player.maxHp > 0) ? ((float)g->player.hp / (float)g->player.maxHp) : 0.0f;
    if (hpRatio < 0.0f) hpRatio = 0.0f;
    Color barColor = (hpRatio > 0.4f) ? GREEN : ((hpRatio > 0.2f) ? ORANGE : RED);
    DrawRectangle(16, hudY + 38, 128, 14, BLACK);
    DrawRectangleLines(16, hudY + 38, 128, 14, LIGHTGRAY);
    DrawRectangle(18, hudY + 40, (int)(124.0f * hpRatio), 10, barColor);

    /* Score al centro */
    char buf[64];
    DrawText("SCORE:", 210, hudY + 8, 18, GOLD);
    snprintf(buf, sizeof(buf), "%d", g->score);
    DrawText(buf, 220, hudY + 26, 22, YELLOW);

    /* Wave & stato Audio */
    snprintf(buf, sizeof(buf), "WAVE %d", g->wave);
    DrawText(buf, 345, hudY + 12, 16, SKYBLUE);
    DrawText(g->audio.muted ? "M: AUDIO ON" : "M: AUDIO OFF", 345, hudY + 36, 14, LIGHTGRAY);

    /* Logo 1945 a destra */
    if (g->assets.loaded) {
        Rectangle dst = { (float)(SCREEN_WIDTH - 130), (float)(hudY + 6), 116.0f, 52.0f };
        DrawTexturePro(g->assets.atlas, g->assets.hudLogo, dst, (Vector2){ 0.0f, 0.0f }, 0.0f, WHITE);
    } else {
        DrawRectangle(SCREEN_WIDTH - 132, hudY + 8, 118, 48, (Color){ 24, 96, 178, 255 });
        DrawRectangleLines(SCREEN_WIDTH - 132, hudY + 8, 118, 48, LIGHTGRAY);
        DrawText("1945", SCREEN_WIDTH - 104, hudY + 20, 24, GOLD);
    }

    /* Barra del tempo rimasto POW */
    if (g->player.weaponBoostTimer > 0.0f) {
        float ratio = g->player.weaponBoostTimer / PERK_WEAPON_DURATION;
        int powX = 210;
        int powY = PLAYFIELD_HEIGHT + 50;

        DrawText("POW", powX, powY, 14, GOLD);
        DrawRectangle(powX + 40, powY + 2, 80, 10, DARKGRAY);
        DrawRectangle(powX + 40, powY + 2, (int)(90.0f * ratio), 10, GOLD);
    }

    /* Barra di vita del boss */
    if (g->boss.active) {
        int barW = 280;
        int barH = 12;
        int barX = (SCREEN_WIDTH - barW) / 2;
        int barY = 12;
        float ratio = (g->boss.maxHp > 0) ? ((float)g->boss.hp / (float)g->boss.maxHp) : 0.0f;
        if (ratio < 0.0f) ratio = 0.0f;

        DrawText("BOSS", barX - 48, barY - 1, 14, RED);
        DrawRectangle(barX - 2, barY - 2, barW + 4, barH + 4, BLACK);
        DrawRectangle(barX, barY, barW, barH, DARKGRAY);
        DrawRectangle(barX, barY, (int)((float)barW * ratio), barH, (ratio <= 0.5f) ? ORANGE : RED);
    }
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
    aiv_vector_init(&g->explosions, sizeof(ExplosionAnim));
    aiv_vector_init(&g->islands, sizeof(Island));
    aiv_vector_init(&g->clouds, sizeof(Cloud));
    aiv_vector_init(&g->perks, sizeof(Perk));

    /* Pre-allocazione (pooling): zero malloc/realloc durante il gameplay normale */
    aiv_vector_reserve(&g->bullets, POOL_BULLETS_CAPACITY);
    aiv_vector_reserve(&g->enemies, POOL_ENEMIES_CAPACITY);
    aiv_vector_reserve(&g->particles, POOL_PARTICLES_CAPACITY);
    aiv_vector_reserve(&g->explosions, POOL_EXPLOSIONS_CAPACITY);
    aiv_vector_reserve(&g->islands, INITIAL_ISLANDS);
    aiv_vector_reserve(&g->clouds, INITIAL_CLOUDS);
    aiv_vector_reserve(&g->perks, POOL_PERKS_CAPACITY);

    InitIslands(&g->islands, INITIAL_ISLANDS);
    InitClouds(&g->clouds, INITIAL_CLOUDS);
}

void ResetGame(Game *g) {
    aiv_vector_clear(&g->bullets);
    aiv_vector_clear(&g->enemies);
    aiv_vector_clear(&g->particles);
    aiv_vector_clear(&g->explosions);
    aiv_vector_clear(&g->perks);

    g->player = (Player){
        .pos = (Vector2){ SCREEN_WIDTH * 0.5f, PLAYFIELD_HEIGHT - 56.0f },
        .size = (Vector2){ 40.0f, 34.0f },
        .lives = PLAYER_START_LIVES,
        .hp = PLAYER_MAX_HP,
        .maxHp = PLAYER_MAX_HP,
        .fireCooldown = 0.0f,
        .invulnTimer = 0.0f,
        .disabledTimer = 0.0f,
        .propAnim = 0.0f,
        .weaponBoostTimer = 0.0f
    };
    g->boss = (Boss){ 0 };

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
    UpdateExplosions(&g->explosions, dt);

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
            UpdateBoss(g, dt);
            UpdateBullets(g, dt);
            UpdatePerks(g, dt);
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

    DrawBackground(g);

    if (g->state == STATE_PLAYING || g->state == STATE_GAMEOVER) {
        DrawPerks(&g->perks, &g->assets);
        DrawBoss(&g->boss, &g->assets);
        for (size_t i = 0; i < g->enemies.count; i++) {
            DrawEnemy((const Enemy *)aiv_vector_at(&g->enemies, i), &g->assets);
        }
        if (g->state == STATE_PLAYING) {
            DrawPlayer(&g->player, &g->assets);
        }
        DrawBullets(&g->bullets, &g->assets);
        DrawParticles(&g->particles);
        DrawExplosions(&g->explosions, &g->assets);
        DrawHUD(g);
    }

    if (g->state == STATE_MENU) {
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.35f));

        if (g->assets.loaded) {
            Rectangle dst = { (SCREEN_WIDTH - 278.0f) * 0.5f, 52.0f, 278.0f, 140.0f };
            DrawTexturePro(g->assets.atlas, g->assets.menuLogo, dst, (Vector2){ 0.0f, 0.0f }, 0.0f, WHITE);
            DrawRectangleLinesEx(dst, 2.0f, GOLD);
        } else {
            const char *title = "1945";
            DrawText(title, (SCREEN_WIDTH - MeasureText(title, 64)) / 2, 100, 64, GOLD);
        }

        const char *optPlay = (g->menuSelection == 0) ? "> PLAY <" : "PLAY";
        const char *optExit = (g->menuSelection == 1) ? "> EXIT <" : "EXIT";

        DrawText(optPlay, (SCREEN_WIDTH - MeasureText(optPlay, 28)) / 2, 250, 28,
                 (g->menuSelection == 0) ? YELLOW : WHITE);
        DrawText(optExit, (SCREEN_WIDTH - MeasureText(optExit, 28)) / 2, 295, 28,
                 (g->menuSelection == 1) ? YELLOW : WHITE);

        const char *hint = "WASD/FRECCE: MUOVI  |  SPAZIO: SPARA  |  M: MUTE";
        DrawText(hint, (SCREEN_WIDTH - MeasureText(hint, 14)) / 2, 425, 14, LIGHTGRAY);
    } else if (g->state == STATE_GAMEOVER) {
        DrawRectangle(0, 0, SCREEN_WIDTH, PLAYFIELD_HEIGHT, Fade(BLACK, 0.55f));

        const char *over = "GAME OVER";
        DrawText(over, (SCREEN_WIDTH - MeasureText(over, 50)) / 2, 140, 50, RED);

        char scoreBuf[64];
        snprintf(scoreBuf, sizeof(scoreBuf), "SCORE: %d   HIGH: %d", g->score, g->highScore);
        DrawText(scoreBuf, (SCREEN_WIDTH - MeasureText(scoreBuf, 20)) / 2, 215, 20, WHITE);

        const char *retry = "PREMI INVIO O R PER RIGIOCARE";
        DrawText(retry, (SCREEN_WIDTH - MeasureText(retry, 18)) / 2, 270, 18, GOLD);
    }

}

void DestroyGame(Game *g) {
    aiv_vector_destroy(&g->bullets);
    aiv_vector_destroy(&g->enemies);
    aiv_vector_destroy(&g->particles);
    aiv_vector_destroy(&g->explosions);
    aiv_vector_destroy(&g->islands);
    aiv_vector_destroy(&g->clouds);
    aiv_vector_destroy(&g->perks);
}