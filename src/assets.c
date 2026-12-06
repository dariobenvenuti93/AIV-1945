/*
 * ============================================================================
 * src/assets.c - Caricamento 1945_atlas.png, rimozione sfondo, Window Icon
 *                e mappatura dei rettangoli dell'atlas (1024x768 scalabile)
 * ============================================================================
 */
#include "assets.h"
#include <string.h>

/* Converte una coordinata sullo sheet base 1024x768 alle dimensioni reali del PNG */
static Rectangle AtlasRect(float x, float y, float w, float h, float sx, float sy) {
    return (Rectangle){
        .x = x * sx,
        .y = y * sy,
        .width = w * sx,
        .height = h * sy
    };
}

static const char *FindAtlasPath(void) {
    static const char *candidates[] = {
        "assets/1945_atlas.png",
        "assets/sprites/1945_atlas.png",
        "assets/images/1945_atlas.png"
    };

    for (size_t i = 0; i < sizeof(candidates) / sizeof(candidates[0]); i++) {
        if (FileExists(candidates[i])) {
            return candidates[i];
        }
    }
    return NULL;
}

void InitGameAssets(GameAssets *assets) {
    if (!assets) {
        return;
    }

    memset(assets, 0, sizeof(*assets));

    if (!IsWindowReady()) {
        return; /* Sicuro negli unit test headless */
    }

    const char *path = FindAtlasPath();
    if (!path) {
        TraceLog(LOG_WARNING, "ASSETS: 1945_atlas.png non trovato in assets/ (uso fallback procedurale)");
        return;
    }

    Image img = LoadImage(path);
    if (img.data == NULL) {
        TraceLog(LOG_WARNING, "ASSETS: impossibile decodificare %s", path);
        return;
    }

    float sx = (float)img.width / 1024.0f;
    float sy = (float)img.height / 768.0f;

    /* Se le celle hanno sfondo bianco opaco (non ancora trasparente), rendilo trasparente */
    int sampleX = (int)(5.0f * sx);
    int sampleY = (int)(5.0f * sy);
    if (sampleX < img.width && sampleY < img.height) {
        Color bg = GetImageColor(img, sampleX, sampleY);
        if (bg.a == 255 && bg.r > 245 && bg.g > 245 && bg.b > 245) {
            ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
            ImageColorReplace(&img, bg, BLANK);
        }
    }

    /* BONUS Window Icon (slide p. 13): ritaglia il P-38 del giocatore e libera subito l'Image */
    Rectangle iconSrc = AtlasRect(5.0f, 401.0f, 63.0f, 63.0f, sx, sy);
    Image iconImg = ImageFromImage(img, iconSrc);
    if (iconImg.data != NULL) {
        SetWindowIcon(iconImg);
        UnloadImage(iconImg);
    }

    assets->atlas = LoadTextureFromImage(img);
    UnloadImage(img); /* La copia in RAM non serve piu: ora la texture e' in GPU */

    if (assets->atlas.id == 0) {
        TraceLog(LOG_WARNING, "ASSETS: creazione Texture2D fallita");
        return;
    }

    SetTextureFilter(assets->atlas, TEXTURE_FILTER_POINT);
    assets->loaded = true;
    TraceLog(LOG_INFO, "ASSETS: caricato %s (%dx%d)", path, assets->atlas.width, assets->atlas.height);

    /* ---- Player P-38 giallo (3 frame animazione eliche, riga y=400, celle 65x65) ---- */
    for (int i = 0; i < PLAYER_ANIM_FRAMES; i++) {
        assets->playerFrames[i] = AtlasRect(5.0f + i * 66.0f, 401.0f, 63.0f, 63.0f, sx, sy);
    }

    /* ---- Nemici piccoli (celle 32x32, colonna 4 = orientati verso il basso) ---- */
    assets->enemyFighter  = AtlasRect(137.0f, 104.0f, 30.0f, 30.0f, sx, sy); /* Bianco/rosso */
    assets->enemyDiagonal = AtlasRect(137.0f,  38.0f, 30.0f, 30.0f, sx, sy); /* Blu */
    assets->enemyZigzag   = AtlasRect(137.0f,  71.0f, 30.0f, 30.0f, sx, sy); /* Verde */

    /* ---- Bombardiere medio bianco/rosso (3 frame eliche, y=235, celle 65x65) ---- */
    for (int i = 0; i < BOMBER_ANIM_FRAMES; i++) {
        assets->enemyBomberFrames[i] = AtlasRect(368.0f + i * 66.0f, 236.0f, 63.0f, 63.0f, sx, sy);
    }

    /* Bombardiere Boss (riga in alto, ultimo sprite grande a destra) */
    assets->boss = (Rectangle){ 798.0f, 6.0f, 94.0f, 94.0f };

    /* ---- Proiettili (riga y=169 per player, colonna x=268 per nemici) ---- */
    assets->bulletPlayer = AtlasRect(38.0f, 170.0f, 30.0f, 30.0f, sx, sy);
    assets->bulletEnemy  = AtlasRect(269.0f, 104.0f, 30.0f, 30.0f, sx, sy);

    /* ---- Esplosioni piccole (6 frame, y=169, celle 32x32) ---- */
    for (int i = 0; i < EXPLOSION_SMALL_FRAMES; i++) {
        assets->explosionSmall[i] = AtlasRect(71.0f + i * 33.0f, 170.0f, 30.0f, 30.0f, sx, sy);
    }

    /* ---- Esplosioni grandi (7 frame, y=301, celle 65x65) ---- */
    for (int i = 0; i < EXPLOSION_BIG_FRAMES; i++) {
        assets->explosionBig[i] = AtlasRect(5.0f + i * 66.0f, 302.0f, 63.0f, 63.0f, sx, sy);
    }

    /* ---- Sfondo mare (tile blu 32x32 a x=268, y=367) ---- */
    assets->seaTile = AtlasRect(269.0f, 368.0f, 30.0f, 30.0f, sx, sy);

    /* ---- 3 Isole randomizzate (y=499, x=103/169/235, celle 65x65) ---- */
    for (int i = 0; i < ISLAND_SPRITE_COUNT; i++) {
        assets->islands[i] = AtlasRect(104.0f + i * 66.0f, 500.0f, 60.0f, 63.0f, sx, sy);
    }

    /* ---- Icona vite HUD (mini P-38 a x=136, y=202) e loghi 1945 ---- */
    assets->lifeIcon = AtlasRect(137.0f, 203.0f, 30.0f, 30.0f, sx, sy);
    assets->hudLogo  = AtlasRect(704.0f, 404.0f, 115.0f, 58.0f, sx, sy);
    assets->menuLogo = AtlasRect(103.0f, 576.0f, 278.0f, 140.0f, sx, sy);

    /* Icone Perk (griglia 32x32 con margine 1px contro il bleeding) */
    assets->perks[0] = (Rectangle){ 203.0f, 236.0f, 30.0f, 30.0f }; /* LIFE (icona aereo/razzo) */
    assets->perks[1] = (Rectangle){ 170.0f, 269.0f, 30.0f, 30.0f }; /* HEAL (icona stella) */
    assets->perks[2] = (Rectangle){ 236.0f, 236.0f, 30.0f, 30.0f }; /* WEAPON (icona POW) */}

void UnloadGameAssets(GameAssets *assets) {
    if (!assets || !assets->loaded || !IsWindowReady()) {
        return;
    }

    UnloadTexture(assets->atlas);
    assets->atlas.id = 0;
    assets->loaded = false;
}