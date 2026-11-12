#include <stdio.h>
#include "game2.h"
#include <stdbool.h>
#include "raylib.h"
#include "common.h"

#define SCREEN_W 800
#define SCREEN_H 600
#define MAX_LIVES 10
#define MAX_HINTS 2

typedef struct
{
    int lives;
    int wrongClicks;
    int hintsLeft;
    int state;
    bool gameOver;
    bool clicked;

    Rectangle hitbox[5];
    bool active[5];
    int hitBoxIndex;
    int found_count;
    int hitbox_count;

    float hintTimer;
    float messageTimer;
    char message[64];
} Game;

static Game game;

static void SetMessage(const char *text, float seconds)
{
    snprintf(game.message, sizeof(game.message), "%s", text);
    game.messageTimer = seconds;
}

void game2Setup(void)
{
    game.hitbox[0] = (Rectangle){87, 143, 50, 50};
    game.hitbox[1] = (Rectangle){563, 98, 50, 50};
    game.hitbox[2] = (Rectangle){342, 261, 50, 50};
    game.hitbox[3] = (Rectangle){688, 372, 50, 50};
    game.hitbox[4] = (Rectangle){175, 447, 50, 50};

    game.hitbox_count = 0;

    for (int i = 0; i < 5; i++)
    {
        game.active[i] = false;
    }

    game.clicked = false;
    game.lives = MAX_LIVES;
    game.wrongClicks = 0;
    game.hintsLeft = MAX_HINTS;
    game.found_count = 0;
    game.state = G_RUNNING;
    game.gameOver = false;
    game.hintTimer = 0.0f;
    SetMessage("Find the hidden key! Press H for a hint.", 4.0f);
}

int game2Update(void)
{
    if (game.state == G_FINISHED)
    {
        if (game.gameOver && IsKeyPressed(KEY_R))
        {
            game2Setup();
            return G_RUNNING;
        }

        if (!game.gameOver)
            return G_FINISHED;

        return G_RUNNING;
    }
    if (game.state == G_FINISHED)
    {
        if (IsKeyPressed(KEY_R))
            game2Setup();
        return G_RUNNING;
    }

    if (game.state == G_RUNNING)
    {
        float dt = GetFrameTime();

        if (game.messageTimer > 0)
            game.messageTimer -= dt;
        if (game.hintTimer > 0)
            game.hintTimer -= dt;

        if (IsKeyPressed(KEY_H) && game.hintsLeft > 0)
        {
            game.hintsLeft--;
            game.hintTimer = 2.0f;
        }

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        {
            game.clicked = false;
            Vector2 mouse = GetMousePosition();

            for (game.hitBoxIndex = 0; game.hitBoxIndex < 5; game.hitBoxIndex++)
            {
                if (CheckCollisionPointRec(mouse, game.hitbox[game.hitBoxIndex]))
                {
                    game.clicked = true;

                    if (!game.active[game.hitBoxIndex])
                    {
                        game.found_count++;
                        game.active[game.hitBoxIndex] = true;
                    }
                }
            }

            if (!game.clicked)
            {
                game.wrongClicks++;
                game.lives--;

                if (game.lives <= 0)
                {
                    game.lives = 0;
                    game.gameOver = true;
                    SetMessage("Out of lives! Press R to try again.", 9999.0f);
                    game.state = G_FINISHED;
                }
                else
                {
                    SetMessage("Nothing here... keep looking!", 1.5f);
                }
            }

            if (game.found_count >= 5)
            {
                game.state = G_FINISHED;
                SetMessage("You found them all! Press R to play again.", 9999.0f);
            }
        }
    }
    if (game.found_count >= 5)
        return G_FINISHED;

    return G_RUNNING;
}

void game2Draw(void)
{
    ClearBackground(BLUE);

    DrawRectangleRec(game.hitbox[0], GRAY);
    DrawRectangleRec(game.hitbox[1], GRAY);
    DrawRectangleRec(game.hitbox[2], GRAY);
    DrawRectangleRec(game.hitbox[3], GRAY);
    DrawRectangleRec(game.hitbox[4], GRAY);

    for (int i = 0; i < 5; i++)
    {
        if (game.active[i])
            DrawRectangleRec(game.hitbox[i], WHITE);
    }

    char buf[64];
    snprintf(buf, sizeof(buf), "Misses: %d   Hints left: %d", game.wrongClicks, game.hintsLeft);
    DrawText(buf, 20, 55, 20, RAYWHITE);

    if (game.messageTimer > 0)
    {
        int w = MeasureText(game.message, 24);
        DrawText(game.message, (SCREEN_W - w) / 2, 540, 24, YELLOW);
    }
}
