#include "raylib.h"
#include "game3.h"
#include <string.h>
#include <ctype.h>
#include <stdio.h>

#ifndef SCREEN_WIDTH
#define SCREEN_WIDTH 800
#endif
#ifndef SCREEN_HEIGHT
#define SCREEN_HEIGHT 700
#endif
#define ANSWER "MIRROR"
#define HINT "HINT: It shows a reflection of you."
#define MAX_TRIALS 3
#define HINT_AFTER_WRONG 2

static const Color BG = {14, 11, 17, 255};
static const Color PANEL = {31, 24, 34, 255};
static const Color ACCENT_RED = {190, 42, 58, 255};
static const Color DARK_RED = {91, 28, 40, 255};
static const Color TEXT = {238, 231, 237, 255};
static const Color MUTED = {153, 142, 153, 255};
static const Color SUCCESS_GREEN = {120, 210, 145, 255};
static const Color ACCENT_GOLD = {235, 190, 100, 255};
static const Color PALE_BLUE = {145, 174, 195, 255};
static const Color SHADOW = {7, 6, 10, 255};

static char input[sizeof(ANSWER)] = "";
static int inputLen = 0;
static int wrongCount = 0;
static bool showWrong = false;
static bool solved = false;
static float solvedTimer = 0.0f;
static float gameOverTimer = 0.0f;

/* main.c reads this: becomes 1 when the puzzle is solved. */
int game3ContinueRequested = 0;

static void DrawCentered(const char *text, int y, int fontSize, Color color)
{
    DrawText(text, SCREEN_WIDTH / 2 - MeasureText(text, fontSize) / 2,
             y, fontSize, color);
}

/* Put your own clue images in the images folder using these filenames. */
#define PICTURE_COUNT 4
static const char *picturePaths[PICTURE_COUNT] = {
    "images/pic1.png",
    "images/pic2.png",
    "images/pic3.png",
    "images/pic4.png"
};
static Texture2D pictures[PICTURE_COUNT];
static bool pictureLoaded[PICTURE_COUNT] = { false, false, false, false };

static void DrawPictureBox(int index, Rectangle box)
{
    DrawRectangleRec(box, PANEL);
    DrawRectangleLinesEx(box, 2, DARK_RED);

    if (pictureLoaded[index])
    {
        Texture2D texture = pictures[index];
        float scaleX = (box.width - 12) / (float)texture.width;
        float scaleY = (box.height - 12) / (float)texture.height;
        float scale = (scaleX < scaleY) ? scaleX : scaleY;
        float drawW = texture.width * scale;
        float drawH = texture.height * scale;
        Rectangle source = { 0, 0, (float)texture.width, (float)texture.height };
        Rectangle destination = {
            box.x + (box.width - drawW) / 2,
            box.y + (box.height - drawH) / 2,
            drawW, drawH
        };
        DrawTexturePro(texture, source, destination, (Vector2){0, 0},
                       0.0f, WHITE);
        DrawRectangleLinesEx(box, 2, DARK_RED);
    }
    else
    {
        char label[32];
        snprintf(label, sizeof(label), "ADD pic%d.png", index + 1);
        int fontSize = 15;
        DrawText(label,
                 (int)(box.x + (box.width - MeasureText(label, fontSize)) / 2),
                 (int)(box.y + box.height / 2 - fontSize / 2),
                 fontSize, MUTED);
    }
}

static void UnloadPictures(void)
{
    for (int i = 0; i < PICTURE_COUNT; i++)
    {
        if (pictureLoaded[i])
        {
            UnloadTexture(pictures[i]);
            pictureLoaded[i] = false;
        }
    }
}

void game3Setup(void)
{
    /* Reset state so the puzzle can be replayed. */
    input[0] = '\0';
    inputLen = 0;
    wrongCount = 0;
    showWrong = false;
    solved = false;
    solvedTimer = 0.0f;
    gameOverTimer = 0.0f;
    game3ContinueRequested = 0;

    UnloadPictures();
    for (int i = 0; i < PICTURE_COUNT; i++)
    {
        if (FileExists(picturePaths[i]))
        {
            pictures[i] = LoadTexture(picturePaths[i]);
            pictureLoaded[i] = (pictures[i].id != 0);
        }
    }
}

