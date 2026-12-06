/*
 * ============================================================================
 * src/entities.c - Implementazione di Player, Nemici, Proiettili e Particelle
 *              con collisioni rettangolari (CheckCollisionRecs) e aiv_vector_t
 * ============================================================================
 */
#include "entities.h"
#include <math.h>

/* ============================================================================
 * UTILITY HITBOX
 * ============================================================================ */

Rectangle GetEntityRect(Vector2 pos, Vector2 size) {
    return (Rectangle){
        .x = pos.x - size.x * 0.5f,
        .y = pos.y - size.y * 0.5f,
        .width = size.x,
        .height = size.y
    };
}

static void DrawAtlasCenteredRot(const GameAssets *assets, Rectangle src, Vector2 pos, Vector2 drawSize, float rotation) {
    Rectangle dst = { pos.x, pos.y, drawSize.x, drawSize.y };
    Vector2 origin = { drawSize.x * 0.5f, drawSize.y * 0.5f };
    DrawTexturePro(assets->atlas, src, dst, origin, rotation, WHITE);
}

static void DrawAtlasCentered(const GameAssets *assets, Rectangle src, Vector2 pos, Vector2 drawSize) {
    DrawAtlasCenteredRot(assets, src, pos, drawSize, 0.0f);
}

/* ============================================================================
 * FUNZIONI DI SPAWN
 * ============================================================================ */

void SpawnBullet(aiv_vector_t *bullets, Vector2 pos, Vector2 vel, Vector2 size, bool fromPlayer) {
    Bullet b = {
        .pos = pos,
        .vel = vel,
        .size = size,
        .fromPlayer = fromPlayer
    };
    aiv_vector_add(bullets, &b);
}

void SpawnExplosion(aiv_vector_t *particles, Vector2 pos, Color baseColor, int amount) {

    for (int i = 0; i < amount; i++) {
        float angle = (float)GetRandomValue(0, 359) * DEG2RAD;
        float speed = (float)GetRandomValue(40, 190);
        float life  = (float)GetRandomValue(25, 60) / 100.0f;

        Particle pt = {
            .pos = pos,
            .vel = (Vector2){ cosf(angle) * speed, sinf(angle) * speed },
            .life = life,
            .maxLife = life,
            .size = (float)GetRandomValue(3, 7),
            .color = baseColor
        };
        aiv_vector_add(particles, &pt);
    }
}

void SpawnExplosionAnim(aiv_vector_t *explosions, Vector2 pos, bool isBig) {
    ExplosionAnim ex = {
        .pos = pos,
        .timer = 0.0f,
        .frameDuration = isBig ? 0.065f : 0.055f,
        .frame = 0,
        .maxFrames = isBig ? EXPLOSION_BIG_FRAMES : EXPLOSION_SMALL_FRAMES,
        .isBig = isBig
    };
    aiv_vector_add(explosions, &ex);
}

void SpawnEnemy(Game *g) {
    int roll = GetRandomValue(0, 99);
    EnemyType type = ENEMY_FIGHTER;

    if (roll > 82 && g->wave >= 2) {
        type = ENEMY_BOMBER;
    } else if (roll > 55) {
        type = ENEMY_ZIGZAG;
    } else if (roll > 28) {
        type = ENEMY_DIAGONAL;
    }

    float startX = (float)GetRandomValue(44, SCREEN_WIDTH - 44);
    Enemy e = { 0 };
    e.pos = (Vector2){ startX, -32.0f };
    e.baseX = startX;
    e.type = type;

    switch (type) {
        case ENEMY_FIGHTER:
            e.vel = (Vector2){ 0.0f, 130.0f + g->wave * 8.0f };
            e.size = (Vector2){ 32.0f, 28.0f };
            e.maxHp = 20;
            e.fireTimer = (float)GetRandomValue(9, 18) / 10.0f;
            break;

        case ENEMY_DIAGONAL: {
            float dirX = (startX < SCREEN_WIDTH * 0.5f) ? 65.0f : -65.0f;
            e.vel = (Vector2){ dirX, 120.0f + g->wave * 7.0f };
            e.size = (Vector2){ 32.0f, 28.0f };
            e.maxHp = 20;
            e.fireTimer = (float)GetRandomValue(10, 19) / 10.0f;
            break;
        }

        case ENEMY_ZIGZAG:
            e.vel = (Vector2){ 0.0f, 100.0f + g->wave * 6.0f };
            e.size = (Vector2){ 34.0f, 28.0f };
            e.maxHp = 30;
            e.fireTimer = (float)GetRandomValue(11, 20) / 10.0f;
            break;

        case ENEMY_BOMBER:
            e.vel = (Vector2){ 0.0f, 60.0f + g->wave * 4.0f };
            e.size = (Vector2){ 56.0f, 44.0f };
            e.maxHp = 80 + g->wave * 15;
            e.fireTimer = 1.4f;
            break;

        default:
            break;
    }

    e.hp = e.maxHp;
    aiv_vector_add(&g->enemies, &e);
}

