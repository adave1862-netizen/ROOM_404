#include "game2.h"
#include <stdio.h>
#include <stdbool.h>
#include "raylib.h"
#include "common.h"

// GAME SETTINGS
#define SCREEN_W 800
#define SCREEN_H 720
#define MAX_LIVES 10
#define MAX_HINTS 3
#define HITBOX_COUNT 5
#define HINT_DURATION 2.0f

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
    const char *hintText; // which hint is currently on screen
    float messageTimer;
    char message[64];
} Game;

static Game game;
static Game2State gameState = GAME2_PLAYING;

// One text per hint. Edit these later.
static const char *hintTexts[MAX_HINTS] = {
    "HINT 1: EDIT ME LATER",
    "HINT 2: EDIT ME LATER",
    "HINT 3: EDIT ME LATER"};

static void SetMessage(const char *text, float seconds)
{
    snprintf(game.message, sizeof(game.message), "%s", text);
    game.messageTimer = seconds;
}

void game2Setup(void)
{
    gameState = GAME2_PLAYING;

    game.hitbox[0] = (Rectangle){87, 143, 50, 50};
    game.hitbox[1] = (Rectangle){563, 98, 50, 50};
    game.hitbox[2] = (Rectangle){342, 261, 50, 50};
    game.hitbox[3] = (Rectangle){688, 372, 50, 50};
    game.hitbox[4] = (Rectangle){175, 447, 50, 50};

    for (int i = 0; i < HITBOX_COUNT; i++)
    {
        game.active[i] = false;
    }

    game.lives = MAX_LIVES;
    game.hintsLeft = MAX_HINTS;
    game.found_count = 0;
    game.hintTimer = 0.0f;
    game.hintText = NULL;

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
        game.hintText = hintTexts[MAX_HINTS - game.hintsLeft];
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
        if (game.found_count >= HITBOX_COUNT)
            gameState = GAME2_WON;
    }
    else
    {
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

void game2Draw(void)
{
    ClearBackground(BLUE);

    // Hitboxes (gray until found). Placeholder look until the artwork exists.
    for (int i = 0; i < HITBOX_COUNT; i++)
    {
        DrawRectangleRec(game.hitbox[i], game.active[i] ? WHITE : GRAY);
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
    if (gameState == GAME2_PLAYING && game.hintTimer > 0 && game.hintText != NULL)
    {
        int w = MeasureText(game.hintText, 28);
        int x = (SCREEN_W - w) / 2;
        int y = SCREEN_H / 2 - 14;

        DrawRectangle(x - 20, y - 12, w + 40, 52, (Color){0, 0, 0, 170});
        DrawText(game.hintText, x, y, 28, ORANGE);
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