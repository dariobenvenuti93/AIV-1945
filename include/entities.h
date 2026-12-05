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
void SpawnEnemy(Game *g);

/* Danno al giocatore (gestisce energia, perdita vita, blocco 3s e Game Over) */
void DamagePlayer(Game *g, int amount);

/* Logica di aggiornamento (Update) */
void UpdatePlayer(Game *g, float dt);
void UpdateEnemies(Game *g, float dt);
void UpdateBullets(Game *g, float dt);
void UpdateParticles(aiv_vector_t *particles, float dt);

/* Rendering (const pointers = sola lettura) */
void DrawPlayer(const Player *p);
void DrawEnemy(const Enemy *e);
void DrawBullets(const aiv_vector_t *bullets);
void DrawParticles(const aiv_vector_t *particles);

#endif /* ENTITIES_H */