void SpawnPerk(aiv_vector_t *perks, Vector2 pos, PerkType type) {
    Perk pk = {
        .pos = pos,
        .vel = (Vector2){ 0.0f, 85.0f },
        .size = (Vector2){ 26.0f, 26.0f },
        .type = type,
        .animTimer = 0.0f
    };
    aiv_vector_add(perks, &pk);
}

void MaybeSpawnPerk(aiv_vector_t *perks, Vector2 pos, EnemyType killedType) {
    /* I Bomber droppano sempre un perk; gli altri nemici hanno il 18% di probabilita' */
    int dropChance = (killedType == ENEMY_BOMBER) ? 100 : 18;
    if (GetRandomValue(1, 100) > dropChance) {
        return;
    }

    int roll = GetRandomValue(1, 100);
    PerkType type = PERK_WEAPON;
    if (roll <= 15) {
        type = PERK_LIFE;   /* 15%: +1 Vita */
    } else if (roll <= 50) {
        type = PERK_HEAL;   /* 35%: +40 HP */
    } else {
        type = PERK_WEAPON; /* 50%: POW sparo triplo */
    }

    SpawnPerk(perks, pos, type);
}

void SpawnBoss(Game *g) {
    int tier = g->wave / BOSS_SPAWN_EVERY_WAVES;
    if (tier < 1) tier = 1;

    g->boss.active = true;
    g->boss.entering = true;
    g->boss.pos = (Vector2){ SCREEN_WIDTH * 0.5f, -70.0f };
    g->boss.size = (Vector2){ 88.0f, 76.0f };
    g->boss.vx = 95.0f + (float)(tier - 1) * 15.0f;
    g->boss.maxHp = BOSS_BASE_HP + (tier - 1) * 200;
    g->boss.hp = g->boss.maxHp;
    g->boss.fireTimer = 1.0f;
    g->boss.burstTimer = 2.2f;
    g->boss.hitFlash = 0.0f;
    g->boss.lastBossWave = g->wave;
}

/* ============================================================================
 * DANNO AL GIOCATORE (Energia -> Perdita Vita -> Blocco 3s + Blink -> GameOver)
 * ============================================================================ */

void DamagePlayer(Game *g, int amount) {
    Player *p = &g->player;

    if (g->state != STATE_PLAYING || p->invulnTimer > 0.0f || p->disabledTimer > 0.0f) {
        return;
    }

    p->hp -= amount;
    PlayPlayerExplosionSound(&g->audio);

    if (p->hp > 0) {
        p->invulnTimer = 0.7f;
        return;
    }

    /* Energia esaurita: il giocatore perde una vita */
    SpawnExplosion(&g->particles, p->pos, RED, 36);
    SpawnExplosionAnim(&g->explosions, p->pos, true);
    p->lives--;

    if (p->lives > 0) {
        p->hp = p->maxHp;
        p->pos = (Vector2){ SCREEN_WIDTH * 0.5f, PLAYFIELD_HEIGHT - 56.0f };
        p->disabledTimer = PLAYER_RESPAWN_LOCK; /* 3.0s senza controlli */
        p->invulnTimer = PLAYER_RESPAWN_LOCK;   /* Invulnerabile durante il blink */
        p->fireCooldown = 0.0f;
        p->weaponBoostTimer = 0.0f;
    } else {
        p->lives = 0;
        p->hp = 0;
        g->state = STATE_GAMEOVER;
    }
}

/* ============================================================================
 * LOGICA DI AGGIORNAMENTO (Update)
 * ============================================================================ */

