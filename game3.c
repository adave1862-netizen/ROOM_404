#include "raylib.h"
#include "game3.h"
#include "common.h"
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include <stdbool.h>

#ifndef SCREEN_WIDTH
#define SCREEN_WIDTH 800
#endif
#ifndef SCREEN_HEIGHT
#define SCREEN_HEIGHT 720
#endif
#define ANSWER "MOTHER"
#define HINT "HINT: The first home before the world, the love that never asks to be repaid."
#define MAX_TRIALS 3
#define HINT_AFTER_WRONG 2

static const Color BG = {14, 11, 17, 255};
static const Color PANEL = {31, 24, 34, 255};
static Texture2D G3_BG = {0};

// BACKGROUND MUSIC & SFX
static Music game3Music = {0};
static bool game3MusicLoaded = false;

static Sound typeSfx = {0};
static bool typeSfxLoaded = false;

static char input[sizeof(ANSWER)] = "";
static int inputLen = 0;
static int wrongCount = 0;
static bool showWrong = false;
static bool solved = false;
static float solvedTimer = 0.0f;
static float gameOverTimer = 0.0f;

static void DrawCentered(const char *text, int y, int fontSize, Color color)
{
    DrawText(text, SCREEN_WIDTH / 2 - MeasureText(text, fontSize) / 2,
             y, fontSize, color);
}

static void G3Load(void)
{
    const char *bgPath = "assets/GAME ASSETS/G3 ASSET.png";

    if (G3_BG.id != 0)
    {
        UnloadTexture(G3_BG);
        G3_BG = (Texture2D){0};
    }

    G3_BG = LoadTexture(bgPath);
    if (G3_BG.id == 0)
        TraceLog(LOG_ERROR, "FAILED TO LOAD BG: %s", bgPath);
    else
        TraceLog(LOG_INFO, "Loaded background image: %s", bgPath);
}

void G3Unload(void)
{
    if (G3_BG.id != 0)
    {
        UnloadTexture(G3_BG);
        G3_BG = (Texture2D){0};
    }

    if (typeSfxLoaded)
    {
        UnloadSound(typeSfx);
        typeSfx = (Sound){0};
        typeSfxLoaded = false;
    }

    if (game3MusicLoaded)
    {
        StopMusicStream(game3Music);
        UnloadMusicStream(game3Music);
        game3Music = (Music){0};
        game3MusicLoaded = false;
    }
}

void game3Setup(void)
{
    if (!IsAudioDeviceReady())
        InitAudioDevice();

    if (!typeSfxLoaded)
    {
        typeSfx = LoadSound("assets/SFX/TYPE.wav");
        if (typeSfx.frameCount == 0)
        {
            TraceLog(LOG_ERROR, "GAME3: FAILED TO LOAD SFX: assets/SFX/TYPE.wav");
        }
        else
        {
            SetSoundVolume(typeSfx, 0.8f);
            typeSfxLoaded = true;
        }
    }

    if (!game3MusicLoaded)
    {
        game3Music = LoadMusicStream("assets/music/GAME3.mp3");
        if (game3Music.stream.buffer == NULL)
        {
            TraceLog(LOG_ERROR, "GAME3: FAILED TO LOAD MUSIC: assets/music/GAME3.mp3");
        }
        else
        {
            game3Music.looping = true;
            SetMusicVolume(game3Music, 0.8f);
            game3MusicLoaded = true;
            PlayMusicStream(game3Music);
        }
    }
    else if (game3Music.stream.buffer != NULL)
    {
        game3Music.looping = true;
        PlayMusicStream(game3Music);
    }

    /* Reset state so the puzzle can be replayed. */
    input[0] = '\0';
    inputLen = 0;
    wrongCount = 0;
    showWrong = false;
    solved = false;
    solvedTimer = 0.0f;
    gameOverTimer = 0.0f;

    G3Load();
}

