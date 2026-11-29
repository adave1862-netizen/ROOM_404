#include "game2.h"
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include "raylib.h"
#include "common.h"

// GAME SETTINGS
#define SCREEN_W 800
#define SCREEN_H 720
#define MAX_LIVES 5
#define MAX_HINTS 5
#define HITBOX_COUNT 5
#define HINT_DURATION 2.0f
#define HINT_FONT_SIZE 22
#define CHECK_BOX_SIZE 48.0f

static const Color BG = {14, 11, 17, 255};

// What is happening INSIDE game 2 (private to this file).
// This is separate from G_RUNNING / G_FINISHED, which only tells main.c
// whether it's time to leave.
typedef enum
{
    GAME2_PLAYING,
    GAME2_WON,
    GAME2_LOST
} Game2State;

typedef struct
{
    int lives;
    int hintsLeft;

    Rectangle hitbox[HITBOX_COUNT];
    bool active[HITBOX_COUNT];
    int found_count;

    float hintTimer;
    bool hasHint;
    float messageTimer;
    char message[64];
} Game;

static Game game;
static Game2State gameState = GAME2_PLAYING;
static char wrappedHint[256] = "";

// BACKGROUND MUSIC & SFX
static Music game2Music = {0};
static bool game2MusicLoaded = false;

static Sound correctSfx = {0};
static bool correctSfxLoaded = false;

static Sound wrongSfx = {0};
static bool wrongSfxLoaded = false;

// One text per hint. Edit these later.
static const char *hintTexts[MAX_HINTS] = {
    "HINT 1: Where lines of logic breathe life into endless possibilities.",
    "HINT 2: For eyes that seek clarity in a world full of complex codes.",
    "HINT 3: A symbol of love of a mother carried by a single flower.",
    "HINT 4: Lies in it the treasures hold, tools and memories carried to be told.",
    "HINT 5: Between its leaves you cover it with thoughts, beliefs, and things you forgot."};

static Texture2D G2_BG = {0};
static Texture2D G2_CHECK = {0};

static void hintWrap(const char *src, char *dst, int dstSize, int maxWidth, int fontSize)
{
    snprintf(dst, (size_t)dstSize, "%s", src);
    int lineStart = 0;
    int lastSpace = -1;

    for (int i = 0; dst[i] != '\0'; i++)
    {
        if (dst[i] == ' ')
            lastSpace = i;

        char saved = dst[i + 1];
        dst[i + 1] = '\0';
        int width = MeasureText(dst + lineStart, fontSize);
        dst[i + 1] = saved;

        if (width > maxWidth && lastSpace > lineStart)
        {
            dst[lastSpace] = '\n';
            lineStart = lastSpace + 1;
            lastSpace = -1;
        }
    }
}

static void SetMessage(const char *text, float seconds)
{
    snprintf(game.message, sizeof(game.message), "%s", text);
    game.messageTimer = seconds;
}

void g2Load(void)
{
    const char *bgPath = "assets/GAME ASSETS/G2 ASSET.png";
    const char *checkPath = "assets/GAME ASSETS/CHECK.png";

    if (G2_BG.id != 0)
    {
        UnloadTexture(G2_BG);
        G2_BG = (Texture2D){0};
    }

    G2_BG = LoadTexture(bgPath);
    if (G2_BG.id == 0)
        TraceLog(LOG_ERROR, "FAILED TO LOAD BG: %s", bgPath);
    else
        TraceLog(LOG_INFO, "Loaded background image: %s", bgPath);

    if (G2_CHECK.id != 0)
    {
        UnloadTexture(G2_CHECK);
        G2_CHECK = (Texture2D){0};
    }

    G2_CHECK = LoadTexture(checkPath);
    if (G2_CHECK.id == 0)
        TraceLog(LOG_ERROR, "FAILED TO LOAD CHECK: %s", checkPath);
    else
        TraceLog(LOG_INFO, "Loaded check image: %s", checkPath);
}

void G2Unload(void)
{
    if (G2_BG.id != 0)
    {
        UnloadTexture(G2_BG);
        G2_BG = (Texture2D){0};
    }

    if (G2_CHECK.id != 0)
    {
        UnloadTexture(G2_CHECK);
        G2_CHECK = (Texture2D){0};
    }

    if (correctSfxLoaded)
    {
        UnloadSound(correctSfx);
        correctSfx = (Sound){0};
        correctSfxLoaded = false;
    }

    if (wrongSfxLoaded)
    {
        UnloadSound(wrongSfx);
        wrongSfx = (Sound){0};
        wrongSfxLoaded = false;
    }

    if (game2MusicLoaded)
    {
        StopMusicStream(game2Music);
        UnloadMusicStream(game2Music);
        game2Music = (Music){0};
        game2MusicLoaded = false;
    }
}

