/*
 * ============================================================================
 * tests/test_entities.c - Unit test sulla logica core di 1945 (CLove-Unit)
 * ============================================================================
 */
#define CLOVE_SUITE_NAME EntitiesSuite
#include "clove-unit.h"

#include "game.h"
#include "entities.h"

static Game testGame;

/* Setup eseguito prima di ogni test: garantisce isolamento completo dello stato */
CLOVE_SUITE_SETUP() {
    InitGame(&testGame);
    ResetGame(&testGame);
}

/* Teardown eseguito dopo ogni test: libera tutte le collezioni allocate */
CLOVE_SUITE_TEARDOWN() {
    DestroyGame(&testGame);
}

/* [Stato / Reset] Verifica che ResetGame imposti stato iniziale, vite, HP, punteggio e vettori vuoti */
CLOVE_TEST(ResetGameInitializesPlayerLivesAndEmptyCollections) {
    CLOVE_INT_EQ(STATE_PLAYING, testGame.state);
    CLOVE_INT_EQ(PLAYER_START_LIVES, testGame.player.lives);
    CLOVE_INT_EQ(PLAYER_MAX_HP, testGame.player.hp);
    CLOVE_FLOAT_EQ(0.0f, testGame.player.disabledTimer);
    CLOVE_INT_EQ(0, testGame.score);
    CLOVE_INT_EQ(1, testGame.wave);
    CLOVE_SIZET_EQ(0, testGame.bullets.count);
    CLOVE_SIZET_EQ(0, testGame.enemies.count);
    CLOVE_SIZET_EQ(0, testGame.particles.count);
}

/* [Spawn / Collezioni] Verifica che SpawnBullet aggiunga un proiettile con proprietà corrette al vettore */
CLOVE_TEST(SpawnBulletAppendsToVector) {
    SpawnBullet(&testGame.bullets,
                (Vector2){ 100.0f, 200.0f },
                (Vector2){ 0.0f, -500.0f },
                (Vector2){ 6.0f, 14.0f },
                true);

    CLOVE_SIZET_EQ(1, testGame.bullets.count);
    Bullet *b = (Bullet *)aiv_vector_at(&testGame.bullets, 0);
    CLOVE_IS_TRUE(b->fromPlayer);
    CLOVE_FLOAT_EQ(100.0f, b->pos.x);
    CLOVE_FLOAT_EQ(200.0f, b->pos.y);
}

/* [Fisica / Culling] Verifica che un proiettile uscito dai bordi dello schermo venga rimosso */
CLOVE_TEST(UpdateBulletsRemovesOutOfBoundsBullet) {
    SpawnBullet(&testGame.bullets,
                (Vector2){ 100.0f, -15.0f },
                (Vector2){ 0.0f, -100.0f },
                (Vector2){ 6.0f, 14.0f },
                true);

    UpdateBullets(&testGame, 0.1f); /* y diventa -25.0f (< -20.0f) */

    CLOVE_SIZET_EQ(0, testGame.bullets.count);
}

/* [Collisioni AABB] Verifica che un proiettile del player e uno nemico si distruggano a vicenda generando particelle */
CLOVE_TEST(EnemyBulletAndPlayerBulletDestroyEachOther) {
    SpawnBullet(&testGame.bullets,
                (Vector2){ 200.0f, 200.0f },
                (Vector2){ 0.0f, 0.0f },
                (Vector2){ 8.0f, 14.0f },
                true);
    SpawnBullet(&testGame.bullets,
                (Vector2){ 202.0f, 200.0f },
                (Vector2){ 0.0f, 0.0f },
                (Vector2){ 8.0f, 8.0f },
                false);

    UpdateBullets(&testGame, 0.016f);

    CLOVE_SIZET_EQ(0, testGame.bullets.count);
    CLOVE_IS_TRUE(testGame.particles.count > 0);
}