void UpdatePlayer(Game *g, float dt) {
    Player *p = &g->player;

    if (p->fireCooldown > 0.0f) p->fireCooldown -= dt;
    if (p->invulnTimer > 0.0f)  p->invulnTimer -= dt;
    if (p->weaponBoostTimer > 0.0f) {
        p->weaponBoostTimer -= dt;
        if (p->weaponBoostTimer < 0.0f) p->weaponBoostTimer = 0.0f;
    }

    p->propAnim += 30.0f * dt;

    /* Se il giocatore ha appena perso una vita, controlli disabilitati per 3s */
    if (p->disabledTimer > 0.0f) {
        p->disabledTimer -= dt;
        if (p->disabledTimer < 0.0f) {
            p->disabledTimer = 0.0f;
        }
        return;
    }

    Vector2 dir = { 0.0f, 0.0f };
    if (IsKeyDown(KEY_LEFT)  || IsKeyDown(KEY_A)) dir.x -= 1.0f;
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) dir.x += 1.0f;
    if (IsKeyDown(KEY_UP)    || IsKeyDown(KEY_W)) dir.y -= 1.0f;
    if (IsKeyDown(KEY_DOWN)  || IsKeyDown(KEY_S)) dir.y += 1.0f;

    if (dir.x != 0.0f && dir.y != 0.0f) {
        dir.x *= 0.7071f;
        dir.y *= 0.7071f;
    }

    p->pos.x += dir.x * PLAYER_SPEED * dt;
    p->pos.y += dir.y * PLAYER_SPEED * dt;

    /* Clamp ai bordi dell'area di gioco (sopra la barra HUD) */
    float halfW = p->size.x * 0.5f;
    float halfH = p->size.y * 0.5f;
    if (p->pos.x < halfW) p->pos.x = halfW;
    if (p->pos.x > SCREEN_WIDTH - halfW) p->pos.x = SCREEN_WIDTH - halfW;
    if (p->pos.y < halfH) p->pos.y = halfH;
    if (p->pos.y > PLAYFIELD_HEIGHT - halfH) p->pos.y = PLAYFIELD_HEIGHT - halfH;

    /* Sparo: doppio normale, oppure triplo potenziato con perk POW */
    if ((IsKeyDown(KEY_SPACE) || IsKeyDown(KEY_Z)) && p->fireCooldown <= 0.0f) {
        Vector2 bSize = { 6.0f, 14.0f };

        if (p->weaponBoostTimer > 0.0f) {
            SpawnBullet(&g->bullets, (Vector2){ p->pos.x - 12.0f, p->pos.y - 14.0f }, (Vector2){ -65.0f, -520.0f }, bSize, true);
            SpawnBullet(&g->bullets, (Vector2){ p->pos.x,         p->pos.y - 18.0f }, (Vector2){   0.0f, -540.0f }, bSize, true);
            SpawnBullet(&g->bullets, (Vector2){ p->pos.x + 12.0f, p->pos.y - 14.0f }, (Vector2){  65.0f, -520.0f }, bSize, true);
            p->fireCooldown = PLAYER_FIRE_RATE * 0.8f;
        } else {
            Vector2 leftGun  = { p->pos.x - 10.0f, p->pos.y - 16.0f };
            Vector2 rightGun = { p->pos.x + 10.0f, p->pos.y - 16.0f };
            Vector2 vel      = { 0.0f, -520.0f };
            SpawnBullet(&g->bullets, leftGun, vel, bSize, true);
            SpawnBullet(&g->bullets, rightGun, vel, bSize, true);
            p->fireCooldown = PLAYER_FIRE_RATE;
        }

        PlayShootSound(&g->audio);
    }
}

