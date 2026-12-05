/*
* ============================================================================
 * src/main.c - Entry point minimale per 1945 Arcade Clone (C99 + raylib)
 * ============================================================================
 */
#include "raylib.h"
#include "game.h"

int main(void) {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "1945");
    InitAudioDevice();
    SetTargetFPS(60);

    Game game;
    InitGame(&game);
    InitGameAssets(&game.assets);
    InitGameAudio(&game.audio);

    while (!WindowShouldClose() && !game.shouldQuit) {
        float dt = GetFrameTime();
        if (dt > 0.05f) {
            dt = 0.05f; /* Previene il tunneling se la finestra viene trascinata */
        }

        UpdateGame(&game, dt);
        DrawGame(&game);
    }

    /* Chiusura in ordine inverso all'inizializzazione: zero memory leak */
    UnloadGameAudio(&game.audio);
    UnloadGameAssets(&game.assets);
    DestroyGame(&game);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}