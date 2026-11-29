#include "game1.h"
#include "raylib.h"
#include "common.h"
#include <time.h>
#include <math.h>
#include <stdbool.h>

// GAME SETTINGS
#define GRID_SIZE 4
#define TILE_COUNT 16
#define TILE_SIZE 105
#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 720
#define GRID_X 190
#define GRID_Y 55
#define BOARD_SIZE (GRID_SIZE * TILE_SIZE)
#define RECORD_X GRID_X
#define RECORD_Y (GRID_Y + BOARD_SIZE + 12)
#define RECORD_WIDTH BOARD_SIZE
#define RECORD_HEIGHT 112
#define MAX_MOVES 20
#define MAX_LIVES 3

// COLORS
#define DARK_BG CLITERAL(Color){3, 3, 6, 255}
#define BOARD_BORDER CLITERAL(Color){155, 155, 160, 255}
#define RECORD_BG CLITERAL(Color){65, 65, 70, 255}
#define RECORD_TEXT CLITERAL(Color){235, 235, 235, 255}
#define MUTED_TEXT CLITERAL(Color){190, 190, 195, 255}
#define BUTTON_COLOR CLITERAL(Color){55, 55, 60, 255}
#define BUTTON_HOVER CLITERAL(Color){90, 90, 95, 255}

// GAME STATE
static int puzzle[TILE_COUNT];
static int selected = -1;
static int moves = 0;
static int state = G_RUNNING;
static int gameOver = 0;
static int lives = MAX_LIVES;
int game1ContinueRequested = 0; // public: declared extern in game1.h

static Rectangle button = {250, 430, 300, 65};

// BACKGROUND MUSIC
static Music game1Music = {0};
static bool game1MusicLoaded = false;

static Sound pageFlipSfx = {0};
static bool pageFlipSfxLoaded = false;

static Sound crampleSfx = {0};
static bool crampleSfxLoaded = false;

// PRIVATE FUNCTION DECLARATIONS
static void LoadPuzzleImage(void);
static void DrawHorrorBackground(void);
static void DrawPuzzlePiece(int index, int piece, int selectedIndex);
static void DrawGameOverScreen(void);
static void DrawNextFloorButton(void);
static void DrawVictoryScreen(void);
static int CheckWin(const int board[]);
static void ShufflePuzzle(int board[]);

static Texture2D G1_BG;

// PUBLIC FUNCTIONS (declared in game1.h)
void game1Setup(void);
int game1Update(void);
void game1Draw(void);
void UnloadPuzzleImage(void);

static int CheckWin(const int board[])
{
    for (int i = 0; i < TILE_COUNT; i++)
    {
        if (board[i] != i + 1)
        {
            return 0;
        }
    }

    return 1;
}

static void ShufflePuzzle(int board[])
{
    // Start with the correct arrangement.
    for (int i = 0; i < TILE_COUNT; i++)
    {
        board[i] = i + 1;
    }

    // Randomly shuffle the numbers.
    for (int i = TILE_COUNT - 1; i > 0; i--)
    {
        int j = GetRandomValue(0, i);

        int temp = board[i];
        board[i] = board[j];
        board[j] = temp;
    }

    // Prevent the puzzle from starting solved.
    if (CheckWin(board))
    {
        int temp = board[0];
        board[0] = board[1];
        board[1] = temp;
    }

    selected = -1;
    moves = 0;
    state = G_RUNNING;
    gameOver = 0;
}

