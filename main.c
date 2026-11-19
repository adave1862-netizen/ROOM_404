#include "raylib.h"
#include "common.h"
#include "menu.h"
#include "dialogue.h"
#include "game1.h"
#include "game2.h"

#define SCREEN_W 800
#define SCREEN_H 720

// ---------------------------------------------------------------
// THE CHANNEL LIST. Only main.c owns this.
// Test flow: Menu -> Dialogue 1 -> Game 1 -> Dialogue 2 -> Game 2 -> End
// ---------------------------------------------------------------
typedef enum
{
    STATE_MENU,
    STATE_DIALOGUE_1, // intro (DIALOGUE_CHUNK1)
    STATE_GAME1,
    STATE_DIALOGUE_2, // after game 1 (DIALOGUE_CHUNK1_AFTER_GAME1)
    STATE_GAME2,
    STATE_END // test finished
} GameState;

static GameState currentState = STATE_MENU;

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

    while (!WindowShouldClose())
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

        // ---------- UPDATE: route this frame to the active state ----------
        switch (currentState)
        {
        case STATE_MENU:
            if (menuUpdate() == G_FINISHED)
                ChangeState(STATE_DIALOGUE_1);
            break;

        case STATE_DIALOGUE_1:
            if (dialogueUpdate() == G_FINISHED)
                ChangeState(STATE_GAME1);
            break;

        case STATE_GAME1:
            game1Update();

            // Game 1 reports "done" through its public flag.
            if (game1ContinueRequested)
            {
                game1ContinueRequested = 0; // clear it so it can't fire twice
                UnloadPuzzleImage();        // free game 1's texture
                ChangeState(STATE_DIALOGUE_2);
            }
            break;

        case STATE_DIALOGUE_2:
            if (dialogueUpdate() == G_FINISHED)
                ChangeState(STATE_GAME2);
            break;

        case STATE_GAME2:
            if (game2Update() == G_FINISHED)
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
            const char *title = "TEST COMPLETE";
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
    dialogueUnload();
    UnloadPuzzleImage();
    CloseAudioDevice();
    CloseWindow();
    return 0;
}