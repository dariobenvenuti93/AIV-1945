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

void InitGame(Game *g);
void ResetGame(Game *g);
void UpdateGame(Game *g, float dt);
void DrawGame(const Game *g);
void DestroyGame(Game *g);

#endif /* GAME_H */