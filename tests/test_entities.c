/*
 * ============================================================================
 * tests/test_entities.c - Unit test sulla logica core di 1945 con aiv_vector_t
 * ============================================================================
 */
#define CLOVE_SUITE_NAME EntitiesSuite
#include "clove-unit.h"

#include "game.h"
#include "entities.h"

static Game testGame;

/* Eseguito automaticamente PRIMA di ogni singolo CLOVE_TEST */
CLOVE_SUITE_SETUP() {
    InitGame(&testGame);
    ResetGame(&testGame);
}

/* Eseguito automaticamente DOPO ogni singolo CLOVE_TEST (zero memory leak) */
CLOVE_SUITE_TEARDOWN() {
    DestroyGame(&testGame);
}

CLOVE_TEST(ResetGameInitializesPlayerAndEmptyCollections) {
    CLOVE_INT_EQ(STATE_PLAYING, testGame.state);
    CLOVE_INT_EQ(100, testGame.player.hp);
    CLOVE_INT_EQ(100, testGame.player.maxHp);
    CLOVE_INT_EQ(0, testGame.score);
    CLOVE_INT_EQ(1, testGame.wave);
    CLOVE_SIZET_EQ(0, testGame.bullets.count);
    CLOVE_SIZET_EQ(0, testGame.enemies.count);
    CLOVE_SIZET_EQ(0, testGame.particles.count);
}

CLOVE_TEST(SpawnBulletAppendsToVector) {
    Vector2 pos = { 100.0f, 200.0f };
    Vector2 vel = { 0.0f, -500.0f };

    SpawnBullet(&testGame.bullets, pos, vel, 4.0f, true);

    CLOVE_SIZET_EQ(1, testGame.bullets.count);
    Bullet *b = (Bullet *)aiv_vector_at(&testGame.bullets, 0);
    CLOVE_IS_TRUE(b->fromPlayer);
    CLOVE_FLOAT_EQ(100.0f, b->pos.x);
    CLOVE_FLOAT_EQ(200.0f, b->pos.y);
}

CLOVE_TEST(UpdateBulletsRemovesOutOfBoundsBullet) {
    Vector2 pos = { 100.0f, -15.0f };
    Vector2 vel = { 0.0f, -100.0f };

    SpawnBullet(&testGame.bullets, pos, vel, 4.0f, true);
    UpdateBullets(&testGame, 0.1f); /* y diventa -25.0f (< -20.0f) */

    CLOVE_SIZET_EQ(0, testGame.bullets.count);
}

CLOVE_TEST(PlayerBulletDamagesAndDestroysEnemy) {
    Enemy e = {
        .pos = { 200.0f, 200.0f },
        .radius = 16.0f,
        .hp = 10,
        .maxHp = 20,
        .type = ENEMY_FIGHTER
    };
    aiv_vector_add(&testGame.enemies, &e);

    SpawnBullet(&testGame.bullets,
                (Vector2){ 200.0f, 200.0f },
                (Vector2){ 0.0f, 0.0f },
                4.0f, true);

    UpdateBullets(&testGame, 0.016f);

    CLOVE_SIZET_EQ(0, testGame.bullets.count);
    CLOVE_SIZET_EQ(0, testGame.enemies.count);
    CLOVE_INT_EQ(100, testGame.score);
    CLOVE_INT_EQ(100, testGame.highScore);
    CLOVE_IS_TRUE(testGame.particles.count > 0);
}

CLOVE_TEST(EnemyBulletDamagesPlayerAndGrantsInvulnerability) {
    testGame.player.pos = (Vector2){ 300.0f, 500.0f };
    testGame.player.hp = 100;
    testGame.player.invulnTimer = 0.0f;

    SpawnBullet(&testGame.bullets,
                (Vector2){ 300.0f, 500.0f },
                (Vector2){ 0.0f, 0.0f },
                4.5f, false);

    UpdateBullets(&testGame, 0.016f);

    CLOVE_SIZET_EQ(0, testGame.bullets.count);
    CLOVE_INT_EQ(85, testGame.player.hp);
    CLOVE_IS_TRUE(testGame.player.invulnTimer > 0.0f);
}

CLOVE_TEST(UpdateParticlesRemovesExpiredParticle) {
    Particle pt = {
        .pos = { 50.0f, 50.0f },
        .vel = { 10.0f, 0.0f },
        .life = 0.05f,
        .maxLife = 0.5f,
        .size = 4.0f,
        .color = ORANGE
    };
    aiv_vector_add(&testGame.particles, &pt);

    UpdateParticles(&testGame.particles, 0.1f);

    CLOVE_SIZET_EQ(0, testGame.particles.count);
}

CLOVE_TEST(ResetGameClearsExistingEntities) {
    SpawnBullet(&testGame.bullets, (Vector2){ 50.0f, 50.0f }, (Vector2){ 0.0f, -10.0f }, 4.0f, true);
    Enemy e = { .pos = { 100.0f, 100.0f }, .radius = 16.0f, .hp = 20, .maxHp = 20, .type = ENEMY_FIGHTER };
    aiv_vector_add(&testGame.enemies, &e);
    testGame.score = 500;

    ResetGame(&testGame);

    CLOVE_SIZET_EQ(0, testGame.bullets.count);
    CLOVE_SIZET_EQ(0, testGame.enemies.count);
    CLOVE_INT_EQ(0, testGame.score);
}