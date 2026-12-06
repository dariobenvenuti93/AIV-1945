/*
 * ============================================================================
 * include/game.h - Tipi di dato condivisi e stato del gioco
 * ============================================================================
 */
#ifndef GAME_H
#define GAME_H

#include "raylib.h"
#include "aiv_vector.h"
#include "audio.h"
#include "assets.h"
#include <stdbool.h>

/* ============================================================================
 * COSTANTI DI CONFIGURAZIONE (Target 640x480 + barra HUD inferiore)
 * ============================================================================ */
#define SCREEN_WIDTH         640
#define SCREEN_HEIGHT        480
#define HUD_HEIGHT           68
#define PLAYFIELD_HEIGHT     (SCREEN_HEIGHT - HUD_HEIGHT)

#define INITIAL_CLOUDS       10
#define INITIAL_ISLANDS      4

/* Capacità pre-allocate per il pooling di proiettili, nemici e particelle */
#define POOL_BULLETS_CAPACITY       128
#define POOL_ENEMIES_CAPACITY       64
#define POOL_PARTICLES_CAPACITY     256
#define POOL_EXPLOSIONS_CAPACITY    32

#define PLAYER_SPEED         260.0f
#define PLAYER_FIRE_RATE     0.16f
#define PLAYER_START_LIVES   3
#define PLAYER_MAX_HP        100
#define PLAYER_RESPAWN_LOCK  3.0f

/* Costanti per i power ups */
#define POOL_PERKS_CAPACITY      16
#define PLAYER_MAX_LIVES         5
#define PERK_WEAPON_DURATION     8.0f

/* Costanti Boss */
#define BOSS_SPAWN_EVERY_WAVES   3
#define BOSS_BASE_HP             400
#define BOSS_SCORE_REWARD        1500
#define BOSS_TARGET_Y            82.0f

/* ============================================================================
 * TIPI DI DATO (enum e typedef struct)
 * ============================================================================ */
typedef enum {
    STATE_MENU = 0,
    STATE_PLAYING,
    STATE_GAMEOVER
} GameState;

typedef enum {
    ENEMY_FIGHTER = 0, /* Scende dritto */
    ENEMY_DIAGONAL,    /* Scende in diagonale */
    ENEMY_ZIGZAG,      /* Traiettoria sinusoidale con sinf() */
    ENEMY_BOMBER       /* Lento, resistente, spara a ventaglio */
} EnemyType;

typedef struct {
    Vector2 pos;
    Vector2 size;
    int lives;
    int hp;
    int maxHp;
    float fireCooldown;
    float invulnTimer;
    float disabledTimer; /* Controlli bloccati 3s dopo aver perso una vita */
    float propAnim;
    float weaponBoostTimer; /* > 0: sparo triplo potenziato attivo */
} Player;

typedef struct {
    Vector2 pos;
    Vector2 vel;
    Vector2 size;
    bool fromPlayer;
} Bullet;

typedef struct {
    Vector2 pos;
    Vector2 vel;
    Vector2 size;
    float baseX;
    float age;
    int hp;
    int maxHp;
    float fireTimer;
    EnemyType type;
} Enemy;

typedef struct {
    bool active;
    bool entering;     /* true mentre scende dall'alto fino a BOSS_TARGET_Y */
    Vector2 pos;
    Vector2 size;
    float vx;
    int hp;
    int maxHp;
    float fireTimer;
    float burstTimer;
    float hitFlash;    /* Breve flash bianco quando colpito */
    int lastBossWave;  /* Evita di respawnare il boss nella stessa wave */
} Boss;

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
    float timer;
    float frameDuration;
    int frame;
    int maxFrames;
    bool isBig;
} ExplosionAnim;

typedef struct {
    Vector2 pos;
    float speed;
    int spriteIndex;
} Island;

typedef struct {
    Vector2 pos;
    float speed;
    float scale;
    float alpha;
} Cloud;

/* Struct principale: tutte le collezioni usano aiv_vector_t */
typedef struct {
    GameState state;
    int menuSelection; /* 0 = PLAY, 1 = EXIT */
    bool shouldQuit;

    Player player;
    GameAudio audio;
    GameAssets assets;
    Boss boss;

    aiv_vector_t bullets;       /* Bullet */
    aiv_vector_t enemies;       /* Enemy */
    aiv_vector_t particles;     /* Particle */
    aiv_vector_t explosions;    /* ExplosionAnim */
    aiv_vector_t islands;       /* Island */
    aiv_vector_t clouds;        /* Cloud */
    aiv_vector_t perks;         /* Perk */

    int score;
    int highScore;
    int wave;
    float spawnTimer;
    float seaScroll;
} Game;

/* Strutture per i power ups */
typedef enum {
    PERK_LIFE = 0,   /* +1 Vita */
    PERK_HEAL,       /* +40 Energia */
    PERK_WEAPON      /* Sparo triplo temporaneo (POW) */
} PerkType;

typedef struct {
    Vector2 pos;
    Vector2 vel;
    Vector2 size;
    PerkType type;
    float animTimer;
} Perk;

/* ============================================================================
 * INTERFACCIA PUBBLICA DEL MODULO GAME
 * ============================================================================ */
void InitGame(Game *g);
void ResetGame(Game *g);
void UpdateGame(Game *g, float dt);
void DrawGame(const Game *g);
void DestroyGame(Game *g);

#endif /* GAME_H */