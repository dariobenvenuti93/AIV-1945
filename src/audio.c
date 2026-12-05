/*
 * ============================================================================
 * src/audio.c - Caricamento MP3, streaming BGM, FX e cleanup della memoria
 * ============================================================================
 */
#include "audio.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

/* Genera un breve effetto sparo arcade 8-bit in memoria se manca un file MP3 */
static Sound CreateProceduralShootSound(void) {
    const unsigned int sampleRate = 44100;
    const unsigned int sampleCount = sampleRate / 12; /* ~83 ms */
    Sound s = { 0 };

    short *samples = (short *)malloc(sampleCount * sizeof(short));
    if (!samples) {
        return s;
    }

    float phase = 0.0f;
    for (unsigned int i = 0; i < sampleCount; i++) {
        float t = (float)i / (float)sampleCount;
        float freq = 920.0f - 620.0f * t;
        phase += (2.0f * PI * freq) / (float)sampleRate;

        float env = (1.0f - t) * (1.0f - t);
        float square = (sinf(phase) >= 0.0f) ? 1.0f : -1.0f;
        samples[i] = (short)(square * env * 0.22f * 32767.0f);
    }

    Wave wave = {
        .frameCount = sampleCount,
        .sampleRate = sampleRate,
        .sampleSize = 16,
        .channels = 1,
        .data = samples
    };

    s = LoadSoundFromWave(wave);
    free(samples); /* I dati PCM sono stati copiati nel buffer audio di raylib */
    return s;
}

void InitGameAudio(GameAudio *audio) {
    if (!audio) {
        return;
    }

    memset(audio, 0, sizeof(*audio));

    if (!IsAudioDeviceReady()) {
        return;
    }

    if (FileExists("assets/audio/background.mp3")) {
        audio->bgm = LoadMusicStream("assets/audio/background.mp3");
        audio->bgm.looping = true;
        SetMusicVolume(audio->bgm, 0.15f);
        PlayMusicStream(audio->bgm);
        audio->hasBgm = true;
        TraceLog(LOG_INFO, "AUDIO: background.mp3 caricato (frames=%u)", audio->bgm.frameCount);
    } else {
        TraceLog(LOG_WARNING, "AUDIO: file non trovato -> assets/audio/background.mp3");
    }

    if (FileExists("assets/audio/snd_explosion1.wav")) {
        audio->explosionEnemy = LoadSound("assets/audio/snd_explosion1.wav");
        SetSoundVolume(audio->explosionEnemy, 0.15f);
        audio->hasExplosionEnemy = true;
        TraceLog(LOG_INFO, "AUDIO: snd_explosion1.mp3 caricato (frames=%u)", audio->explosionEnemy.frameCount);
    } else {
        TraceLog(LOG_WARNING, "AUDIO: file non trovato -> assets/audio/snd_explosion1.wav");
    }

    if (FileExists("assets/audio/snd_explosion2.wav")) {
        audio->explosionPlayer = LoadSound("assets/audio/snd_explosion2.wav");
        SetSoundVolume(audio->explosionPlayer, 0.05f);
        audio->hasExplosionPlayer = true;
        TraceLog(LOG_INFO, "AUDIO: snd_explosion2.mp3 caricato (frames=%u)", audio->explosionPlayer.frameCount);
    } else {
        TraceLog(LOG_WARNING, "AUDIO: file non trovato -> assets/audio/snd_explosion2.wav");
    }

    if (FileExists("assets/audio/snd_shoot.mp3")) {
        audio->shoot = LoadSound("assets/audio/snd_shoot.mp3");
        SetSoundVolume(audio->shoot, 0.2f);
        audio->hasShoot = true;
    } else {
        audio->shoot = CreateProceduralShootSound();
        SetSoundVolume(audio->shoot, 0.35f);
        audio->hasShoot = (audio->shoot.frameCount > 0);
    }
}

void UpdateGameAudio(GameAudio *audio) {
    if (!audio || !audio->hasBgm || audio->muted || !IsAudioDeviceReady()) {
        return;
    }
    UpdateMusicStream(audio->bgm);
}

void ToggleAudioMute(GameAudio *audio) {
    if (!audio || !IsAudioDeviceReady()) {
        return;
    }

    audio->muted = !audio->muted;
    if (audio->hasBgm) {
        if (audio->muted) {
            PauseMusicStream(audio->bgm);
        } else {
            ResumeMusicStream(audio->bgm);
        }
    }
}

void PlayShootSound(const GameAudio *audio) {
    if (!audio || audio->muted || !audio->hasShoot || !IsAudioDeviceReady()) {
        return;
    }
    PlaySound(audio->shoot);
}

void PlayEnemyExplosionSound(const GameAudio *audio) {
    if (!audio || audio->muted || !audio->hasExplosionEnemy || !IsAudioDeviceReady()) {
        return;
    }
    PlaySound(audio->explosionEnemy);
}

void PlayPlayerExplosionSound(const GameAudio *audio) {
    if (!audio || audio->muted || !audio->hasExplosionPlayer || !IsAudioDeviceReady()) {
        return;
    }
    PlaySound(audio->explosionPlayer);
}

void UnloadGameAudio(GameAudio *audio) {
    if (!audio || !IsAudioDeviceReady()) {
        return;
    }

    if (audio->hasBgm) {
        StopMusicStream(audio->bgm);
        UnloadMusicStream(audio->bgm);
        audio->hasBgm = false;
    }

    if (audio->hasExplosionEnemy) {
        UnloadSound(audio->explosionEnemy);
        audio->hasExplosionEnemy = false;
    }

    if (audio->hasExplosionPlayer) {
        UnloadSound(audio->explosionPlayer);
        audio->hasExplosionPlayer = false;
    }

    if (audio->hasShoot) {
        UnloadSound(audio->shoot);
        audio->hasShoot = false;
    }
}