void UpdateEnemies(Game *g, float dt) {
    g->spawnTimer -= dt;
    if (!g->boss.active && g->spawnTimer <= 0.0f) {
        SpawnEnemy(g);
        float baseDelay = 1.25f - (g->wave * 0.08f);
        if (baseDelay < 0.35f) baseDelay = 0.35f;
        g->spawnTimer = baseDelay;
    }

    Rectangle playerRect = GetEntityRect(g->player.pos, g->player.size);

    size_t i = 0;
    while (i < g->enemies.count) {
        Enemy *e = (Enemy *)aiv_vector_at(&g->enemies, i);

        e->age += dt;
        e->pos.y += e->vel.y * dt;

        if (e->type == ENEMY_ZIGZAG) {
            e->pos.x = e->baseX + sinf(e->age * 3.5f) * 65.0f;
        } else {
            e->pos.x += e->vel.x * dt;
            if (e->type == ENEMY_DIAGONAL &&
                (e->pos.x < 24.0f || e->pos.x > SCREEN_WIDTH - 24.0f)) {
                e->vel.x = -e->vel.x;
                }
        }

        if (e->pos.y > PLAYFIELD_HEIGHT + 40.0f) {
            aiv_vector_remove_swap(&g->enemies, i);
            continue;
        }

        /* Sparo nemico */
        e->fireTimer -= dt;
        if (e->fireTimer <= 0.0f && e->pos.y > 0.0f && e->pos.y < PLAYFIELD_HEIGHT - 110.0f) {
            Vector2 ebSize = { 8.0f, 8.0f };
            if (e->type == ENEMY_BOMBER) {
                SpawnBullet(&g->bullets, e->pos, (Vector2){ -70.0f, 200.0f }, ebSize, false);
                SpawnBullet(&g->bullets, e->pos, (Vector2){   0.0f, 220.0f }, ebSize, false);
                SpawnBullet(&g->bullets, e->pos, (Vector2){  70.0f, 200.0f }, ebSize, false);
                e->fireTimer = 1.9f;
            } else {
                float dx = g->player.pos.x - e->pos.x;
                float dy = g->player.pos.y - e->pos.y;
                float angle = atan2f(dy, dx);
                Vector2 vel = { cosf(angle) * 210.0f, sinf(angle) * 210.0f };
                SpawnBullet(&g->bullets, e->pos, vel, ebSize, false);
                e->fireTimer = 1.7f;
            }
        }

        /* Collisione rettangolare nemico <-> giocatore */
        Rectangle enemyRect = GetEntityRect(e->pos, e->size);
        if (g->player.invulnTimer <= 0.0f && g->player.disabledTimer <= 0.0f &&
            CheckCollisionRecs(enemyRect, playerRect)) {
            e->hp -= 40;
            SpawnExplosion(&g->particles, g->player.pos, ORANGE, 16);
            DamagePlayer(g, 35);
            playerRect = GetEntityRect(g->player.pos, g->player.size);

            if (e->hp <= 0) {
                bool isBig = (e->type == ENEMY_BOMBER);
                Vector2 deathPos = e->pos;
                aiv_vector_remove_swap(&g->enemies, i);
                SpawnExplosion(&g->particles, deathPos, RED, 20);
                SpawnExplosionAnim(&g->explosions, deathPos, isBig);
                continue;
            }
            }

        i++;
    }
}

