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