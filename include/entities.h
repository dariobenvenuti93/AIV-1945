/*
 * ============================================================================
 * include/entities.h - Dichiarazioni per hitbox, spawn, update e rendering
 * ============================================================================
 */
#ifndef ENTITIES_H
#define ENTITIES_H

#include "game.h"

/* Utility hitbox rettangolare centrata su pos */
Rectangle GetEntityRect(Vector2 pos, Vector2 size);

/* Funzioni di spawn (inserimento dinamico in aiv_vector_t) */
void SpawnBullet(aiv_vector_t *bullets, Vector2 pos, Vector2 vel, Vector2 size, bool fromPlayer);
void SpawnExplosion(aiv_vector_t *particles, Vector2 pos, Color baseColor, int amount);
void SpawnExplosionAnim(aiv_vector_t *explosions, Vector2 pos, bool isBig);
void SpawnEnemy(Game *g);

/* Danno al giocatore (gestisce energia, perdita vita, blocco 3s e Game Over) */
void DamagePlayer(Game *g, int amount);

/* Logica di aggiornamento (Update) */
void UpdatePlayer(Game *g, float dt);
void UpdateEnemies(Game *g, float dt);
void UpdateBullets(Game *g, float dt);
void UpdateParticles(aiv_vector_t *particles, float dt);
void UpdateExplosions(aiv_vector_t *explosions, float dt);

/* Rendering con Sprite Atlas (e fallback procedurale se assets->loaded == false) */
void DrawPlayer(const Player *p, const GameAssets *assets);
void DrawEnemy(const Enemy *e, const GameAssets *assets);
void DrawBullets(const aiv_vector_t *bullets, const GameAssets *assets);
void DrawParticles(const aiv_vector_t *particles);
void DrawExplosions(const aiv_vector_t *explosions, const GameAssets *assets);

/* Gestione dei power up */
void SpawnPerk(aiv_vector_t *perks, Vector2 pos, PerkType type);
void MaybeSpawnPerk(aiv_vector_t *perks, Vector2 pos, EnemyType killedType);
void UpdatePerks(Game *g, float dt);
void DrawPerks(const aiv_vector_t *perks, const GameAssets *assets);

#endif /* ENTITIES_H */