void game2Setup(void)
{
    if (!IsAudioDeviceReady())
        InitAudioDevice();

    if (!correctSfxLoaded)
    {
        correctSfx = LoadSound("assets/SFX/CORRECT.wav");
        if (correctSfx.frameCount == 0)
        {
            TraceLog(LOG_ERROR, "GAME2: FAILED TO LOAD SFX: assets/SFX/CORRECT.wav");
        }
        else
        {
            SetSoundVolume(correctSfx, 0.8f);
            correctSfxLoaded = true;
        }
    }

    if (!wrongSfxLoaded)
    {
        wrongSfx = LoadSound("assets/SFX/WRONG.wav");
        if (wrongSfx.frameCount == 0)
        {
            TraceLog(LOG_ERROR, "GAME2: FAILED TO LOAD SFX: assets/SFX/WRONG.wav");
        }
        else
        {
            SetSoundVolume(wrongSfx, 0.8f);
            wrongSfxLoaded = true;
        }
    }

    if (!game2MusicLoaded)
    {
        game2Music = LoadMusicStream("assets/music/GAME2.mp3");
        if (game2Music.stream.buffer == NULL)
        {
            TraceLog(LOG_ERROR, "GAME2: FAILED TO LOAD MUSIC: assets/music/GAME2.mp3");
        }
        else
        {
            game2Music.looping = true;
            SetMusicVolume(game2Music, 0.8f);
            game2MusicLoaded = true;
            PlayMusicStream(game2Music);
        }
    }
    else if (game2Music.stream.buffer != NULL)
    {
        game2Music.looping = true;
        PlayMusicStream(game2Music);
    }

    g2Load();

    gameState = GAME2_PLAYING;

    game.hitbox[0] = (Rectangle){200, 612, 55, 28};   // GRAY
    game.hitbox[1] = (Rectangle){713, 148, 25, 120};  // BLUE GOOD
    game.hitbox[2] = (Rectangle){312, 581, 100, 100}; // RED GOOD
    game.hitbox[3] = (Rectangle){630, 420, 75, 25};   // BLACK GOOD
    game.hitbox[4] = (Rectangle){145, 435, 85, 70};   // YELLOW

    for (int i = 0; i < HITBOX_COUNT; i++)
    {
        game.active[i] = false;
    }

    game.lives = MAX_LIVES;
    game.hintsLeft = MAX_HINTS;
    game.found_count = 0;
    game.hintTimer = 0.0f;
    game.hasHint = false;
    wrappedHint[0] = '\0';

    SetMessage("Find the hidden key! Press H for a hint.", 4.0f);
}

// Everything that happens while the player is actually playing.
static void UpdatePlaying(void)
{
    float dt = GetFrameTime();

    if (game.messageTimer > 0)
        game.messageTimer -= dt;
    if (game.hintTimer > 0)
        game.hintTimer -= dt;

    // Hint: only if one is left and the previous one isn't still showing.
    if (IsKeyPressed(KEY_H) && game.hintsLeft > 0 && game.hintTimer <= 0)
    {
        int hintIndex = MAX_HINTS - game.hintsLeft;
        hintWrap(hintTexts[hintIndex], wrappedHint, sizeof(wrappedHint), SCREEN_W - 120, HINT_FONT_SIZE);
        game.hasHint = true;
        game.hintsLeft--;
        game.hintTimer = HINT_DURATION;
    }

    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        return;

    Vector2 mouse = GetMousePosition();
    bool hitSomething = false;

    for (int i = 0; i < HITBOX_COUNT; i++)
    {
        if (CheckCollisionPointRec(mouse, game.hitbox[i]))
        {
            hitSomething = true;

            if (!game.active[i])
            {
                game.active[i] = true;
                game.found_count++;
            }
            break;
        }
    }

    if (hitSomething)
    {
        if (correctSfxLoaded && correctSfx.frameCount > 0)
            PlaySound(correctSfx);

        if (game.found_count >= HITBOX_COUNT)
            gameState = GAME2_WON;
    }
    else
    {
        if (wrongSfxLoaded && wrongSfx.frameCount > 0)
            PlaySound(wrongSfx);

        game.lives--;

        if (game.lives <= 0)
        {
            game.lives = 0;
            gameState = GAME2_LOST;
        }
        else
        {
            SetMessage("Nothing here... keep looking!", 1.5f);
        }
    }
}

// Returns G_FINISHED only when the player has won AND clicked to continue.
int game2Update(void)
{
    if (game2MusicLoaded && game2Music.stream.buffer != NULL)
    {
        UpdateMusicStream(game2Music);
    }

    switch (gameState)
    {
    case GAME2_PLAYING:
        UpdatePlaying();
        break;

    case GAME2_WON:
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsKeyPressed(KEY_SPACE))
            return G_FINISHED;
        break;

    case GAME2_LOST:
        if (IsKeyPressed(KEY_R))
            game2Setup();
        break;
    }

    return G_RUNNING;
}

