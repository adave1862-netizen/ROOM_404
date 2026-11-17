#include "raylib.h"
#include "common.h"

int screenWidth = 800;
int screenHeight = 720;

int buttonWidth = 200;
int buttonHeight = 80;
int buttonSpacing = 15;
int buttonStartY = 300;
int buttonX = (screenWidth - buttonWidth) / 2;

// Button 1: Start
static Rectangle startButton = {buttonX, buttonStartY, buttonWidth, buttonHeight};
static Rectangle quitButton = {buttonX, buttonStartY + 1 * (buttonHeight + buttonSpacing), buttonWidth, buttonHeight};
static Rectangle backButton = {buttonX, buttonStartY + 2 * (buttonHeight + buttonSpacing), buttonWidth, buttonHeight};

const char *titleText = "MAIN MENU";
const int titleFontSize = 64;
const int titleY = 100;

static bool shouldQuit = false;

void menuSetup(void)
{
    Texture2D Texture_Menu = LoadTexture("assets/room 404 test.png");

    static Vector2 mousePoint = GetMousePosition();
    static bool hoveringStart = false;
    static bool hoveringQuit = false;
    static bool hoveringBack = false;

    Rectangle source = {0.0f, 0.0f, (float)Texture_Menu.width, (float)Texture_Menu.height};
    Rectangle dest = {0.0f, 0.0f, (float)GetScreenWidth(), (float)GetScreenHeight()};
}

void menuUpdate(void)
{
    // ---------------- Update (input and state changes only) ----------------

    hoveringStart = CheckCollisionPointRec(mousePoint, startButton);
    hoveringQuit = CheckCollisionPointRec(mousePoint, quitButton);

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
    {
        if (hoveringStart)
            return G_FINISHED; // Transition to the start screen
        else if (hoveringQuit)
            shouldQuit = true;
    }
}

// ---------------- Draw (drawing only, no state changes) ----------------

void menuDraw(void)
{
    Rectangle source = {0.0f, 0.0f, (float)Texture_Menu.width, (float)Texture_Menu.height};
    Rectangle dest = {0.0f, 0.0f, (float)GetScreenWidth(), (float)GetScreenHeight()};
    ClearBackground(BLACK);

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

    EndDrawing();
}
