/*
* ============================================================================
 * src/main.c - Entry point minimale per 1945 Arcade Clone (C99 + raylib)
 * ============================================================================
 */
#include "raylib.h"
#include "game.h"

#define WINDOW_SCALE 2.5

int main(void) {
    InitWindow(SCREEN_WIDTH * WINDOW_SCALE, SCREEN_HEIGHT * WINDOW_SCALE, "1945");
    InitAudioDevice();
    SetTargetFPS(60);

    /* Render target virtuale 640x480 con filtro Point per pixel art nitida */
    RenderTexture2D target = LoadRenderTexture(SCREEN_WIDTH, SCREEN_HEIGHT);
    SetTextureFilter(target.texture, TEXTURE_FILTER_POINT);

    Game game = {0};
    InitGame(&game);
    InitGameAssets(&game.assets);
    InitGameAudio(&game.audio);

    Rectangle srcRect = {
        0.0f, 0.0f,
        (float)target.texture.width,
        -(float)target.texture.height /* Y invertita per OpenGL RenderTexture */
    };
    Rectangle dstRect = {
        0.0f, 0.0f,
        (float)(SCREEN_WIDTH * WINDOW_SCALE),
        (float)(SCREEN_HEIGHT * WINDOW_SCALE)
    };

    while (!WindowShouldClose() && !game.shouldQuit) {
        float dt = GetFrameTime();
        if (dt > 0.05f) dt = 0.05f; /* Clamp anti-tunneling se la finestra viene trascinata */

        UpdateGameAudio(&game.audio);
        UpdateGame(&game, dt);

        /* 1. Disegna il gioco nel buffer interno 640x480 */
        BeginTextureMode(target);
        ClearBackground(BLACK);
        DrawGame(&game);
        EndTextureMode();

        /* 2. Scala il buffer */
        BeginDrawing();
        ClearBackground(BLACK);
        DrawTexturePro(target.texture, srcRect, dstRect, (Vector2){ 0.0f, 0.0f }, 0.0f, WHITE);
        EndDrawing();
    }

    /* Chiusura in ordine inverso all'inizializzazione: zero memory leak */
    UnloadRenderTexture(target);
    UnloadGameAudio(&game.audio);
    UnloadGameAssets(&game.assets);
    DestroyGame(&game);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}