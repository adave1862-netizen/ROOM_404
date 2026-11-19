
#include "raylib.h"
#include "common.h"
#include "menu.h"
#include "dialogue.h"
#include "game1.h"
#include "game2.h"

#define SCREEN_W 800
#define SCREEN_H 720

typedef enum
{
    STATE_MENU,
    STATE_DIALOGUE_1,
    STATE_GAME1,
    STATE_DIALOGUE_2,
    STATE_GAME2,
    STATE_END
} GameState;

static GameState currentState = STATE_MENU;

// --------------------------------------------------
// CHANGE GAME STATE
// --------------------------------------------------
static void ChangeState(GameState next)
{
    currentState = next;

    switch (currentState)
    {
    case STATE_MENU:
        menuSetup();
        break;

    case STATE_DIALOGUE_1:
        dialogueSetup(DIALOGUE_CHUNK1);
        break;

    case STATE_GAME1:
        game1Setup();
        break;

    case STATE_DIALOGUE_2:
        dialogueSetup(DIALOGUE_CHUNK1_AFTER_GAME1);
        break;

    case STATE_GAME2:
        game2Setup();
        break;

    case STATE_END:
        break;
    }
}

// --------------------------------------------------
// MAIN
// --------------------------------------------------
int main(void)
{
    InitWindow(SCREEN_W, SCREEN_H, "ROOM 404");
    SetTargetFPS(60);

    // Initialize audio before loading dialogue music.
    InitAudioDevice();

    // Start at the main menu.
    ChangeState(STATE_MENU);

    while (!WindowShouldClose())
    {
        // ------------------------------------------
        // DEBUG SHORTCUTS
        // ------------------------------------------
        if (IsKeyPressed(KEY_F1))
            ChangeState(STATE_MENU);

        if (IsKeyPressed(KEY_F2))
            ChangeState(STATE_DIALOGUE_1);

        if (IsKeyPressed(KEY_F3))
            ChangeState(STATE_GAME1);

        if (IsKeyPressed(KEY_F4))
            ChangeState(STATE_DIALOGUE_2);

        if (IsKeyPressed(KEY_F5))
            ChangeState(STATE_GAME2);

        // ------------------------------------------
        // UPDATE
        // ------------------------------------------
        switch (currentState)
        {
        case STATE_MENU:
        {
            int result = menuUpdate();

            if (result == G_FINISHED)
            {
                ChangeState(STATE_DIALOGUE_1);
            }
            else if (result == G_QUIT)
            {
                goto CLEANUP;
            }

            break;
        }

        case STATE_DIALOGUE_1:
        {
            if (dialogueUpdate() == G_FINISHED)
            {
                ChangeState(STATE_GAME1);
            }

            break;
        }

        case STATE_GAME1:
        {
            game1Update();

            if (game1ContinueRequested)
            {
                game1ContinueRequested = 0;

                UnloadPuzzleImage();

                ChangeState(STATE_DIALOGUE_2);
            }

            break;
        }

        case STATE_DIALOGUE_2:
        {
            if (dialogueUpdate() == G_FINISHED)
            {
                ChangeState(STATE_GAME2);
            }

            break;
        }

        case STATE_GAME2:
        {
            if (game2Update() == G_FINISHED)
            {
                ChangeState(STATE_END);
            }

            break;
        }

        case STATE_END:
        {
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            {
                ChangeState(STATE_MENU);
            }

            break;
        }
        }

        // ------------------------------------------
        // DRAW
        // ------------------------------------------
        BeginDrawing();

        ClearBackground(BLACK);

        switch (currentState)
        {
        case STATE_MENU:
            menuDraw();
            break;

        case STATE_DIALOGUE_1:
        case STATE_DIALOGUE_2:
            dialogueDraw();
            break;

        case STATE_GAME1:
            game1Draw();
            break;

        case STATE_GAME2:
            game2Draw();
            break;

        case STATE_END:
        {
            const char *title = "ROOM 404";
            const char *subtitle = "END OF TEST BUILD";
            const char *instruction = "Click anywhere to return to the menu";

            DrawText(
                title,
                (SCREEN_W - MeasureText(title, 48)) / 2,
                270,
                48,
                WHITE);

            DrawText(
                subtitle,
                (SCREEN_W - MeasureText(subtitle, 24)) / 2,
                350,
                24,
                GRAY);

            DrawText(
                instruction,
                (SCREEN_W - MeasureText(instruction, 18)) / 2,
                420,
                18,
                LIGHTGRAY);

            break;
        }
        }

        EndDrawing();
    }

// --------------------------------------------------
// CLEANUP
// --------------------------------------------------
CLEANUP:

    menuUnload();
    dialogueUnload();
    UnloadPuzzleImage();

    CloseAudioDevice();
    CloseWindow();

    return 0;
}
