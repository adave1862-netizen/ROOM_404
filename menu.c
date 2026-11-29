#include "menu.h"
#include "raylib.h"
#include "common.h"
#include <math.h>
#include <stddef.h>
#include <stdbool.h>

// SCREEN SETTINGS
#define SCREEN_WIDTH 800
#define SCREEN_HEIGHT 720

// BUTTON SETTINGS
#define BUTTON_WIDTH 240
#define BUTTON_HEIGHT 65

#define START_Y 390
#define QUIT_Y 475

// TITLE SETTINGS
#define TITLE_TEXT "ROOM 404"
#define TITLE_FONT_SIZE 75
#define TITLE_Y 235

// COLORS
#define MENU_WHITE (Color){225, 220, 210, 255}
#define MENU_GRAY (Color){145, 140, 130, 255}
#define MENU_DARK (Color){10, 9, 8, 255}
#define MENU_BORDER (Color){180, 170, 155, 255}

// BUTTON POSITIONS
static Rectangle startButton = {
    (SCREEN_WIDTH - BUTTON_WIDTH) / 2,
    START_Y,
    BUTTON_WIDTH,
    BUTTON_HEIGHT};

static Rectangle quitButton = {
    (SCREEN_WIDTH - BUTTON_WIDTH) / 2,
    QUIT_Y,
    BUTTON_WIDTH,
    BUTTON_HEIGHT};

// MENU VARIABLES
static Texture2D background = {0};
static Font titleFont = {0};
static bool customTitleFontLoaded = false;

static Font subtitleFont = {0};
static bool subtitleFontLoaded = false;

// BACKGROUND MUSIC & SFX
static Music menuMusic = {0};
static bool menuMusicLoaded = false;

static Sound clickedSfx = {0};
static bool clickedSfxLoaded = false;

static bool quitRequested = false;
static bool pendingAction = false;
static bool pendingQuit = false;
static float actionTimer = 0.0f;

static Vector2 mousePoint;
static bool hoveringStart = false;
static bool hoveringQuit = false;

// TITLE GLITCH VARIABLES
static float glitchTimer = 0.0f;
static float glitchDuration = 0.0f;
static bool glitchActive = false;

// ---------------- SETUP ----------------

void menuSetup(void)
{
    if (!IsAudioDeviceReady())
        InitAudioDevice();

    if (!clickedSfxLoaded)
    {
        clickedSfx = LoadSound("assets/SFX/CLICKED.wav");
        if (clickedSfx.frameCount == 0)
        {
            TraceLog(LOG_ERROR, "MENU: FAILED TO LOAD SFX: assets/SFX/CLICKED.wav");
        }
        else
        {
            SetSoundVolume(clickedSfx, 1.0f);
            clickedSfxLoaded = true;
        }
    }

    if (!menuMusicLoaded)
    {
        menuMusic = LoadMusicStream("assets/music/ROOM_404.mp3");
        if (menuMusic.stream.buffer == NULL)
        {
            TraceLog(LOG_ERROR, "MENU: FAILED TO LOAD MUSIC: assets/music/ROOM_404.mp3");
        }
        else
        {
            menuMusic.looping = true;
            SetMusicVolume(menuMusic, 0.8f);
            menuMusicLoaded = true;
            PlayMusicStream(menuMusic);
        }
    }
    else if (menuMusic.stream.buffer != NULL)
    {
        menuMusic.looping = true;
        PlayMusicStream(menuMusic);
    }

    // LOAD BACKGROUND
    background = LoadTexture("assets/bg/G2/G2 SHOT3.png");

    if (background.id == 0)
    {
        TraceLog(LOG_ERROR, "FAILED TO LOAD MENU IMAGE");
    }
    else
    {
        TraceLog(LOG_INFO, "MENU IMAGE LOADED SUCCESSFULLY");
    }

    // LOAD CUSTOM TITLE FONT
    if (FileExists("assets/fonts/font.otf"))
    {
        titleFont = LoadFontEx(
            "assets/fonts/font.otf",
            100,
            NULL,
            0);

        if (titleFont.texture.id != 0)
        {
            customTitleFontLoaded = true;
            TraceLog(LOG_INFO, "CUSTOM TITLE FONT LOADED");
        }
        else
        {
            titleFont = GetFontDefault();
            customTitleFontLoaded = false;
            TraceLog(LOG_WARNING, "CUSTOM FONT FAILED. USING DEFAULT FONT");
        }
    }
    else
    {
        titleFont = GetFontDefault();
        customTitleFontLoaded = false;

        TraceLog(
            LOG_WARNING,
            "ROOM404.ttf NOT FOUND. USING DEFAULT FONT");
    }

    // LOAD SUBTITLE FONT
    subtitleFont = LoadFontEx(
        "assets/fonts/subtitle.ttf",
        32,
        NULL,
        0);

    if (subtitleFont.texture.id != 0)
    {
        subtitleFontLoaded = true;
        TraceLog(LOG_INFO, "SUBTITLE FONT LOADED");
    }
    else
    {
        subtitleFont = GetFontDefault();
        subtitleFontLoaded = false;
        TraceLog(LOG_WARNING, "SUBTITLE FONT FAILED. USING DEFAULT FONT");
    }

    // RESET GLITCH & ACTION TIMERS
    glitchTimer = 0.0f;
    glitchDuration = 0.0f;
    glitchActive = false;

    quitRequested = false;
    pendingAction = false;
    pendingQuit = false;
    actionTimer = 0.0f;
}

