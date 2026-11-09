#include <stdio.h>
#include <stdbool.h>
#include "raylib.h"

#define SCREEN_W 800
#define SCREEN_H 600
#define MAX_LIVES 3
#define MAX_HINTS 2

typedef struct
{
    int lives;
    int wrongClicks; /* bonus counter */
    int hintsLeft;
    bool found;
    bool gameOver;
    Rectangle target;   /* invisible clickable area around the hidden key */
    float hintTimer;    /* seconds the hint glow stays visible */
    float messageTimer; /* seconds the message stays visible */
    char message[64];
} Game;

static Game game;

static void SetMessage(const char *text, float seconds)
{
    snprintf(game.message, sizeof(game.message), "%s", text);
    game.messageTimer = seconds;
}

/* ---------- SETUP: reset everything for a new round ---------- */
void Setup(void)
{
    game.lives = MAX_LIVES;
    game.wrongClicks = 0;
    game.hintsLeft = MAX_HINTS;
    game.found = false;
    game.gameOver = false;
    game.hintTimer = 0.0f;
    game.target = (Rectangle){308, 352, 56, 56}; /* where the key is hidden */
    SetMessage("Find the hidden key! Press H for a hint.", 4.0f);
}

/* ---------- UPDATE: input and game logic, runs every frame ---------- */
void Update(void)
{
    float dt = GetFrameTime();

    if (game.messageTimer > 0)
        game.messageTimer -= dt;
    if (game.hintTimer > 0)
        game.hintTimer -= dt;

    /* After the round ends, only R (restart) matters */
    if (game.found || game.gameOver)
    {
        if (IsKeyPressed(KEY_R))
            Setup();
        return;
    }

    /* Bonus: hint */
    if (IsKeyPressed(KEY_H) && game.hintsLeft > 0)
    {
        game.hintsLeft--;
        game.hintTimer = 2.0f;
    }

    /* Click check */
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        Vector2 mouse = GetMousePosition();

        if (CheckCollisionPointRec(mouse, game.target))
        {
            game.found = true;
            SetMessage("You found the key! Press R to play again.", 9999.0f);
        }
        else
        {
            game.wrongClicks++;
            game.lives--;

            if (game.lives <= 0)
            {
                game.lives = 0;
                game.gameOver = true;
                SetMessage("Out of lives! Press R to try again.", 9999.0f);
            }
            else
            {
                SetMessage("Nothing here... keep looking!", 1.5f);
            }
        }
    }
}

/* Helper: draws the key. Color changes when found. */
static void DrawKey(int x, int y, Color c)
{
    DrawCircle(x, y, 10, c);               /* head */
    DrawRectangle(x + 8, y - 3, 22, 6, c); /* shaft */
    DrawRectangle(x + 24, y + 3, 4, 8, c); /* tooth */
}

/* ---------- DRAW: everything the player sees ---------- */
void Draw(void)
{
    /* Haunted scene */
    ClearBackground((Color){20, 16, 30, 255});
    DrawCircle(650, 100, 45, (Color){230, 230, 200, 255});          /* moon */
    DrawRectangle(0, 460, SCREEN_W, 140, (Color){35, 30, 40, 255}); /* ground */

    /* House */
    DrawRectangle(150, 250, 300, 210, (Color){55, 45, 60, 255});  /* walls */
    DrawRectangle(130, 240, 340, 20, (Color){40, 32, 46, 255});   /* roof */
    DrawRectangle(190, 290, 50, 50, (Color){120, 180, 120, 255}); /* window */
    DrawRectangle(330, 290, 50, 50, (Color){120, 180, 120, 255}); /* window */
    DrawRectangle(240, 380, 50, 80, (Color){30, 22, 36, 255});    /* door */

    /* Dead tree */
    DrawRectangle(620, 300, 20, 160, (Color){50, 35, 25, 255});
    DrawCircle(630, 290, 50, (Color){25, 40, 30, 255});

    /* Hidden key: almost the same color as the wall */
    if (game.found)
    {
        DrawKey(322, 372, (Color){255, 210, 60, 255}); /* gold when found */
    }
    else
    {
        DrawKey(322, 372, (Color){66, 56, 74, 255}); /* hard to see */
    }

    /* Hint glow */
    if (game.hintTimer > 0)
    {
        DrawCircleLines(336, 380, 34, (Color){255, 220, 80, 200});
    }

    /* HUD: lives shown as hearts (circles) */
    for (int i = 0; i < MAX_LIVES; i++)
    {
        Color c = (i < game.lives) ? RED : DARKGRAY;
        DrawCircle(30 + i * 30, 30, 10, c);
    }

    char buf[64];
    snprintf(buf, sizeof(buf), "Misses: %d   Hints left: %d", game.wrongClicks, game.hintsLeft);
    DrawText(buf, 20, 55, 20, RAYWHITE);

    /* Message at the bottom */
    if (game.messageTimer > 0)
    {
        int w = MeasureText(game.message, 24);
        DrawText(game.message, (SCREEN_W - w) / 2, 540, 24, YELLOW);
    }
}

int main(void)
{
    InitWindow(SCREEN_W, SCREEN_H, "Haunted Hunt");
    SetTargetFPS(60);

    Setup();

    while (!WindowShouldClose())
    {
        Update();

        BeginDrawing();
        Draw();
        EndDrawing();
    }

    CloseWindow();
    return 0;
}