void game3Update(void)
{
    const int answerLen = (int)strlen(ANSWER);
    float dt = GetFrameTime();

    if (solved)
    {
        solvedTimer += dt;
        if (solvedTimer >= 2.0f) game3ContinueRequested = 1;
    }
    else if (wrongCount >= MAX_TRIALS)
    {
        gameOverTimer += dt;
        if (gameOverTimer >= 2.5f) game3Setup();   /* out of trials: try again */
    }
    else
    {
        int key = GetCharPressed();
        while (key > 0)
        {
            if (((key >= 'a' && key <= 'z') ||
                 (key >= 'A' && key <= 'Z')) && inputLen < answerLen)
            {
                input[inputLen++] = (char)toupper(key);
                input[inputLen] = '\0';
                showWrong = false;
            }
            key = GetCharPressed();
        }
        if (IsKeyPressed(KEY_BACKSPACE) && inputLen > 0)
        {
            input[--inputLen] = '\0';
            showWrong = false;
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
}

/* Draws the puzzle only. main.c is expected to call BeginDrawing(),
   ClearBackground() and EndDrawing() around this, like it does for game1. */
void game3Draw(void)
{
    const int answerLen = (int)strlen(ANSWER);

    DrawRectangle(0, 0, SCREEN_WIDTH, 4, ACCENT_RED);
    Camera2D cam = { 0 };
    cam.offset = (Vector2){ 0, 100 };
    cam.zoom = 1.0f;
    BeginMode2D(cam);
    DrawCentered("ROOM 404", 17, 31, ACCENT_RED);
    DrawCentered("MEMORY FRAGMENT 03", 54, 13, MUTED);
    DrawCentered("Four clues. One forgotten memory.", 81, 18, TEXT);
    /* Four image slots: replace images/pic1.png through pic4.png. */
    const int pictureW = 160, pictureH = 104, pictureGap = 20;
    int pictureStartX = (SCREEN_WIDTH -
        (PICTURE_COUNT * pictureW + (PICTURE_COUNT - 1) * pictureGap)) / 2;
    for (int i = 0; i < PICTURE_COUNT; i++)
    {
        Rectangle pictureBox = {
            (float)(pictureStartX + i * (pictureW + pictureGap)),
            112.0f, (float)pictureW, (float)pictureH
        };
        DrawPictureBox(i, pictureBox);
    }

    DrawCentered("YOUR ANSWER", 235, 13, MUTED);
    const int boxW = 45, boxH = 48, boxGap = 7;
    int totalWidth = answerLen * boxW + (answerLen - 1) * boxGap;
    int startX = (SCREEN_WIDTH - totalWidth) / 2;
    int boxY = 256;
    for (int i = 0; i < answerLen; i++)
    {
        int bx = startX + i * (boxW + boxGap);
        DrawRectangle(bx, boxY, boxW, boxH, PANEL);
        Color border = (i < inputLen) ? ACCENT_RED : DARK_RED;
        if (solved) border = SUCCESS_GREEN;
        DrawRectangleLines(bx, boxY, boxW, boxH, border);
        if (i < inputLen)
        {
            char letter[2] = {input[i], '\0'};
            DrawText(letter, bx + (boxW - MeasureText(letter, 28)) / 2,
                     boxY + 8, 28, TEXT);
        }
    }
    if (solved)
        DrawCentered("MEMORY FRAGMENT RESTORED", 318, 19, SUCCESS_GREEN);
    else if (wrongCount >= MAX_TRIALS)
        DrawCentered("NO TRIALS LEFT - MEMORY LOST", 318, 18, ACCENT_RED);
    else if (showWrong)
        DrawCentered("NOT THIS MEMORY - TRY AGAIN", 318, 16, ACCENT_RED);
    else
        DrawCentered("TYPE YOUR ANSWER", 318, 15, MUTED);

    if (!solved && wrongCount >= HINT_AFTER_WRONG)
        DrawCentered(HINT, 347, 16, ACCENT_GOLD);

    if (!solved)
    {
        char trialsText[32];
        snprintf(trialsText, sizeof(trialsText), "TRIALS LEFT: %d",
                 MAX_TRIALS - wrongCount);
        DrawCentered(trialsText, 378, 14,
                     (wrongCount >= MAX_TRIALS) ? ACCENT_RED : PALE_BLUE);
    }

    if (wrongCount < MAX_TRIALS && !solved)
        DrawCentered("ENTER: SUBMIT     BACKSPACE: DELETE", 410, 13, MUTED);
    else if (wrongCount >= MAX_TRIALS)
                 DrawCentered("GAME OVER", 410, 13, ACCENT_RED);
    EndMode2D();

    DrawRectangle(0, SCREEN_HEIGHT - 4, SCREEN_WIDTH, 4, ACCENT_RED);
}

void game3Unload(void)
{
    UnloadPictures();
}