int game3Update(void)
{
    if (game3MusicLoaded && game3Music.stream.buffer != NULL)
    {
        UpdateMusicStream(game3Music);
    }

    const int answerLen = (int)strlen(ANSWER);
    float dt = GetFrameTime();

    if (solved)
    {
        solvedTimer += dt;
        if (solvedTimer >= 2.0f)
            return G_FINISHED;
    }
    else if (wrongCount >= MAX_TRIALS)
    {
        gameOverTimer += dt;
        if (gameOverTimer >= 2.5f)
            game3Setup(); /* out of trials: try again */
    }
    else
    {
        int key = GetCharPressed();
        while (key > 0)
        {
            if (((key >= 'a' && key <= 'z') ||
                 (key >= 'A' && key <= 'Z')) &&
                inputLen < answerLen)
            {
                input[inputLen++] = (char)toupper(key);
                input[inputLen] = '\0';
                showWrong = false;
                if (typeSfxLoaded && typeSfx.frameCount > 0)
                    PlaySound(typeSfx);
            }
            key = GetCharPressed();
        }
        if (IsKeyPressed(KEY_BACKSPACE) && inputLen > 0)
        {
            input[--inputLen] = '\0';
            showWrong = false;
            if (typeSfxLoaded && typeSfx.frameCount > 0)
                PlaySound(typeSfx);
        }
        if (IsKeyPressed(KEY_ENTER) && inputLen == answerLen)
        {
            if (strcmp(input, ANSWER) == 0)
            {
                solved = true;
                solvedTimer = 0.0f;
                showWrong = false;
            }
            else
            {
                wrongCount++;
                showWrong = true;
                inputLen = 0;
                input[0] = '\0';
            }
        }
    }

    return G_RUNNING;
}

/* Draws the puzzle only. main.c is expected to call BeginDrawing(),
   ClearBackground() and EndDrawing() around this, like it does for game1. */
void game3Draw(void)
{
    const int answerLen = (int)strlen(ANSWER);

    if (G3_BG.id != 0)
    {
        Rectangle src = {0, 0, (float)G3_BG.width, (float)G3_BG.height};
        Rectangle dst = {0, 0, (float)SCREEN_WIDTH, (float)SCREEN_HEIGHT};
        DrawTexturePro(G3_BG, src, dst, (Vector2){0, 0}, 0.0f, WHITE);
    }
    else
    {
        ClearBackground(BG);
    }

    DrawRectangle(0, 0, SCREEN_WIDTH, 4, GRAY);

    /* Word entry positioned near the bottom center of the 800x720 screen. */
    DrawCentered("WHAT WORD ARE THEY TELLING ME?", 476, 13, WHITE);

    const int boxW = 45, boxH = 48, boxGap = 7;
    int totalWidth = answerLen * boxW + (answerLen - 1) * boxGap;
    int startX = (SCREEN_WIDTH - totalWidth) / 2;
    int boxY = 500;

    for (int i = 0; i < answerLen; i++)
    {
        int bx = startX + i * (boxW + boxGap);
        Rectangle box = {(float)bx, (float)boxY, (float)boxW, (float)boxH};

        DrawRectangleRec(box, PANEL);
        DrawRectangleLinesEx(box, 2, GRAY);

        if (i < inputLen)
        {
            char letter[2] = {input[i], '\0'};
            DrawText(letter, bx + (boxW - MeasureText(letter, 28)) / 2,
                     boxY + 10, 28, WHITE);
        }
    }

    if (solved)
        DrawCentered("MEMORY FRAGMENT RESTORED", 564, 19, WHITE);
    else if (wrongCount >= MAX_TRIALS)
        DrawCentered("NO TRIALS LEFT - MEMORY LOST", 564, 18, WHITE);
    else if (showWrong)
        DrawCentered("NOT THIS MEMORY - TRY AGAIN", 564, 16, WHITE);
    else
        DrawCentered("TYPE YOUR ANSWER", 564, 15, WHITE);

    if (!solved && wrongCount >= HINT_AFTER_WRONG)
        DrawCentered(HINT, 594, 16, WHITE);

    if (!solved)
    {
        char trialsText[32];
        snprintf(trialsText, sizeof(trialsText), "TRIALS LEFT: %d",
                 MAX_TRIALS - wrongCount);
        DrawCentered(trialsText, 624, 14, WHITE);
    }

    if (wrongCount < MAX_TRIALS && !solved)
        DrawCentered("ENTER: SUBMIT     BACKSPACE: DELETE", 654, 13, WHITE);
    else if (wrongCount >= MAX_TRIALS)
        DrawCentered("GAME OVER", 654, 13, WHITE);

    DrawRectangle(0, SCREEN_HEIGHT - 4, SCREEN_WIDTH, 4, GRAY);
}

void game3Unload(void)
{
    G3Unload();
}