void game1Setup(void)
{
    // The main ROOM 404 program owns InitWindow() and SetTargetFPS().
    SetRandomSeed((unsigned int)time(NULL));
    game1ContinueRequested = 0;
    lives = MAX_LIVES;

    if (!IsAudioDeviceReady())
        InitAudioDevice();

    if (!pageFlipSfxLoaded)
    {
        pageFlipSfx = LoadSound("assets/SFX/PAGES.wav");
        if (pageFlipSfx.frameCount == 0)
        {
            TraceLog(LOG_ERROR, "GAME1: FAILED TO LOAD SFX: assets/SFX/PAGES.wav");
        }
        else
        {
            SetSoundVolume(pageFlipSfx, 0.8f);
            pageFlipSfxLoaded = true;
        }
    }

    if (!crampleSfxLoaded)
    {
        crampleSfx = LoadSound("assets/SFX/CRAMPLE.wav");
        if (crampleSfx.frameCount == 0)
        {
            TraceLog(LOG_ERROR, "GAME1: FAILED TO LOAD SFX: assets/SFX/CRAMPLE.wav");
        }
        else
        {
            SetSoundVolume(crampleSfx, 0.8f);
            crampleSfxLoaded = true;
        }
    }

    if (!game1MusicLoaded)
    {
        game1Music = LoadMusicStream("assets/music/GAME1.mp3");
        if (game1Music.stream.buffer == NULL)
        {
            TraceLog(LOG_ERROR, "GAME1: FAILED TO LOAD MUSIC: assets/music/GAME1.mp3");
        }
        else
        {
            game1Music.looping = true;
            SetMusicVolume(game1Music, 0.8f);
            game1MusicLoaded = true;
            PlayMusicStream(game1Music);
        }
    }
    else if (game1Music.stream.buffer != NULL)
    {
        game1Music.looping = true;
        PlayMusicStream(game1Music);
    }

    LoadPuzzleImage();
    ShufflePuzzle(puzzle);
}

int game1Update(void)
{
    if (game1MusicLoaded && game1Music.stream.buffer != NULL)
    {
        UpdateMusicStream(game1Music);
    }

    Vector2 mouse = GetMousePosition();

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        if (pageFlipSfxLoaded && pageFlipSfx.frameCount > 0)
        {
            PlaySound(pageFlipSfx);
        }
    }

    // Restart is available only after all three attempts have been lost.
    if (gameOver && IsKeyPressed(KEY_R))
    {
        lives = MAX_LIVES;
        game1ContinueRequested = 0;
        ShufflePuzzle(puzzle);
        if (crampleSfxLoaded && crampleSfx.frameCount > 0)
            PlaySound(crampleSfx);
    }

    if (state == G_FINISHED && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        if (CheckCollisionPointRec(mouse, button))
        {
            // Main dialogue controller checks this and starts the next story chunk.
            return G_FINISHED;
        }
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && state != G_FINISHED && !gameOver)
    {
        for (int i = 0; i < TILE_COUNT; i++)
        {
            int row = i / GRID_SIZE;
            int col = i % GRID_SIZE;
            Rectangle tile = {
                GRID_X + col * TILE_SIZE,
                GRID_Y + row * TILE_SIZE,
                TILE_SIZE,
                TILE_SIZE};

            if (CheckCollisionPointRec(mouse, tile))
            {
                if (selected == -1)
                {
                    selected = i;
                }
                else if (selected != i)
                {
                    int temp = puzzle[selected];
                    puzzle[selected] = puzzle[i];
                    puzzle[i] = temp;
                    selected = -1;
                    moves++;

                    if (CheckWin(puzzle))
                    {
                        state = G_FINISHED;
                    }
                    else if (moves >= MAX_MOVES)
                    {
                        lives--;

                        if (lives <= 0)
                        {
                            lives = 0;
                            gameOver = 1;
                        }
                        else
                        {
                            ShufflePuzzle(puzzle);
                            if (crampleSfxLoaded && crampleSfx.frameCount > 0)
                                PlaySound(crampleSfx);
                        }
                    }
                }
                else
                {
                    selected = -1;
                }
                break;
            }
        }
    }

    return G_RUNNING;
}

// The ROOM 404 main.c calls game1Setup(), game1Update(), and game1Draw().

// ============================================================
// DRAWING AND IMAGE FUNCTIONS (merged from game1Draw.c)
// ============================================================

// IMAGE TEXTURE
static Texture2D puzzleImage = {0};

