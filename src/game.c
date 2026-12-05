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