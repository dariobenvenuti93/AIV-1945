/*
* ============================================================================
 * include/audio.h - Gestione musica di sottofondo ed effetti sonori (raylib)
 * ============================================================================
 */
#ifndef AUDIO_H
#define AUDIO_H

#include "raylib.h"
#include <stdbool.h>

typedef struct {
    Music bgm;
    Sound explosionEnemy;
    Sound explosionPlayer;
    Sound shoot;

    bool hasBgm;
    bool hasExplosionEnemy;
    bool hasExplosionPlayer;
    bool hasShoot;
    bool muted;
} GameAudio;

/* Inizializzazione, aggiornamento stream e rilascio memoria audio */
void InitGameAudio(GameAudio *audio);
void UpdateGameAudio(GameAudio *audio);
void UnloadGameAudio(GameAudio *audio);

/* Controllo mute (tasto M) */
void ToggleAudioMute(GameAudio *audio);

/* Riproduzione effetti sonori (sicure anche negli unit test senza audio device) */
void PlayShootSound(const GameAudio *audio);
void PlayEnemyExplosionSound(const GameAudio *audio);
void PlayPlayerExplosionSound(const GameAudio *audio);

#endif /* AUDIO_H */