void UpdateBullets(Game *g, float dt) {
    /* PASSO 1: movimento e rimozione proiettili fuori schermo */
    size_t i = 0;
    while (i < g->bullets.count) {
        Bullet *b = (Bullet *)aiv_vector_at(&g->bullets, i);

        b->pos.x += b->vel.x * dt;
        b->pos.y += b->vel.y * dt;

        if (b->pos.x < -20.0f || b->pos.x > SCREEN_WIDTH + 20.0f ||
            b->pos.y < -20.0f || b->pos.y > PLAYFIELD_HEIGHT + 20.0f) {
            aiv_vector_remove_swap(&g->bullets, i);
            continue;
        }
        i++;
    }

    /* PASSO 2: collisione Enemy Bullet <-> Player Bullet (requisito slide p. 16) */
    i = 0;
    while (i < g->bullets.count) {
        const Bullet *bi = (const Bullet *)aiv_vector_at(&g->bullets, i);
        Rectangle rectI = GetEntityRect(bi->pos, bi->size);
        bool collided = false;

        for (size_t j = i + 1; j < g->bullets.count; j++) {
            const Bullet *bj = (const Bullet *)aiv_vector_at(&g->bullets, j);
            if (bi->fromPlayer == bj->fromPlayer) {
                continue;
            }

            Rectangle rectJ = GetEntityRect(bj->pos, bj->size);
            if (CheckCollisionRecs(rectI, rectJ)) {
                Vector2 clashPos = {
                    (bi->pos.x + bj->pos.x) * 0.5f,
                    (bi->pos.y + bj->pos.y) * 0.5f
                };

                /* Rimuoviamo prima j (> i) e poi i: l'indice i resta valido! */
                aiv_vector_remove_swap(&g->bullets, j);
                aiv_vector_remove_swap(&g->bullets, i);
                SpawnExplosion(&g->particles, clashPos, WHITE, 6);
                PlayEnemyExplosionSound(&g->audio);
                collided = true;
                break;
            }
        }

        if (!collided) {
            i++;
        }
    }

    /* PASSO 3: collisione proiettili con Nemici o con il Giocatore */
    Rectangle playerRect = GetEntityRect(g->player.pos, g->player.size);
    i = 0;
    while (i < g->bullets.count) {
        const Bullet *b = (const Bullet *)aiv_vector_at(&g->bullets, i);
        Rectangle bulletRect = GetEntityRect(b->pos, b->size);
        bool bulletRemoved = false;

        if (b->fromPlayer) {
            /* Controllo collisione con il Boss */
            if (g->boss.active && !g->boss.entering) {
                Rectangle bossRect = GetEntityRect(g->boss.pos, g->boss.size);
                if (CheckCollisionRecs(GetEntityRect(b->pos, b->size), bossRect)) {
                    Vector2 hitPos = b->pos;
                    aiv_vector_remove_swap(&g->bullets, i);

                    g->boss.hp -= 10;
                    g->boss.hitFlash = 0.06f;
                    SpawnExplosion(&g->particles, hitPos, YELLOW, 4);

                    if (g->boss.hp <= 0) {
                        Vector2 deathPos = g->boss.pos;
                        g->boss.active = false;
                        g->boss.hp = 0;

                        g->score += BOSS_SCORE_REWARD;
                        if (g->score > g->highScore) {
                            g->highScore = g->score;
                        }

                        /* Esplosione multipla + drop garantito */
                        SpawnExplosion(&g->particles, deathPos, ORANGE, 45);
                        SpawnExplosionAnim(&g->explosions, deathPos, true);
                        SpawnExplosionAnim(&g->explosions, (Vector2){ deathPos.x - 28.0f, deathPos.y - 12.0f }, true);
                        SpawnExplosionAnim(&g->explosions, (Vector2){ deathPos.x + 28.0f, deathPos.y + 12.0f }, true);
                        PlayEnemyExplosionSound(&g->audio);

                        SpawnPerk(&g->perks, deathPos, PERK_LIFE);
                    }
                    continue;
                }
            }
            /* controllo su tutti i nemici normali */
            for (size_t j = 0; j < g->enemies.count; j++) {
                Enemy *e = (Enemy *)aiv_vector_at(&g->enemies, j);
                Rectangle enemyRect = GetEntityRect(e->pos, e->size);

                if (CheckCollisionRecs(bulletRect, enemyRect)) {
                    Vector2 hitPos = b->pos;
                    aiv_vector_remove_swap(&g->bullets, i);
                    bulletRemoved = true;

                    e->hp -= 10;
                    SpawnExplosion(&g->particles, hitPos, YELLOW, 5);

                    if (e->hp <= 0) {
                        Vector2 deathPos = e->pos;
                        EnemyType deathType = e->type;
                        aiv_vector_remove_swap(&g->enemies, j);

                        int pts = 100;
                        if (deathType == ENEMY_BOMBER)      pts = 300;
                        else if (deathType == ENEMY_ZIGZAG) pts = 150;
                        else if (deathType == ENEMY_DIAGONAL) pts = 120;

                        g->score += pts;
                        if (g->score > g->highScore) {
                            g->highScore = g->score;
                        }
                        g->wave = 1 + (g->score / 1000);
                        SpawnExplosion(&g->particles, deathPos, ORANGE, 20);
                        SpawnExplosionAnim(&g->explosions, deathPos, deathType == ENEMY_BOMBER);
                        MaybeSpawnPerk(&g->perks, deathPos, deathType);
                        PlayEnemyExplosionSound(&g->audio);
                    }
                    break;
                }
            }
        } else {
            if (g->player.invulnTimer <= 0.0f && g->player.disabledTimer <= 0.0f &&
                CheckCollisionRecs(bulletRect, playerRect)) {
                Vector2 hitPos = b->pos;
                aiv_vector_remove_swap(&g->bullets, i);
                bulletRemoved = true;

                SpawnExplosion(&g->particles, hitPos, RED, 12);
                DamagePlayer(g, 20);
                playerRect = GetEntityRect(g->player.pos, g->player.size);
            }
        }

        if (!bulletRemoved) {
            i++;
        }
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

void UpdateExplosions(aiv_vector_t *explosions, float dt) {
    size_t i = 0;
    while (i < explosions->count) {
        ExplosionAnim *ex = (ExplosionAnim *)aiv_vector_at(explosions, i);
        ex->timer += dt;
        if (ex->timer >= ex->frameDuration) {
            ex->timer -= ex->frameDuration;
            ex->frame++;
            if (ex->frame >= ex->maxFrames) {
                aiv_vector_remove_swap(explosions, i);
                continue;
            }
        }
        i++;
    }
}

void UpdatePerks(Game *g, float dt) {
    Rectangle playerRect = GetEntityRect(g->player.pos, g->player.size);

    size_t i = 0;
    while (i < g->perks.count) {
        Perk *pk = (Perk *)aiv_vector_at(&g->perks, i);

        pk->animTimer += dt;
        pk->pos.y += pk->vel.y * dt;
        pk->pos.x += sinf(pk->animTimer * 4.0f) * 28.0f * dt;

        /* Culling fuori schermo */
        if (pk->pos.y > PLAYFIELD_HEIGHT + 24.0f) {
            aiv_vector_remove_swap(&g->perks, i);
            continue;
        }

        /* Raccolta da parte del giocatore */
        Rectangle perkRect = GetEntityRect(pk->pos, pk->size);
        if (g->player.disabledTimer <= 0.0f && CheckCollisionRecs(perkRect, playerRect)) {
            PerkType picked = pk->type;
            Vector2 pickPos = pk->pos;
            aiv_vector_remove_swap(&g->perks, i);

            Color fxColor = GOLD;
            switch (picked) {
                case PERK_LIFE:
                    if (g->player.lives < PLAYER_MAX_LIVES) {
                        g->player.lives++;
                    } else {
                        g->score += 250;
                    }
                    fxColor = LIME;
                    break;

                case PERK_HEAL:
                    g->player.hp += 40;
                    if (g->player.hp > g->player.maxHp) {
                        g->player.hp = g->player.maxHp;
                    }
                    fxColor = SKYBLUE;
                    break;

                case PERK_WEAPON:
                    g->player.weaponBoostTimer = PERK_WEAPON_DURATION;
                    fxColor = GOLD;
                    break;

                default:
                    break;
            }

            g->score += 50;
            if (g->score > g->highScore) {
                g->highScore = g->score;
            }
            SpawnExplosion(&g->particles, pickPos, fxColor, 10);
            continue;
        }

        i++;
    }
}

void UpdateBoss(Game *g, float dt) {
    Boss *b = &g->boss;

    if (!b->active) {
        if (g->wave % BOSS_SPAWN_EVERY_WAVES == 0 && b->lastBossWave != g->wave) {
            SpawnBoss(g);
        }
        return;
    }

    if (b->hitFlash > 0.0f) {
        b->hitFlash -= dt;
        if (b->hitFlash < 0.0f) b->hitFlash = 0.0f;
    }

    /* Fase di ingresso dall'alto */
    if (b->entering) {
        b->pos.y += 90.0f * dt;
        if (b->pos.y >= BOSS_TARGET_Y) {
            b->pos.y = BOSS_TARGET_Y;
            b->entering = false;
        }
        return;
    }

    /* Fase 2 (enraged) sotto il 50% di HP */
    bool phase2 = (b->hp <= b->maxHp / 2);
    float speedMult = phase2 ? 1.45f : 1.0f;

    b->pos.x += b->vx * speedMult * dt;
    float halfW = b->size.x * 0.5f + 12.0f;
    if (b->pos.x < halfW) {
        b->pos.x = halfW;
        b->vx = fabsf(b->vx);
    } else if (b->pos.x > SCREEN_WIDTH - halfW) {
        b->pos.x = SCREEN_WIDTH - halfW;
        b->vx = -fabsf(b->vx);
    }

    /* Attacco 1: ventaglio di proiettili */
    b->fireTimer -= dt;
    if (b->fireTimer <= 0.0f) {
        int count = phase2 ? 7 : 5;
        float spread = phase2 ? 220.0f : 160.0f;
        Vector2 bSize = { 8.0f, 8.0f };
        for (int i = 0; i < count; i++) {
            float t = (count > 1) ? ((float)i / (float)(count - 1) - 0.5f) : 0.0f;
            Vector2 vel = { t * spread, 210.0f + (phase2 ? 40.0f : 0.0f) };
            SpawnBullet(&g->bullets, (Vector2){ b->pos.x, b->pos.y + 34.0f }, vel, bSize, false);
        }
        b->fireTimer = phase2 ? 1.15f : 1.6f;
    }

    /* Attacco 2: doppia raffica mirata dai motori laterali */
    b->burstTimer -= dt;
    if (b->burstTimer <= 0.0f) {
        float dx = g->player.pos.x - b->pos.x;
        float dy = g->player.pos.y - b->pos.y;
        float len = sqrtf(dx * dx + dy * dy);
        if (len < 1.0f) len = 1.0f;
        float spd = phase2 ? 270.0f : 230.0f;
        Vector2 vel = { (dx / len) * spd, (dy / len) * spd };
        Vector2 bSize = { 8.0f, 8.0f };

        SpawnBullet(&g->bullets, (Vector2){ b->pos.x - 28.0f, b->pos.y + 20.0f }, vel, bSize, false);
        SpawnBullet(&g->bullets, (Vector2){ b->pos.x + 28.0f, b->pos.y + 20.0f }, vel, bSize, false);
        b->burstTimer = phase2 ? 1.6f : 2.4f;
    }

    /* Collisione corpo Boss <-> Player */
    if (g->player.disabledTimer <= 0.0f && g->player.invulnTimer <= 0.0f) {
        Rectangle bossRect = GetEntityRect(b->pos, b->size);
        Rectangle playerRect = GetEntityRect(g->player.pos, g->player.size);
        if (CheckCollisionRecs(bossRect, playerRect)) {
            DamagePlayer(g, 35);
        }
    }
}

/* ============================================================================
 * RENDERING CON SPRITE ATLAS (con fallback procedurale se atlas non caricato)
 * ============================================================================ */

void DrawPlayer(const Player *p, const GameAssets *assets) {
    /* Effetto blink durante invulnerabilita' o blocco controlli di 3s */
    float blinkTimer = (p->disabledTimer > 0.0f) ? p->disabledTimer : p->invulnTimer;
    if (blinkTimer > 0.0f && ((int)(blinkTimer * 14.0f) % 2 == 0)) {
        return;
    }

    if (assets && assets->loaded) {
        int frame = ((int)p->propAnim) % PLAYER_ANIM_FRAMES;
        DrawAtlasCentered(assets, assets->playerFrames[frame], p->pos, (Vector2){ 56.0f, 56.0f });
        return;
    }

    /* Fallback procedurale */
    float x = p->pos.x;
    float y = p->pos.y;
    DrawRectangle((int)x - 22, (int)y - 4,  44, 9,  (Color){ 215, 165, 65, 255 });
    DrawRectangle((int)x - 12, (int)y - 14, 5, 28,  (Color){ 195, 145, 50, 255 });
    DrawRectangle((int)x + 7,  (int)y - 14, 5, 28,  (Color){ 195, 145, 50, 255 });
    DrawRectangle((int)x - 5,  (int)y - 18, 10, 22, (Color){ 235, 185, 80, 255 });
}

void DrawEnemy(const Enemy *e, const GameAssets *assets) {
    if (assets && assets->loaded) {
        switch (e->type) {
            case ENEMY_FIGHTER:
                DrawAtlasCenteredRot(assets, assets->enemyFighter, e->pos, (Vector2){ 34.0f, 34.0f }, 180.0f);
                break;

            case ENEMY_DIAGONAL:
                DrawAtlasCenteredRot(assets, assets->enemyDiagonal, e->pos, (Vector2){ 34.0f, 34.0f }, 180.0f);
                break;

            case ENEMY_ZIGZAG:
                DrawAtlasCenteredRot(assets, assets->enemyZigzag, e->pos, (Vector2){ 36.0f, 36.0f }, 180.0f);
                break;

            case ENEMY_BOMBER: {
                int frame = ((int)(e->age * 16.0f)) % BOMBER_ANIM_FRAMES;
                DrawAtlasCenteredRot(assets, assets->enemyBomberFrames[frame], e->pos, (Vector2){ 62.0f, 62.0f }, 180.0f);

                float ratio = (float)e->hp / (float)e->maxHp;
                DrawRectangle((int)e->pos.x - 24, (int)e->pos.y - 34, 48, 4, DARKGRAY);
                DrawRectangle((int)e->pos.x - 24, (int)e->pos.y - 34, (int)(48.0f * ratio), 4, RED);
                break;
            }

            default:
                break;
        }
        return;
    }

    /* Fallback procedurale */
    Rectangle r = GetEntityRect(e->pos, e->size);
    DrawRectangleRec(r, RED);
}

void DrawBullets(const aiv_vector_t *bullets, const GameAssets *assets) {
    for (size_t i = 0; i < bullets->count; i++) {
        const Bullet *b = (const Bullet *)aiv_vector_at(bullets, i);

        if (assets && assets->loaded) {
            if (b->fromPlayer) {
                DrawAtlasCentered(assets, assets->bulletPlayer, b->pos, (Vector2){ 18.0f, 18.0f });
            } else {
                DrawAtlasCentered(assets, assets->bulletEnemy, b->pos, (Vector2){ 16.0f, 16.0f });
            }
        } else {
            Rectangle r = GetEntityRect(b->pos, b->size);
            DrawRectangleRec(r, b->fromPlayer ? YELLOW : RED);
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

void DrawExplosions(const aiv_vector_t *explosions, const GameAssets *assets) {
    if (!assets || !assets->loaded) {
        return;
    }

    for (size_t i = 0; i < explosions->count; i++) {
        const ExplosionAnim *ex = (const ExplosionAnim *)aiv_vector_at(explosions, i);
        if (ex->isBig) {
            int f = (ex->frame < EXPLOSION_BIG_FRAMES) ? ex->frame : (EXPLOSION_BIG_FRAMES - 1);
            DrawAtlasCentered(assets, assets->explosionBig[f], ex->pos, (Vector2){ 64.0f, 64.0f });
        } else {
            int f = (ex->frame < EXPLOSION_SMALL_FRAMES) ? ex->frame : (EXPLOSION_SMALL_FRAMES - 1);
            DrawAtlasCentered(assets, assets->explosionSmall[f], ex->pos, (Vector2){ 34.0f, 34.0f });
        }
    }
}

void DrawPerks(const aiv_vector_t *perks, const GameAssets *assets) {
    for (size_t i = 0; i < perks->count; i++) {
        const Perk *pk = (const Perk *)aiv_vector_at(perks, i);
        float pulse = 0.55f + 0.35f * sinf(pk->animTimer * 8.0f);

        Color aura = GOLD;
        const char *label = "POW";
        if (pk->type == PERK_LIFE) {
            aura = LIME;
            label = "+1";
        } else if (pk->type == PERK_HEAL) {
            aura = SKYBLUE;
            label = "+HP";
        }

        /* Alone pulsante per renderlo subito leggibile sul mare */
        DrawCircleV(pk->pos, 16.0f, Fade(aura, pulse * 0.35f));
        DrawCircleLines((int)pk->pos.x, (int)pk->pos.y, 15.0f, Fade(aura, pulse));

        if (assets && assets->loaded) {
            Rectangle src = assets->perks[(int)pk->type % 3];
            Rectangle dst = { pk->pos.x, pk->pos.y, 26.0f, 26.0f };
            DrawTexturePro(assets->atlas, src, dst, (Vector2){ 13.0f, 13.0f }, 0.0f, WHITE);
        } else {
            Rectangle r = GetEntityRect(pk->pos, pk->size);
            DrawRectangleRec(r, aura);
            DrawRectangleLinesEx(r, 2.0f, WHITE);
            DrawText(label, (int)pk->pos.x - 10, (int)pk->pos.y - 5, 10, BLACK);
        }
    }
}

void DrawBoss(const Boss *boss, const GameAssets *assets) {
    if (!boss || !boss->active) return;

    Color tint = WHITE;
    if (boss->hitFlash > 0.0f) {
        tint = (Color){ 255, 180, 180, 255 };
    } else if (boss->hp <= boss->maxHp / 2) {
        tint = (Color){ 255, 210, 210, 255 };
    }

    if (assets && assets->loaded) {
        Rectangle dst = { boss->pos.x, boss->pos.y, 108.0f, 108.0f };
        DrawTexturePro(assets->atlas, assets->boss, dst,
                       (Vector2){ 54.0f, 54.0f }, 180.0f, tint);
    } else {
        Rectangle r = GetEntityRect(boss->pos, boss->size);
        DrawRectangleRec(r, DARKGREEN);
        DrawRectangleLinesEx(r, 2.0f, RED);
    }
}