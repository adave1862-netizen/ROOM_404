#include "menu.h"
#include "raylib.h"
#include "common.h"

// MENU SETTINGS
#define SCREEN_WIDTH 800
#define SCREEN_HEIGHT 720

#define BUTTON_WIDTH 200
#define BUTTON_HEIGHT 80
#define BUTTON_START_Y 300
#define BUTTON_X ((SCREEN_WIDTH - BUTTON_WIDTH) / 2)

#define TITLE_TEXT "MAIN MENU"
#define TITLE_FONT_SIZE 64
#define TITLE_Y 100

#define BUTTON_FONT_SIZE 22

// MENU STATE (private to this file)
static Rectangle startButton = {BUTTON_X, BUTTON_START_Y, BUTTON_WIDTH, BUTTON_HEIGHT};

static Vector2 mousePoint;
static Texture2D menuTexture;
static bool hoveringStart;

void menuSetup(void)
{
    // Free the old texture first, in case the menu is entered more than once.
    if (menuTexture.id != 0)
    {
        UnloadTexture(menuTexture);
        menuTexture = (Texture2D){0};
    }

    menuTexture = LoadTexture("assets/room 404 test.png");

    if (menuTexture.id == 0)
    {
        TraceLog(LOG_ERROR, "FAILED TO LOAD MENU IMAGE: assets/room 404 test.png");
    }

    mousePoint = (Vector2){0, 0};
    hoveringStart = false;
}

// ---------------- Update (input and state changes only) ----------------
int menuUpdate(void)
{
    mousePoint = GetMousePosition();
    hoveringStart = CheckCollisionPointRec(mousePoint, startButton);

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && hoveringStart)
    {
        return G_FINISHED; // main.c moves on to the intro dialogue
    }

    return G_RUNNING;
}

// ---------------- Draw (drawing only, no state changes) ----------------
void menuDraw(void)
{
    // Background image (skipped if it failed to load)
    if (menuTexture.id != 0)
    {
        Rectangle source = {0.0f, 0.0f, (float)menuTexture.width, (float)menuTexture.height};
        Rectangle dest = {0.0f, 0.0f, (float)SCREEN_WIDTH, (float)SCREEN_HEIGHT};

        DrawTexturePro(menuTexture, source, dest, (Vector2){0, 0}, 0.0f, WHITE);
    }

    // Title, centered
    int titleWidth = MeasureText(TITLE_TEXT, TITLE_FONT_SIZE);
    DrawText(TITLE_TEXT, (SCREEN_WIDTH - titleWidth) / 2, TITLE_Y, TITLE_FONT_SIZE, BLACK);

    // Start button
    DrawRectangleRec(startButton, hoveringStart ? WHITE : BLACK);

    int textWidth = MeasureText("START", BUTTON_FONT_SIZE);

    DrawText(
        "START",
        (int)(startButton.x + (BUTTON_WIDTH - textWidth) / 2),
        (int)(startButton.y + (BUTTON_HEIGHT - BUTTON_FONT_SIZE) / 2),
        BUTTON_FONT_SIZE,
        hoveringStart ? GRAY : WHITE);
}

void menuUnload(void)
{
    if (menuTexture.id != 0)
    {
        UnloadTexture(menuTexture);
        menuTexture = (Texture2D){0};
    }
}