static void DrawWrappedHint(const char *text, int centerY, int fontSize)
{
    const int lineSpacing = fontSize + 6;
    const int maxLines = 8;
    char lines[8][128];
    int lineCount = 0;
    int start = 0;

    for (int i = 0;; i++)
    {
        if (text[i] == '\n' || text[i] == '\0')
        {
            int len = i - start;
            if (len >= 128)
                len = 127;
            memcpy(lines[lineCount], text + start, (size_t)len);
            lines[lineCount][len] = '\0';
            lineCount++;

            if (text[i] == '\0' || lineCount >= maxLines)
                break;
            start = i + 1;
        }
    }

    int maxLineW = 0;
    for (int i = 0; i < lineCount; i++)
    {
        int w = MeasureText(lines[i], fontSize);
        if (w > maxLineW)
            maxLineW = w;
    }

    int totalH = lineCount * lineSpacing - 6;
    int boxX = (SCREEN_W - maxLineW) / 2 - 20;
    int boxY = centerY - totalH / 2 - 12;
    int boxW = maxLineW + 40;
    int boxH = totalH + 24;

    DrawRectangle(boxX, boxY, boxW, boxH, (Color){0, 0, 0, 185});

    for (int i = 0; i < lineCount; i++)
    {
        int w = MeasureText(lines[i], fontSize);
        int x = (SCREEN_W - w) / 2;
        int y = boxY + 12 + i * lineSpacing;
        DrawText(lines[i], x, y, fontSize, ORANGE);
    }
}

static void DrawCheckAtHitbox(Rectangle hb)
{
    float boxW = CHECK_BOX_SIZE;
    float boxH = CHECK_BOX_SIZE;

    if (boxW > SCREEN_W)
        boxW = (float)SCREEN_W;
    if (boxH > SCREEN_H)
        boxH = (float)SCREEN_H;

    float x = hb.x;
    float y = hb.y;

    if (x < 0.0f)
        x = 0.0f;
    if (y < 0.0f)
        y = 0.0f;
    if (x + boxW > SCREEN_W)
        x = (float)SCREEN_W - boxW;
    if (y + boxH > SCREEN_H)
        y = (float)SCREEN_H - boxH;

    if (G2_CHECK.id != 0)
    {
        Rectangle src = {0.0f, 0.0f, (float)G2_CHECK.width, (float)G2_CHECK.height};
        Rectangle dst = {x, y, boxW, boxH};
        DrawTexturePro(G2_CHECK, src, dst, (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
    }
    else
    {
        DrawRectangleLinesEx((Rectangle){x, y, boxW, boxH}, 2.0f, GREEN);
    }
}

void game2Draw(void)
{
    if (G2_BG.id != 0)
    {
        Rectangle src = {0, 0, (float)G2_BG.width, (float)G2_BG.height};
        Rectangle dst = {0, 0, (float)SCREEN_W, (float)SCREEN_H};
        DrawTexturePro(G2_BG, src, dst, (Vector2){0, 0}, 0.0f, WHITE);
    }
    else
    {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, BG);
    }

    // Draw check mark at found hitbox positions using a uniform check box size
    for (int i = 0; i < HITBOX_COUNT; i++)
    {
        if (game.active[i])
        {
            DrawCheckAtHitbox(game.hitbox[i]);
        }
    }

    // HUD
    DrawText(
        TextFormat("LIVES: %d / %d   HINTS LEFT: %d", game.lives, MAX_LIVES, game.hintsLeft),
        20, 55, 20, RAYWHITE);

    // Short message at the bottom (only while playing)
    if (gameState == GAME2_PLAYING && game.messageTimer > 0)
    {
        int w = MeasureText(game.message, 24);
        DrawText(game.message, (SCREEN_W - w) / 2, 540, 24, YELLOW);
    }

    // Hint text in the middle of the screen
    if (gameState == GAME2_PLAYING && game.hintTimer > 0 && game.hasHint)
    {
        DrawWrappedHint(wrappedHint, SCREEN_H / 2, HINT_FONT_SIZE);
    }

    // Win screen
    if (gameState == GAME2_WON)
    {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, (Color){0, 0, 0, 200});

        const char *title = "YOU FOUND THEM ALL!";
        const char *sub = "Click to continue";

        DrawText(title, (SCREEN_W - MeasureText(title, 40)) / 2, 300, 40, YELLOW);
        DrawText(sub, (SCREEN_W - MeasureText(sub, 22)) / 2, 360, 22, RAYWHITE);
    }

    // Game over screen
    if (gameState == GAME2_LOST)
    {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, (Color){0, 0, 0, 220});

        const char *title = "OUT OF LIVES!";
        const char *sub = "Press [R] to try again";

        DrawText(title, (SCREEN_W - MeasureText(title, 40)) / 2, 300, 40, RED);
        DrawText(sub, (SCREEN_W - MeasureText(sub, 22)) / 2, 360, 22, RAYWHITE);
    }
}

void game2Unload(void)
{
    G2Unload();
}