// ---------------- UPDATE ----------------

int menuUpdate(void)
{
    if (menuMusicLoaded && menuMusic.stream.buffer != NULL)
    {
        UpdateMusicStream(menuMusic);
    }

    if (pendingAction)
    {
        actionTimer -= GetFrameTime();
        if (actionTimer <= 0.0f)
        {
            pendingAction = false;
            if (pendingQuit)
                quitRequested = true;
            return G_FINISHED;
        }
        return G_RUNNING;
    }

    mousePoint = GetMousePosition();

    hoveringStart =
        CheckCollisionPointRec(mousePoint, startButton);

    hoveringQuit =
        CheckCollisionPointRec(mousePoint, quitButton);

    // START BUTTON
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && hoveringStart)
    {
        if (clickedSfxLoaded && clickedSfx.frameCount > 0)
            PlaySound(clickedSfx);
        pendingQuit = false;
        pendingAction = true;
        actionTimer = 0.15f;
        return G_RUNNING;
    }

    // QUIT BUTTON
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && hoveringQuit)
    {
        if (clickedSfxLoaded && clickedSfx.frameCount > 0)
            PlaySound(clickedSfx);
        pendingQuit = true;
        pendingAction = true;
        actionTimer = 0.15f;
        return G_RUNNING;
    }

    // ESC KEY TO QUIT
    if (IsKeyPressed(KEY_ESCAPE))
    {
        quitRequested = true;
        return G_FINISHED;
    }

    return G_RUNNING;
}

bool menuShouldQuit(void)
{
    return quitRequested;
}

// ---------------- BLOOD STAIN EFFECT ----------------

static void DrawBloodStain(float x, float y, float scale)
{
    Color driedBlood = (Color){95, 8, 13, 170};
    Color darkBlood = (Color){55, 3, 8, 190};

    // Main stain
    DrawEllipse(
        (int)x,
        (int)y,
        7 * scale,
        3 * scale,
        driedBlood);

    // Small splatters
    DrawCircle(
        (int)(x - 9 * scale),
        (int)(y - 4 * scale),
        2 * scale,
        darkBlood);

    DrawCircle(
        (int)(x + 10 * scale),
        (int)(y + 3 * scale),
        2 * scale,
        driedBlood);

    DrawCircle(
        (int)(x + 4 * scale),
        (int)(y - 7 * scale),
        1.5f * scale,
        darkBlood);

    // Small downward drip
    DrawLineEx(
        (Vector2){x, y + 2 * scale},
        (Vector2){x + 1 * scale, y + 10 * scale},
        2 * scale,
        darkBlood);
}

