#include "raylib.h"
#include "common.h"
#include "menu.h"
#include "dialogue.h"
#include "game1.h"
#include "game2.h"
#include "game3.h"
#include <stdbool.h>

#define SCREEN_W 800
#define SCREEN_H 720

// ---------------------------------------------------------------
// THE CHANNEL LIST. Only main.c owns this.
// Flow: Menu -> Dialogue 1 -> Game 1 -> Dialogue 2 -> Game 2
//       -> Dialogue 3 -> Game 3 -> Fight -> Alley -> End
// ---------------------------------------------------------------
typedef enum
{
    STATE_MENU,
    STATE_DIALOGUE_1, // intro (DIALOGUE_CHUNK1)
    STATE_GAME1,
    STATE_DIALOGUE_2, // after game 1 (DIALOGUE_CHUNK1_AFTER_GAME1)
    STATE_GAME2,
    STATE_DIALOGUE_3,
    STATE_GAME3,
    STATE_DIALOGUE_FIGHT,
    STATE_DIALOGUE_ALLEY,
    STATE_DIALOGUE_END,
    STATE_END // game finished
} GameState;

static GameState currentState = STATE_MENU;
static bool exitGame = false;

// ---------------------------------------------------------------
// ChangeState: the ONE place where the channel changes.
// The Setup of the state we are ENTERING is called here, so it
// runs exactly once per switch.
// ---------------------------------------------------------------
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
    case STATE_DIALOGUE_3:
        dialogueSetup(DIALOGUE_CHUNK2);
        break;
    case STATE_GAME3:
        game3Setup();
        break;
    case STATE_DIALOGUE_FIGHT:
        dialogueSetup(DIALOGUE_CHUNK3);
        break;
    case STATE_DIALOGUE_ALLEY:
        dialogueSetup(DIALOGUE_CHUNK4);
        break;
    case STATE_DIALOGUE_END:
        dialogueSetup(DIALOGUE_CHUNK5);
        break;
    case STATE_END:
        break;
    }
}

int main(void)
{
    InitWindow(SCREEN_W, SCREEN_H, "Room 404 - Test Build");
    SetTargetFPS(60);
    InitAudioDevice();

    // The window must exist BEFORE any Setup (textures, MeasureText).
    ChangeState(STATE_MENU);

    while (!WindowShouldClose() && !exitGame)
    {
        // ---------- TEST SHORTCUTS: jump straight to a state ----------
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
        if (IsKeyPressed(KEY_F6))
            ChangeState(STATE_DIALOGUE_3);
        if (IsKeyPressed(KEY_F7))
            ChangeState(STATE_GAME3);
        if (IsKeyPressed(KEY_F8))
            ChangeState(STATE_DIALOGUE_FIGHT);
        if (IsKeyPressed(KEY_F9))
            ChangeState(STATE_DIALOGUE_ALLEY);
        if (IsKeyPressed(KEY_F10))
            ChangeState(STATE_DIALOGUE_END);

        // ---------- UPDATE: route this frame to the active state ----------
        switch (currentState)
        {
        case STATE_MENU:
            if (menuUpdate() == G_FINISHED)
            {
                if (menuShouldQuit())
                {
                    exitGame = true;
                }
                else
                {
                    menuUnload();
                    ChangeState(STATE_DIALOGUE_1);
                }
            }
            break;

        case STATE_DIALOGUE_1:
            if (dialogueUpdate() == G_FINISHED)
                ChangeState(STATE_GAME1);
            break;

        case STATE_GAME1:
            // Game 1 reports "done" through its public flag.
            if (game1Update() == G_FINISHED)
            {
                UnloadPuzzleImage();
                ChangeState(STATE_DIALOGUE_2);
            }
            break;

        case STATE_DIALOGUE_2:
            if (dialogueUpdate() == G_FINISHED)
                ChangeState(STATE_GAME2);
            break;

        case STATE_GAME2:
            if (game2Update() == G_FINISHED)
            {
                game2Unload();
                ChangeState(STATE_DIALOGUE_3);
            }
            break;

        case STATE_DIALOGUE_3:
            if (dialogueUpdate() == G_FINISHED)
                ChangeState(STATE_GAME3);
            break;

        case STATE_GAME3:
            if (game3Update() == G_FINISHED)
                ChangeState(STATE_DIALOGUE_FIGHT);
            break;

        case STATE_DIALOGUE_FIGHT:
            if (dialogueUpdate() == G_FINISHED)
                ChangeState(STATE_DIALOGUE_ALLEY);
            break;

        case STATE_DIALOGUE_ALLEY:
            if (dialogueUpdate() == G_FINISHED)
                ChangeState(STATE_DIALOGUE_END);
            break;

        case STATE_DIALOGUE_END:
            if (dialogueUpdate() == G_FINISHED)
                ChangeState(STATE_END);
            break;

        case STATE_END:
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
                ChangeState(STATE_MENU);
            break;
        }

        // ---------- DRAW: same routing, drawing only ----------
        BeginDrawing();
        ClearBackground(BLACK);

        switch (currentState)
        {
        case STATE_MENU:
            menuDraw();
            break;

        case STATE_DIALOGUE_1:
        case STATE_DIALOGUE_2:
        case STATE_DIALOGUE_3:
        case STATE_DIALOGUE_FIGHT:
        case STATE_DIALOGUE_ALLEY:
        case STATE_DIALOGUE_END:
            dialogueDraw();
            break;

        case STATE_GAME1:
            game1Draw();
            break;

        case STATE_GAME2:
            game2Draw();
            break;

        case STATE_GAME3:
            game3Draw();
            break;

        case STATE_END:
        {
            const char *title = "Thank you for playing!";
            const char *sub = "Click to return to the menu";

            DrawText(title, (SCREEN_W - MeasureText(title, 48)) / 2, 300, 48, RAYWHITE);
            DrawText(sub, (SCREEN_W - MeasureText(sub, 22)) / 2, 370, 22, GRAY);
        }
        break;
        }

        EndDrawing();
    }

    // ---------- CLEANUP: free everything before closing ----------
    menuUnload();
    dialogueUnload();    // dialogue
    UnloadPuzzleImage(); // game1
    game2Unload();       // game2
    game3Unload();       // game3
    CloseAudioDevice();
    CloseWindow();
    return 0;
}