static void LoadPuzzleImage(void)
{
    const char *imagePath = "assets/GAME ASSETS/G1 ASSET.png";
    const char *bgPath = "assets/bg/G1/G1 SHOT3.png";

    // Unload previous textures before loading again.
    if (puzzleImage.id != 0)
    {
        UnloadTexture(puzzleImage);
        puzzleImage = (Texture2D){0};
    }
    if (G1_BG.id != 0)
    {
        UnloadTexture(G1_BG);
        G1_BG = (Texture2D){0};
    }

    puzzleImage = LoadTexture(imagePath);
    if (puzzleImage.id == 0)
        TraceLog(LOG_ERROR, "FAILED TO LOAD IMAGE: %s", imagePath);
    else
        TraceLog(LOG_INFO, "Loaded puzzle image: %s", imagePath);

    G1_BG = LoadTexture(bgPath);
    if (G1_BG.id == 0)
        TraceLog(LOG_ERROR, "FAILED TO LOAD BG: %s", bgPath);
    else
        TraceLog(LOG_INFO, "Loaded background image: %s", bgPath);
}

void UnloadPuzzleImage(void)
{
    if (puzzleImage.id != 0)
    {
        UnloadTexture(puzzleImage);
        puzzleImage = (Texture2D){0};
    }
    if (G1_BG.id != 0)
    {
        UnloadTexture(G1_BG);
        G1_BG = (Texture2D){0};
    }
    if (pageFlipSfxLoaded)
    {
        UnloadSound(pageFlipSfx);
        pageFlipSfx = (Sound){0};
        pageFlipSfxLoaded = false;
    }
    if (game1MusicLoaded)
    {
        StopMusicStream(game1Music);
        UnloadMusicStream(game1Music);
        game1Music = (Music){0};
        game1MusicLoaded = false;
    }
}

// BACKGROUND
static void DrawHorrorBackground(void)
{
    ClearBackground(DARK_BG);

    // 1. Draw G1_BG at the very bottom layer, scaled to fit the window
    if (G1_BG.id != 0)
    {
        Rectangle src = {0, 0, (float)G1_BG.width, (float)G1_BG.height};
        Rectangle dst = {0, 0, (float)WINDOW_WIDTH, (float)WINDOW_HEIGHT};
        DrawTexturePro(G1_BG, src, dst, (Vector2){0, 0}, 0.0f, WHITE);
    }

    // 2. Semi-transparent horror gradient overlay (alpha lowered so G1_BG stays visible)
    DrawRectangleGradientV(
        0, 0, WINDOW_WIDTH, WINDOW_HEIGHT,
        (Color){15, 1, 5, 140},
        (Color){1, 1, 3, 180});

    float pulse = (sinf((float)GetTime() * 1.25f) + 1.0f) * 0.5f;
    unsigned char hazeAlpha = (unsigned char)(8 + pulse * 13);

    DrawRectangleGradientV(
        0, 0, WINDOW_WIDTH, WINDOW_HEIGHT,
        (Color){35, 15, 20, hazeAlpha},
        (Color){0, 0, 0, 0});

    // Subtle side shadows
    DrawRectangle(0, 0, 22, WINDOW_HEIGHT, (Color){0, 0, 0, 170});
    DrawRectangle(WINDOW_WIDTH - 22, 0, 22, WINDOW_HEIGHT, (Color){0, 0, 0, 170});
    DrawRectangle(0, WINDOW_HEIGHT - 5, WINDOW_WIDTH, 5, (Color){15, 10, 12, 255});
}

// IMAGE PUZZLE PIECES
static void DrawPuzzlePiece(int index, int piece, int selectedIndex)
{
    int row = index / GRID_SIZE;
    int col = index % GRID_SIZE;

    Rectangle tile = {
        GRID_X + col * TILE_SIZE,
        GRID_Y + row * TILE_SIZE,
        TILE_SIZE,
        TILE_SIZE};

    Rectangle displayTile = tile;

    // A subtle shade identifies the currently selected piece without adding
    // individual red borders around the puzzle pieces.
    if (selectedIndex == index)
    {
        DrawRectangleRec(displayTile, (Color){255, 255, 255, 45});
    }

    // Draw image piece.
    if (puzzleImage.id != 0 && piece >= 1 && piece <= TILE_COUNT)
    {
        int pieceIndex = piece - 1;

        float pieceWidth = (float)puzzleImage.width / GRID_SIZE;
        float pieceHeight = (float)puzzleImage.height / GRID_SIZE;

        Rectangle source = {
            (pieceIndex % GRID_SIZE) * pieceWidth,
            (pieceIndex / GRID_SIZE) * pieceHeight,
            pieceWidth,
            pieceHeight};

        DrawTexturePro(
            puzzleImage,
            source,
            displayTile,
            (Vector2){0, 0},
            0.0f,
            WHITE);
    }
}

