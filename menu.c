#include "menu.h"
#include "raylib.h"
#include "common.h"

// MENU SETTINGS
#define SCREEN_WIDTH 800
#define SCREEN_HEIGHT 720

#define BUTTON_WIDTH 200
#define BUTTON_HEIGHT 80
#define BUTTON_SPACING 15
#define BUTTON_START_Y 300
#define BUTTON_X ((SCREEN_WIDTH - BUTTON_WIDTH) / 2)

#define TITLE_TEXT "MAIN MENU"
#define TITLE_FONT_SIZE 64
#define TITLE_Y 100

#define BUTTON_FONT_SIZE 22

// MENU STATE (private to this file)
static Rectangle startButton = {BUTTON_X, BUTTON_START_Y, BUTTON_WIDTH, BUTTON_HEIGHT};
static Rectangle quitButton = {BUTTON_X, BUTTON_START_Y + (BUTTON_HEIGHT + BUTTON_SPACING), BUTTON_WIDTH, BUTTON_HEIGHT};

static Vector2 mousePoint;
static Texture2D menuTexture;
static bool hoveringStart;
static bool hoveringQuit;
static bool shouldQuit;

void menuSetup(void)
{
    // Free the old texture first, in case the menu is entered more than once.
    if (menuTexture.id != 0)
    {
        UnloadTexture(menuTexture);
        menuTexture = (Texture2D){0};
    }

    menuTexture = LoadTexture("assets/bg/G2/G2 SHOT3.png");

    if (menuTexture.id == 0)
    {
        TraceLog(LOG_ERROR, "FAILED TO LOAD MENU IMAGE: assets/bg/SHOT 2.png");
    }

    mousePoint = (Vector2){0, 0};
    hoveringStart = false;
    hoveringQuit = false;
    shouldQuit = false;
}

// ---------------- Update (input and state changes only) ----------------
int menuUpdate(void)
{
    mousePoint = GetMousePosition();
    hoveringStart = CheckCollisionPointRec(mousePoint, startButton);
    hoveringQuit = CheckCollisionPointRec(mousePoint, quitButton);

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
    {
        if (hoveringStart)
            return G_FINISHED; // main.c moves on to the intro dialogue

        if (hoveringQuit)
            shouldQuit = true; // main.c reads this through menuShouldQuit()
    }

    return G_RUNNING;
}

// Draws one button with its label centered inside it.
static void DrawMenuButton(Rectangle button, const char *label, bool hovered)
{
    DrawRectangleRec(button, hovered ? WHITE : BLACK);

    int textWidth = MeasureText(label, BUTTON_FONT_SIZE);

    DrawText(
        label,
        (int)(button.x + (button.width - textWidth) / 2),
        (int)(button.y + (button.height - BUTTON_FONT_SIZE) / 2),
        BUTTON_FONT_SIZE,
        hovered ? GRAY : WHITE);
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

    DrawMenuButton(startButton, "START", hoveringStart);
    DrawMenuButton(quitButton, "QUIT", hoveringQuit);
}

void menuUnload(void)
{
    if (menuTexture.id != 0)
    {
        UnloadTexture(menuTexture);
        menuTexture = (Texture2D){0};
    }
}

bool menuShouldQuit(void)
{
    return shouldQuit;
}