/* [Collisioni / Combattimento] Verifica che un colpo del player abbatta il nemico, aggiorni score/highScore e spawni particelle */
CLOVE_TEST(PlayerBulletDamagesAndDestroysEnemy) {
    Enemy e = {
        .pos = { 200.0f, 200.0f },
        .size = { 32.0f, 28.0f },
        .hp = 10,
        .maxHp = 20,
        .type = ENEMY_FIGHTER
    };
    aiv_vector_add(&testGame.enemies, &e);

    SpawnBullet(&testGame.bullets,
                (Vector2){ 200.0f, 200.0f },
                (Vector2){ 0.0f, 0.0f },
                (Vector2){ 6.0f, 14.0f },
                true);

    UpdateBullets(&testGame, 0.016f);

    CLOVE_SIZET_EQ(0, testGame.bullets.count);
    CLOVE_SIZET_EQ(0, testGame.enemies.count);
    CLOVE_INT_EQ(100, testGame.score);
    CLOVE_INT_EQ(100, testGame.highScore);
    CLOVE_IS_TRUE(testGame.particles.count > 0);
}

/* [Collisioni / Danno Player] Verifica che un proiettile nemico riduca gli HP del player e attivi l'invulnerabilità */
CLOVE_TEST(EnemyBulletDamagesPlayerAndGrantsInvulnerability) {
    testGame.player.pos = (Vector2){ 300.0f, 300.0f };
    testGame.player.hp = 100;
    testGame.player.invulnTimer = 0.0f;
    testGame.player.disabledTimer = 0.0f;

    SpawnBullet(&testGame.bullets,
                (Vector2){ 300.0f, 300.0f },
                (Vector2){ 0.0f, 0.0f },
                (Vector2){ 8.0f, 8.0f },
                false);

    UpdateBullets(&testGame, 0.016f);

    CLOVE_SIZET_EQ(0, testGame.bullets.count);
    CLOVE_INT_EQ(80, testGame.player.hp);
    CLOVE_IS_TRUE(testGame.player.invulnTimer > 0.0f);
}

/* [Gameplay / Respawn] Verifica che la perdita di una vita ripristini gli HP e blocchi i controlli per 3 secondi */
CLOVE_TEST(LosingALifeRespawnsPlayerAndDisablesControlsFor3Seconds) {
    testGame.player.lives = 3;
    testGame.player.hp = 15;

    DamagePlayer(&testGame, 20);

    CLOVE_INT_EQ(STATE_PLAYING, testGame.state);
    CLOVE_INT_EQ(2, testGame.player.lives);
    CLOVE_INT_EQ(PLAYER_MAX_HP, testGame.player.hp);
    CLOVE_FLOAT_EQ(PLAYER_RESPAWN_LOCK, testGame.player.disabledTimer);
    CLOVE_FLOAT_EQ(PLAYER_RESPAWN_LOCK, testGame.player.invulnTimer);
}

/* [Macchina a Stati / Game Over] Verifica che perdere l'ultima vita porti lo stato di gioco a STATE_GAMEOVER */
CLOVE_TEST(LosingLastLifeTriggersGameOver) {
    testGame.player.lives = 1;
    testGame.player.hp = 10;

    DamagePlayer(&testGame, 20);

    CLOVE_INT_EQ(0, testGame.player.lives);
    CLOVE_INT_EQ(0, testGame.player.hp);
    CLOVE_INT_EQ(STATE_GAMEOVER, testGame.state);
}

/* [VFX / Ciclo di Vita] Verifica che le particelle scadute (life <= 0) vengano rimosse dal pool */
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