// NEXT FLOOR BUTTON
static void DrawNextFloorButton(void)
{
    Vector2 mouse = GetMousePosition();
    int hovered = CheckCollisionPointRec(mouse, button);
    Color buttonColor = hovered ? BUTTON_HOVER : BUTTON_COLOR;

    DrawRectangleRounded(
        (Rectangle){button.x + 3, button.y + 4, button.width, button.height},
        0.12f, 8, (Color){0, 0, 0, 210});

    DrawRectangleRounded(button, 0.12f, 8, buttonColor);
    DrawRectangleRoundedLines(button, 0.12f, 8, BOARD_BORDER);

    const char *text = "NEXT FLOOR";
    int fontSize = 25;
    int textWidth = MeasureText(text, fontSize);

    DrawText(
        text,
        (int)(button.x + (button.width - textWidth) / 2),
        (int)(button.y + (button.height - fontSize) / 2),
        fontSize,
        RECORD_TEXT);
}

// VICTORY SCREEN
static void DrawVictoryScreen(void)
{
    DrawRectangle(
        0, 0,
        WINDOW_WIDTH, WINDOW_HEIGHT,
        CLITERAL(Color){0, 0, 0, 220});

    DrawText("YOU SURVIVED!", 235, 245, 48, RECORD_TEXT);
    DrawText(
        "THE 1ST FLOOR PUZZLE HAS BEEN SOLVED",
        140, 315, 22, RECORD_TEXT);

    DrawText(
        TextFormat("Total swaps: %d / %d", moves, MAX_MOVES),
        255, 370, 24, RECORD_TEXT);

    DrawNextFloorButton();
}

// GAME OVER SCREEN
static void DrawGameOverScreen(void)
{
    DrawRectangle(
        0, 0,
        WINDOW_WIDTH, WINDOW_HEIGHT,
        CLITERAL(Color){0, 0, 0, 230});

    DrawText("GAME OVER", 275, 260, 50, RECORD_TEXT);
    DrawText(
        TextFormat("YOU LOST ALL %d LIVES!", MAX_LIVES),
        228, 330, 25, RECORD_TEXT);

    DrawText(
        "Press [R] to Restart",
        270, 400, 23, MUTED_TEXT);
}

// MAIN GAME DRAWING
void game1Draw(void)
{
    DrawHorrorBackground();

    // Draw all 16 image pieces.
    for (int i = 0; i < TILE_COUNT; i++)
    {
        DrawPuzzlePiece(i, puzzle[i], selected);
    }

    // One clean border surrounds the complete image puzzle.
    Rectangle boardBox = {
        GRID_X, GRID_Y, BOARD_SIZE, BOARD_SIZE};

    DrawRectangleLinesEx(boardBox, 3.0f, BOARD_BORDER);

    // Survival record sits directly below the puzzle in a gray panel.
    Rectangle recordBox = {
        RECORD_X, RECORD_Y, RECORD_WIDTH, RECORD_HEIGHT};

    DrawRectangleRec(recordBox, RECORD_BG);
    DrawRectangleLinesEx(recordBox, 2.0f, BOARD_BORDER);

    DrawText("SURVIVAL RECORD", RECORD_X + 18, RECORD_Y + 12, 20, RECORD_TEXT);

    DrawText(
        TextFormat("SWAPS: %d / %d", moves, MAX_MOVES),
        RECORD_X + 18, RECORD_Y + 48, 18, RECORD_TEXT);

    DrawText(
        TextFormat("REMAINING: %d", MAX_MOVES - moves),
        RECORD_X + 225, RECORD_Y + 48, 18, RECORD_TEXT);

    DrawText(
        TextFormat("LIVES: %d / %d", lives, MAX_LIVES),
        RECORD_X + 18, RECORD_Y + 78, 18, RECORD_TEXT);

    if (state == G_FINISHED)
    {
        DrawVictoryScreen();
    }

    if (gameOver)
        DrawGameOverScreen();
}