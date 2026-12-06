/*
* ============================================================================
 * include/assets.h - Gestione Sprite Atlas (BONUS) e Window Icon (BONUS)
 * ============================================================================
 */
#ifndef ASSETS_H
#define ASSETS_H

#include "raylib.h"
#include <stdbool.h>

#define PLAYER_ANIM_FRAMES        3
#define BOMBER_ANIM_FRAMES        3
#define EXPLOSION_SMALL_FRAMES    6
#define EXPLOSION_BIG_FRAMES      7
#define ISLAND_SPRITE_COUNT       3

typedef struct {
    Texture2D atlas;
    bool loaded;

    Rectangle playerFrames[PLAYER_ANIM_FRAMES];

    Rectangle enemyFighter;
    Rectangle enemyDiagonal;
    Rectangle enemyZigzag;
    Rectangle enemyBomberFrames[BOMBER_ANIM_FRAMES];

    Rectangle boss;

    Rectangle bulletPlayer;
    Rectangle bulletEnemy;

    Rectangle explosionSmall[EXPLOSION_SMALL_FRAMES];
    Rectangle explosionBig[EXPLOSION_BIG_FRAMES];

    Rectangle seaTile;
    Rectangle islands[ISLAND_SPRITE_COUNT];

    Rectangle lifeIcon;
    Rectangle hudLogo;
    Rectangle menuLogo;

    Rectangle perks[3]; /* 0 = LIFE, 1 = HEAL, 2 = WEAPON (POW) */
} GameAssets;

/* Carica l'atlas, imposta la Window Icon e calcola tutti i rettangoli sorgente */
void InitGameAssets(GameAssets *assets);

/* Libera la texture GPU dell'atlas (chiamare PRIMA di CloseWindow) */
void UnloadGameAssets(GameAssets *assets);

#endif /* ASSETS_H */