/* [Memoria / Pooling] Verifica la pre-allocazione dei pool in InitGame e l'assenza di realloc durante gli spawn */
CLOVE_TEST(InitGamePreallocatesPoolsAndReusesMemory) {
    CLOVE_SIZET_EQ(POOL_BULLETS_CAPACITY, testGame.bullets.capacity);
    CLOVE_SIZET_EQ(POOL_ENEMIES_CAPACITY, testGame.enemies.capacity);
    CLOVE_SIZET_EQ(POOL_PARTICLES_CAPACITY, testGame.particles.capacity);

    /* Verifica che spawn e rimozione riutilizzino lo stesso buffer senza realloc */
    void *initialBuffer = testGame.bullets.items;
    CLOVE_NOT_NULL(initialBuffer);

    for (int i = 0; i < 32; i++) {
        SpawnBullet(&testGame.bullets,
                    (Vector2){ 100.0f, 100.0f },
                    (Vector2){ 0.0f, -500.0f },
                    (Vector2){ 6.0f, 14.0f },
                    true);
    }

    CLOVE_PTR_EQ(initialBuffer, testGame.bullets.items);
    CLOVE_SIZET_EQ(POOL_BULLETS_CAPACITY, testGame.bullets.capacity);
}

/* [Memoria / Pooling] Verifica che il pool dei perk sia pre-allocato con la capacità prevista e parta vuoto */
CLOVE_TEST(PerksPoolReservedOnInit) {
    CLOVE_SIZET_EQ(POOL_PERKS_CAPACITY, testGame.perks.capacity);
    CLOVE_SIZET_EQ(0, testGame.perks.count);
}

/* [Gameplay / Perks] Verifica che la raccolta di PERK_LIFE, PERK_HEAL e PERK_WEAPON applichi i rispettivi bonus */
CLOVE_TEST(PerkPickupAppliesEffects) {
    testGame.state = STATE_PLAYING;
    testGame.player.lives = 2;
    testGame.player.hp = 50;
    testGame.player.weaponBoostTimer = 0.0f;
    testGame.player.disabledTimer = 0.0f;

    /* Spawna i 3 perk esattamente sopra il giocatore */
    SpawnPerk(&testGame.perks, testGame.player.pos, PERK_LIFE);
    SpawnPerk(&testGame.perks, testGame.player.pos, PERK_HEAL);
    SpawnPerk(&testGame.perks, testGame.player.pos, PERK_WEAPON);

    UpdatePerks(&testGame, 0.016f);

    CLOVE_SIZET_EQ(0, testGame.perks.count);
    CLOVE_INT_EQ(3, testGame.player.lives);
    CLOVE_INT_EQ(90, testGame.player.hp);
    CLOVE_IS_TRUE(testGame.player.weaponBoostTimer > 0.0f);
}

/* [Boss / Spawn] Verifica che SpawnBoss attivi il boss in fase di ingresso con HP base e wave registrata */
CLOVE_TEST(SpawnBossInitializesActiveStateAndHp) {
    testGame.wave = BOSS_SPAWN_EVERY_WAVES;
    SpawnBoss(&testGame);

    CLOVE_IS_TRUE(testGame.boss.active);
    CLOVE_IS_TRUE(testGame.boss.entering);
    CLOVE_INT_EQ(BOSS_BASE_HP, testGame.boss.hp);
    CLOVE_INT_EQ(BOSS_BASE_HP, testGame.boss.maxHp);
    CLOVE_INT_EQ(BOSS_SPAWN_EVERY_WAVES, testGame.boss.lastBossWave);
}

/* [Boss / Combattimento] Verifica che abbattere il boss lo disattivi, assegni il punteggio bonus e droppi un perk vita */
CLOVE_TEST(PlayerBulletDefeatsBossAndSpawnsLifePerk) {
    testGame.wave = BOSS_SPAWN_EVERY_WAVES;
    SpawnBoss(&testGame);
    testGame.boss.entering = false;
    testGame.boss.pos = (Vector2){ 320.0f, BOSS_TARGET_Y };
    testGame.boss.hp = 10;

    SpawnBullet(&testGame.bullets,
                testGame.boss.pos,
                (Vector2){ 0.0f, -500.0f },
                (Vector2){ 6.0f, 14.0f },
                true);

    UpdateBullets(&testGame, 0.016f);

    CLOVE_IS_FALSE(testGame.boss.active);
    CLOVE_INT_EQ(BOSS_SCORE_REWARD, testGame.score);
    CLOVE_SIZET_EQ(1, testGame.perks.count);
}