#ifndef ENTITIES_H
#define ENTITIES_H

#include "game.h"

/* 1. Spawn: aggiungono elementi ai vettori */
void SpawnBullet(aiv_vector_t *bullets, Vector2 pos, Vector2 vel, float radius, bool fromPlayer);
void SpawnExplosion(aiv_vector_t *particles, Vector2 pos, Color baseColor, int amount);
void SpawnEnemy(Game *g);

/* 2. Update: modificano lo stato di gioco */
void UpdatePlayer(Game *g, float dt);
void UpdateEnemies(Game *g, float dt);
void UpdateBullets(Game *g, float dt);
void UpdateParticles(aiv_vector_t *particles, float dt);

/* 3. Draw: sola lettura (const pointer!) */
void DrawPlayer(const Player *p);
void DrawEnemy(const Enemy *e);
void DrawBullets(const aiv_vector_t *bullets);
void DrawParticles(const aiv_vector_t *particles);

#endif /* ENTITIES_H */