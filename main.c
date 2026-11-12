#include "raylib.h"

#include "common.h"
#include "menu.h"
#include "dialogue.h"
#include "game1.h"
#include "game2.h"
#include "game3.h"

typedef enum
{
    APP_MENU,
    APP_DIALOGUE,
    APP_GAME1,
    APP_GAME2,
    APP_GAME3,
    APP_ENDING
} AppState;

static AppState appState = APP_MENU;

static DialogueChunk activeChunk;

static void StartDialogue(DialogueChunk chunk)
{
    activeChunk = chunk;
    dialogueSetup(activeChunk);
    appState = APP_DIALOGUE;
}

int main(void)
{
    InitWindow(800, 720, "ROOM 404");
    SetTargetFPS(60);

    menuSetup();

    while (!WindowShouldClose())
    {
        // ================= UPDATE =================

        switch (appState)
        {
        case APP_MENU:
        {
            int result = menuUpdate();

            if (result == MENU_START)
            {
                StartDialogue(CHUNK1);
            }
            else if (result == MENU_QUIT)
            {
                CloseWindow();
                return 0;
            }
        }
        break;

        case APP_DIALOGUE:
            dialogueUpdate();

            if (dialogueIsDone())
            {
                switch (activeChunk)
                {
                case CHUNK1:
                    game1Setup();
                    appState = APP_GAME1;
                    break;

                case CHUNK1_AFTER_GAME1:
                    game2Setup();
                    appState = APP_GAME2;
                    break;

                case CHUNK2:
                    game3Setup();
                    appState = APP_GAME3;
                    break;

                case CHUNK3:
                    StartDialogue(CHUNK4);
                    break;

                case CHUNK4:
                    StartDialogue(CHUNK5);
                    break;

                case CHUNK5:
                    appState = APP_ENDING;
                    break;
                }
            }
            break;

        case APP_GAME1:
            game1Update();

            if (game1ContinueRequested)
            {
                game1ContinueRequested = 0;
                StartDialogue(CHUNK1_AFTER_GAME1);
            }
            break;

        case APP_GAME2:
            if (game2Update() == G_FINISHED)
            {
                StartDialogue(CHUNK2);
            }
            break;

        case APP_GAME3:
            if (game3Update() == G_FINISHED)
            {
                StartDialogue(CHUNK3);
            }
            break;

        case APP_ENDING:
            if (IsKeyPressed(KEY_ENTER))
            {
                menuSetup();
                appState = APP_MENU;
            }
            break;
        }

        // ================= DRAW =================

        BeginDrawing();

        switch (appState)
        {
        case APP_MENU:
            menuDraw();
            break;

        case APP_DIALOGUE:
            dialogueDraw();
            break;

        case APP_GAME1:
            game1Draw();
            break;

        case APP_GAME2:
            game2Draw();
            break;

        case APP_GAME3:
            game3Draw();
            break;

        case APP_ENDING:
            ClearBackground(BLACK);
            DrawText("ROOM 404", 300, 250, 50, RED);
            DrawText("THE END", 340, 330, 30, WHITE);
            DrawText("PRESS ENTER TO RETURN TO MENU",
                     215, 420, 20, GRAY);
            break;
        }

        EndDrawing();
    }

    menuUnload();
    UnloadPuzzleImage();
    CloseWindow();

    return 0;
}