// ---------------- DRAW BUTTON ----------------

static void DrawMenuButton(
    Rectangle button,
    const char *text,
    bool hovering)
{
    // WORN METAL COLORS - NO BLOOD
    Color panel = hovering
                      ? (Color){205, 197, 177, 255}
                      : (Color){155, 148, 132, 245};

    Color border = hovering
                       ? (Color){235, 226, 205, 255}
                       : (Color){95, 88, 76, 255};

    Color textColor = (Color){35, 30, 26, 255};

    // MAIN METAL PANEL
    DrawRectangleRec(button, panel);

    // OUTER BORDER
    DrawRectangleLinesEx(
        button,
        2.0f,
        border);

    // INNER BORDER
    DrawRectangleLinesEx(
        (Rectangle){
            button.x + 5,
            button.y + 5,
            button.width - 10,
            button.height - 10},
        1.0f,
        (Color){90, 82, 70, 180});

    // DECORATIVE METAL CORNERS
    DrawRectangle(
        (int)button.x + 7,
        (int)button.y + 7,
        7, 3,
        border);

    DrawRectangle(
        (int)(button.x + button.width - 14),
        (int)button.y + 7,
        7, 3,
        border);

    DrawRectangle(
        (int)button.x + 7,
        (int)(button.y + button.height - 10),
        7, 3,
        border);

    DrawRectangle(
        (int)(button.x + button.width - 14),
        (int)(button.y + button.height - 10),
        7, 3,
        border);

    // SUBTLE SCRATCHES
    DrawLine(
        (int)button.x + 18,
        (int)button.y + 16,
        (int)button.x + 55,
        (int)button.y + 16,
        (Color){100, 92, 78, 100});

    DrawLine(
        (int)(button.x + button.width - 65),
        (int)(button.y + button.height - 15),
        (int)(button.x + button.width - 20),
        (int)(button.y + button.height - 15),
        (Color){100, 92, 78, 100});

    // ---------------- SUBTLE BLOOD STAINS ----------------

    // Small dried blood stain on the left
    DrawEllipse(
        (int)(button.x + 35),
        (int)(button.y + 22),
        5,
        2,
        (Color){85, 8, 12, 150});

    DrawCircle(
        (int)(button.x + 42),
        (int)(button.y + 25),
        2,
        (Color){65, 5, 8, 170});

    // Small stain on the right
    DrawEllipse(
        (int)(button.x + button.width - 35),
        (int)(button.y + 43),
        4,
        2,
        (Color){90, 10, 15, 140});

    // Tiny downward drip
    DrawLineEx(
        (Vector2){
            button.x + button.width - 35,
            button.y + 44},
        (Vector2){
            button.x + button.width - 34,
            button.y + 49},
        1.5f,
        (Color){75, 5, 10, 160});

    // CENTERED BUTTON TEXT
    int textWidth = MeasureText(text, 27);

    DrawText(
        text,
        (int)(button.x + (button.width - textWidth) / 2),
        (int)(button.y + (button.height - 27) / 2),
        27,
        textColor);

    // HOVER INDICATOR
    if (hovering)
    {
        DrawText(
            ">",
            (int)button.x + 18,
            (int)button.y + 19,
            25,
            textColor);
    }
}

// ---------------- DRAW MENU ----------------

