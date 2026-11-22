#include "raylib.h"

typedef enum
{
    MENU,
    START_SCREEN
} GameState;

int main(void)
{
    const int screenWidth = 800;
    const int screenHeight = 600;

    InitWindow(screenWidth, screenHeight, "Main Menu Layout");
    SetTargetFPS(60);

    const int buttonWidth = 200;
    const int buttonHeight = 80;
    const int buttonSpacing = 15;
    const int buttonStartY = 300;
    const int buttonX = (screenWidth - buttonWidth) / 2;

    // Button 1: Start
    Rectangle startButton = {buttonX, buttonStartY, buttonWidth, buttonHeight};

    // Button 2: Quit (moved up since Options was removed)
    Rectangle quitButton = {buttonX, buttonStartY + 1 * (buttonHeight + buttonSpacing), buttonWidth, buttonHeight};

    // Back button for the start screen
    Rectangle backButton = {buttonX, buttonStartY + 2 * (buttonHeight + buttonSpacing), buttonWidth, buttonHeight};

    Texture2D Texture_Menu = LoadTexture("assets/room 404 test.png");

    const char *titleText = "MAIN MENU";
    const int titleFontSize = 64;
    const int titleY = 100;

    GameState state = MENU;
    bool shouldQuit = false;

    while (!WindowShouldClose() && !shouldQuit)
    {
        // ---------------- Update (input and state changes only) ----------------
        Vector2 mousePoint = GetMousePosition();
        bool hoveringStart = false;
        bool hoveringQuit = false;
        bool hoveringBack = false;

        Rectangle source = {0.0f, 0.0f, (float)Texture_Menu.width, (float)Texture_Menu.height};
        Rectangle dest = {0.0f, 0.0f, (float)GetScreenWidth(), (float)GetScreenHeight()};

        switch (state)
        {
        case MENU:
            hoveringStart = CheckCollisionPointRec(mousePoint, startButton);
            hoveringQuit = CheckCollisionPointRec(mousePoint, quitButton);

            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
            {
                if (hoveringStart)
                    state = START_SCREEN;
                else if (hoveringQuit)
                    shouldQuit = true;
            }
            break;

        case START_SCREEN:
            hoveringBack = CheckCollisionPointRec(mousePoint, backButton);

            if (hoveringBack && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
                state = MENU;
            break;
        }

        // ---------------- Draw (drawing only, no state changes) ----------------
        BeginDrawing();
        ClearBackground(BLACK);

        switch (state)
        {
        case MENU:
        {
            DrawTexturePro(Texture_Menu, source, dest, (Vector2){0, 0}, 0.0f, WHITE);

            int titleWidth = MeasureText(titleText, titleFontSize);
            int titleX = (screenWidth - titleWidth) / 2;
            DrawText(titleText, titleX, titleY, titleFontSize, BLACK);

            // Draw Start Button
            DrawRectangleRec(startButton, hoveringStart ? WHITE : BLACK);
            DrawText("START", startButton.x + 60, startButton.y + 28, 22, hoveringStart ? GRAY : WHITE);

            // Draw Quit Button
            DrawRectangleRec(quitButton, hoveringQuit ? WHITE : BLACK);
            DrawText("QUIT", quitButton.x + 70, quitButton.y + 28, 22, hoveringQuit ? GRAY : WHITE);
        }
        break;

        case START_SCREEN:
        {
            DrawText("START BUTTON PRESSED", 250, 250, 20, RED);

            // Draw Back Button
            DrawRectangleRec(backButton, hoveringBack ? WHITE : BLACK);
            DrawText("BACK", backButton.x + 70, backButton.y + 28, 22, hoveringBack ? GRAY : WHITE);
        }
        break;
        }

        EndDrawing();
    }

    // ---------------- Cleanup (runs after the game loop exits) ----------------
    UnloadTexture(Texture_Menu);
    CloseWindow();

    return 0;
}