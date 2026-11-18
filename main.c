#include "raylib.h"
#include "common.h"
#include "game1.h"
#include "game2.h"
#include "dialogue.h"
#include "menu.h"

// ---------------------------------------------------------------
// THE CHANNEL LIST (enum). Only main owns this.
// The cartridges never know which channel number they are.
// ---------------------------------------------------------------
typedef enum
{
    STATE_MENU,
    STATE_DIALOGUE_1, // intro
    STATE_GAME1,
    STATE_DIALOGUE_2, // after game 1
    STATE_GAME2,
    STATE_DIALOGUE_3, // after game 2
    STATE_GAME3,
    STATE_DIALOGUE_4, // ending dialogue
    STATE_ENDING
} GameState;

static GameState currentState = STATE_MENU;

// ---------------------------------------------------------------
// ChangeState: the ONE place where the channel changes.
// Setup gets called here, so it only ever runs once per switch.
// ---------------------------------------------------------------
static void ChangeState(GameState next)
{
    currentState = next;

    switch (currentState)
    {
    case STATE_MENU: /* TODO: menu setup (your existing menu code) */
        break;
    case STATE_DIALOGUE_1:
        dialogueSetup(1);
        break;
    case STATE_GAME1:
        g1Setup();
        break;
    case STATE_DIALOGUE_2:
        dlgSetup(2);
        break;
    case STATE_GAME2:
        g2Setup();
        break;
    case STATE_DIALOGUE_3:
        dlgSetup(3);
        break;
    case STATE_GAME3:
        g3Setup();
        break;
    case STATE_DIALOGUE_4:
        dlgSetup(4);
        break;
    case STATE_ENDING: /* TODO: ending screen setup */
        break;
    }
}

int main(void)
{
    InitWindow(800, 720, "Room 404");
    SetTargetFPS(60);

    ChangeState(STATE_MENU);

    // ---------------------------------------------------------------
    // THE ONE GAME LOOP. Runs every frame until the window closes.
    // ---------------------------------------------------------------
    while (!WindowShouldClose())
    {
        // ---------- UPDATE: route this frame to the active state ----------
        switch (currentState)
        {
        case STATE_MENU:
            // TODO: menu update
            // when Start is clicked: ChangeState(STATE_DIALOGUE_1);
            break;

        case STATE_DIALOGUE_1:
            if (dlgUpdate() == G_FINISHED)
                ChangeState(STATE_GAME1);
            break;

        case STATE_GAME1:
            if (g1Update() == G_FINISHED)
                ChangeState(STATE_DIALOGUE_2);
            break;

        case STATE_DIALOGUE_2:
            if (dlgUpdate() == G_FINISHED)
                ChangeState(STATE_GAME2);
            break;

        case STATE_GAME2:
            if (g2Update() == G_FINISHED)
                ChangeState(STATE_DIALOGUE_3);
            break;

        case STATE_DIALOGUE_3:
            if (dlgUpdate() == G_FINISHED)
                ChangeState(STATE_GAME3);
            break;

        case STATE_GAME3:
            if (g3Update() == G_FINISHED)
                ChangeState(STATE_DIALOGUE_4);
            break;

        case STATE_DIALOGUE_4:
            if (dlgUpdate() == G_FINISHED)
                ChangeState(STATE_ENDING);
            break;

        case STATE_ENDING:
            // TODO: ending update (maybe click to return to menu)
            break;
        }

        // ---------- DRAW: same routing, but only drawing ----------
        BeginDrawing();
        ClearBackground(BLACK);

        switch (currentState)
        {
        case STATE_MENU: /* TODO: menu draw */
            break;

        case STATE_DIALOGUE_1:
        case STATE_DIALOGUE_2:
        case STATE_DIALOGUE_3:
        case STATE_DIALOGUE_4:
            dlgDraw();
            break;

        case STATE_GAME1:
            g1Draw();
            break;
        case STATE_GAME2:
            g2Draw();
            break;
        case STATE_GAME3:
            g3Draw();
            break;

        case STATE_ENDING: /* TODO: ending draw */
            break;
        }

        EndDrawing();
    }

    // TODO: unload anything you loaded (textures, etc.)
    CloseWindow();
    return 0;
}