void menuDraw(void)
{
    double time = GetTime();

    // SUBTLE CAMERA MOVEMENT
    float cameraX = sinf((float)time * 0.7f) * 1.5f;
    float cameraY = cosf((float)time * 0.5f) * 1.0f;

    // BACKGROUND
    if (background.id != 0)
    {
        Rectangle source = {
            0, 0,
            (float)background.width,
            (float)background.height};

        Rectangle dest = {
            cameraX,
            cameraY,
            SCREEN_WIDTH,
            SCREEN_HEIGHT};

        DrawTexturePro(
            background,
            source,
            dest,
            (Vector2){0, 0},
            0.0f,
            WHITE);
    }
    else
    {
        ClearBackground(MENU_DARK);
    }

    // DARK OVERLAY
    DrawRectangle(
        0, 0,
        SCREEN_WIDTH,
        SCREEN_HEIGHT,
        (Color){0, 0, 0, 115});

    // BACKGROUND BLOOD STAINS
    DrawBloodStain(115, 180, 1.0f);
    DrawBloodStain(690, 150, 0.8f);
    DrawBloodStain(75, 535, 0.7f);
    DrawBloodStain(720, 570, 1.0f);
    DrawBloodStain(400, 110, 0.5f);

    // SUBTLE FLICKERING LIGHT
    float flicker = sinf((float)time * 8.0f);

    if (flicker > 0.85f)
    {
        DrawRectangle(
            0, 0,
            SCREEN_WIDTH,
            SCREEN_HEIGHT,
            (Color){255, 255, 255, 8});
    }

    // VHS SCANLINES
    for (int y = 0; y < SCREEN_HEIGHT; y += 4)
    {
        DrawLine(
            0, y,
            SCREEN_WIDTH, y,
            (Color){0, 0, 0, 35});
    }

    // TOP CAMERA INDICATOR
    DrawText(
        "PLAY  >",
        30, 25,
        20,
        MENU_WHITE);

    DrawCircle(
        755, 35,
        5,
        (Color){180, 50, 40, 220});

    // CAMERA FRAME CORNERS
    Color frameColor = (Color){190, 185, 170, 150};

    DrawLineEx((Vector2){20, 20}, (Vector2){80, 20}, 2, frameColor);
    DrawLineEx((Vector2){20, 20}, (Vector2){20, 80}, 2, frameColor);

    DrawLineEx((Vector2){780, 20}, (Vector2){720, 20}, 2, frameColor);
    DrawLineEx((Vector2){780, 20}, (Vector2){780, 80}, 2, frameColor);

    DrawLineEx((Vector2){20, 700}, (Vector2){80, 700}, 2, frameColor);
    DrawLineEx((Vector2){20, 700}, (Vector2){20, 640}, 2, frameColor);

    DrawLineEx((Vector2){780, 700}, (Vector2){720, 700}, 2, frameColor);
    DrawLineEx((Vector2){780, 700}, (Vector2){780, 640}, 2, frameColor);

    // ---------------- TITLE GLITCH EFFECT ----------------

    // RANDOM GLITCH TIMING
    glitchTimer -= GetFrameTime();

    if (glitchTimer <= 0.0f)
    {
        if (GetRandomValue(0, 100) < 30)
        {
            glitchActive = true;
            glitchDuration = GetRandomValue(4, 10) / 100.0f;
        }
        else
        {
            glitchActive = false;
        }

        glitchTimer = GetRandomValue(10, 50) / 100.0f;
    }

    if (glitchActive)
    {
        glitchDuration -= GetFrameTime();

        if (glitchDuration <= 0.0f)
        {
            glitchActive = false;
        }
    }

    // TITLE DIMENSIONS
    Vector2 titleSize = MeasureTextEx(
        titleFont,
        TITLE_TEXT,
        TITLE_FONT_SIZE,
        1);

    int titleWidth = (int)titleSize.x;

    int titleX = (SCREEN_WIDTH - titleWidth) / 2;
    int titleY = TITLE_Y;

    // GLITCH DISPLACEMENT
    int glitchX = 0;
    int glitchY = 0;

    if (glitchActive)
    {
        glitchX = GetRandomValue(-8, 8);
        glitchY = GetRandomValue(-3, 3);

        // RED GHOST TEXT
        DrawTextEx(
            titleFont,
            TITLE_TEXT,
            (Vector2){
                titleX + glitchX - 4,
                titleY + glitchY},
            TITLE_FONT_SIZE,
            1,
            (Color){220, 20, 35, 180});

        // CYAN GHOST TEXT
        DrawTextEx(
            titleFont,
            TITLE_TEXT,
            (Vector2){
                titleX + glitchX + 4,
                titleY - glitchY},
            TITLE_FONT_SIZE,
            1,
            (Color){30, 190, 210, 150});

        // RANDOM HORIZONTAL GLITCH BARS
        for (int i = 0; i < 3; i++)
        {
            int barY = titleY + GetRandomValue(
                                    5,
                                    TITLE_FONT_SIZE - 5);

            int barX = titleX + GetRandomValue(-20, 20);

            int barWidth = GetRandomValue(
                30,
                titleWidth / 2);

            DrawRectangle(
                barX,
                barY,
                barWidth,
                GetRandomValue(2, 5),
                (Color){220, 220, 220, 100});
        }
    }

    // TITLE SHADOW
    DrawTextEx(
        titleFont,
        TITLE_TEXT,
        (Vector2){
            titleX + 3,
            titleY + 4},
        TITLE_FONT_SIZE,
        1,
        (Color){0, 0, 0, 220});

    // MAIN TITLE
    DrawTextEx(
        titleFont,
        TITLE_TEXT,
        (Vector2){
            titleX + glitchX,
            titleY + glitchY},
        TITLE_FONT_SIZE,
        1,
        MENU_WHITE);

    // TITLE BLOOD STAINS
    DrawBloodStain(titleX + 25, titleY + 12, 0.45f);
    DrawBloodStain(titleX + titleWidth - 20, titleY + 55, 0.5f);

    // OCCASIONAL TITLE FLICKER
    if (glitchActive && GetRandomValue(0, 10) > 7)
    {
        DrawRectangle(
            titleX,
            titleY,
            titleWidth,
            TITLE_FONT_SIZE,
            (Color){0, 0, 0, 70});
    }

    // ---------------- TITLE UNDERLINE ----------------

    DrawLineEx(
        (Vector2){230, 325},
        (Vector2){570, 325},
        2,
        MENU_GRAY);

    // SUBTITLE
    const char *subtitle = "Missing fragments of the pass.";

    float subtitleSize = 24.0f;
    float subtitleSpacing = 2.0f;

    Vector2 subtitleMeasure = MeasureTextEx(
        subtitleFont,
        subtitle,
        subtitleSize,
        subtitleSpacing);

    float subtitleX = (SCREEN_WIDTH - subtitleMeasure.x) / 2.0f;
    float subtitleY = 345;

    DrawTextEx(
        subtitleFont,
        subtitle,
        (Vector2){subtitleX, subtitleY},
        subtitleSize,
        subtitleSpacing,
        (Color){214, 200, 176, 255});
    // ---------------- BUTTONS ----------------

    DrawMenuButton(
        startButton,
        "START",
        hoveringStart);

    DrawMenuButton(
        quitButton,
        "QUIT",
        hoveringQuit);

    // ---------------- BOTTOM CAMERA TIMESTAMP ----------------

    DrawText(
        "REC  //  ROOM 404",
        30, 665,
        16,
        MENU_GRAY);

    DrawText(
        "CAM 01",
        690, 665,
        16,
        MENU_GRAY);
}

// ---------------- UNLOAD ----------------

void menuUnload(void)
{
    if (background.id != 0)
    {
        UnloadTexture(background);
        background = (Texture2D){0};
    }

    if (customTitleFontLoaded)
    {
        UnloadFont(titleFont);
        titleFont = (Font){0};
        customTitleFontLoaded = false;
    }

    if (subtitleFontLoaded)
    {
        UnloadFont(subtitleFont);
        subtitleFont = (Font){0};
        subtitleFontLoaded = false;
    }

    if (clickedSfxLoaded)
    {
        UnloadSound(clickedSfx);
        clickedSfx = (Sound){0};
        clickedSfxLoaded = false;
    }

    if (menuMusicLoaded)
    {
        StopMusicStream(menuMusic);
        UnloadMusicStream(menuMusic);
        menuMusic = (Music){0};
        menuMusicLoaded = false;
    }
}