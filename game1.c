#include "game1.h"
#include "raylib.h"
#include <time.h>
#include <math.h>

// GAME SETTINGS
#define GRID_SIZE 4
#define TILE_COUNT 16
#define TILE_SIZE 105
#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 720
#define GRID_X 45
#define GRID_Y 155
#define MAX_MOVES 20

// HORROR COLORS
#define DARK_BLOOD CLITERAL(Color){75, 0, 8, 255}
#define BLOOD_RED CLITERAL(Color){210, 0, 30, 255}
#define DARK_BG CLITERAL(Color){3, 3, 6, 255}
#define DARK_BORDER CLITERAL(Color){95, 10, 20, 255}
#define GHOST_WHITE CLITERAL(Color){205, 195, 200, 255}
#define MUTED_RED CLITERAL(Color){155, 12, 28, 255}
#define BUTTON_GREEN CLITERAL(Color){95, 0, 15, 255}
#define BUTTON_HOVER CLITERAL(Color){185, 0, 25, 255}

// GAME STATE
int puzzle[TILE_COUNT];
int selected = -1;
int moves = 0;
int won = 0;
int gameOver = 0;
int lives = 3;
int game1ContinueRequested = 0;

// IMAGE / DRAWING FUNCTION DECLARATIONS
void LoadPuzzleImage(void);
void UnloadPuzzleImage(void);
void DrawBloodDrips(void);
void DrawHorrorBackground(void);
void DrawPuzzlePiece(int index, int piece, int selectedIndex);
void DrawNextFloorButton(void);
void DrawVictoryScreen(void);
void DrawGameOverScreen(void);
void DrawImagePreview(void);
void game1Setup(void);
void game1Update(void);
void game1Draw(void);
int CheckWin(int puzzle[]);
void ShufflePuzzle(int puzzle[]);

int CheckWin(int puzzle[])
{
    for (int i = 0; i < TILE_COUNT; i++)
    {
        if (puzzle[i] != i + 1)
        {
            return 0;
        }
    }

    return 1;
}

void ShufflePuzzle(int puzzle[])
{
    // Start with the correct arrangement.
    for (int i = 0; i < TILE_COUNT; i++)
    {
        puzzle[i] = i + 1;
    }

    // Randomly shuffle the numbers.
    for (int i = TILE_COUNT - 1; i > 0; i--)
    {
        int j = GetRandomValue(0, i);

        int temp = puzzle[i];
        puzzle[i] = puzzle[j];
        puzzle[j] = temp;
    }

    // Prevent the puzzle from starting solved.
    if (CheckWin(puzzle))
    {
        int temp = puzzle[0];
        puzzle[0] = puzzle[1];
        puzzle[1] = temp;
    }

    selected = -1;
    moves = 0;
    won = 0;
    gameOver = 0;
}

void game1Setup(void)
{
    // The main ROOM 404 program owns InitWindow() and SetTargetFPS().
    SetRandomSeed((unsigned int)time(NULL));
    game1ContinueRequested = 0;

    LoadPuzzleImage();

    ShufflePuzzle(puzzle);
}

void game1Update(void)
{
    Vector2 mouse = GetMousePosition();

    // R starts the game over with all 3 lives restored.
    if (IsKeyPressed(KEY_R))
    {
        lives = 3;
        game1ContinueRequested = 0;
        LoadPuzzleImage();
        ShufflePuzzle(puzzle);
    }

    if (won && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        Rectangle nextButton = {225, 430, 300, 65};
        if (CheckCollisionPointRec(mouse, nextButton))
        {
            // Main dialogue controller checks this and starts the next story chunk.
            game1ContinueRequested = 1;
        }
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !won && !gameOver)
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
                        won = 1;
                    }
                    else if (moves >= MAX_MOVES)
                    {
                        // One failed attempt costs one life.
                        lives--;

                        if (lives <= 0)
                        {
                            lives = 0;
                            gameOver = 1;
                        }
                        else
                        {
                            // Start a fresh attempt with a new random image.
                            LoadPuzzleImage();
                            ShufflePuzzle(puzzle);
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
}

// The ROOM 404 main.c calls game1Setup(), game1Update(), and game1Draw().

// ============================================================
// DRAWING AND IMAGE FUNCTIONS (merged from game1Draw.c)
// ============================================================

#include <math.h>

// ==========================================
// IMAGE TEXTURE
// ==========================================

Texture2D puzzleImage = {0};

void LoadPuzzleImage(void)
{
    // Available puzzle images
    const char *images[] = {
        "assets/image1g1.png",
        "assets/image2g1.png",
        "assets/image3g1.png"};

    // Randomly select an image
    int randomImage = GetRandomValue(0, 2);

    // Unload previous image
    if (puzzleImage.id != 0)
    {
        UnloadTexture(puzzleImage);
        puzzleImage = (Texture2D){0};
    }

    // Load selected image
    puzzleImage = LoadTexture(images[randomImage]);

    if (puzzleImage.id == 0)
    {
        TraceLog(LOG_ERROR, "FAILED TO LOAD IMAGE: %s",
                 images[randomImage]);
    }
    else
    {
        TraceLog(LOG_INFO, "Loaded puzzle image: %s",
                 images[randomImage]);
    }
}

void UnloadPuzzleImage(void)
{
    if (puzzleImage.id != 0)
    {
        UnloadTexture(puzzleImage);
        puzzleImage = (Texture2D){0};
    }
}

// ==========================================
// BLOOD EFFECTS
// ==========================================

void DrawBloodDrips(void)
{
    DrawRectangle(55, 0, 24, 35, DARK_BLOOD);
    DrawCircle(67, 39, 12, DARK_BLOOD);

    DrawRectangle(190, 0, 15, 24, BLOOD_RED);
    DrawCircle(197, 28, 8, BLOOD_RED);

    DrawRectangle(355, 0, 30, 43, DARK_BLOOD);
    DrawCircle(370, 48, 15, DARK_BLOOD);

    DrawRectangle(570, 0, 20, 30, BLOOD_RED);
    DrawCircle(580, 35, 10, BLOOD_RED);

    DrawRectangle(730, 0, 28, 48, DARK_BLOOD);
    DrawCircle(744, 53, 14, DARK_BLOOD);
}

// ==========================================
// HORROR BACKGROUND
// ==========================================

void DrawHorrorBackground(void)
{
    ClearBackground(DARK_BG);

    DrawRectangleGradientV(
        0, 0, WINDOW_WIDTH, WINDOW_HEIGHT,
        (Color){15, 1, 5, 255},
        (Color){1, 1, 3, 255});

    float pulse = (sinf((float)GetTime() * 1.25f) + 1.0f) * 0.5f;
    unsigned char hazeAlpha = (unsigned char)(8 + pulse * 13);

    DrawRectangleGradientV(
        0, 0, WINDOW_WIDTH, WINDOW_HEIGHT,
        (Color){65, 0, 8, hazeAlpha},
        (Color){0, 0, 0, 0});

    DrawRectangle(0, 0, 22, WINDOW_HEIGHT, (Color){0, 0, 0, 170});
    DrawRectangle(WINDOW_WIDTH - 22, 0, 22, WINDOW_HEIGHT, (Color){0, 0, 0, 170});

    DrawLine(18, 180, 38, 245, (Color){52, 7, 12, 90});
    DrawLine(20, 245, 12, 270, (Color){52, 7, 12, 80});
    DrawLine(765, 210, 744, 270, (Color){52, 7, 12, 75});
    DrawLine(744, 270, 750, 298, (Color){52, 7, 12, 70});
    DrawLine(695, 610, 730, 645, (Color){45, 5, 10, 80});

    DrawRectangle(55, 0, 15, 28, (Color){55, 0, 6, 255});
    DrawCircle(62, 31, 7, (Color){55, 0, 6, 255});

    DrawRectangle(194, 0, 8, 19, (Color){38, 0, 4, 255});
    DrawCircle(198, 22, 4, (Color){38, 0, 4, 255});

    DrawRectangle(356, 0, 19, 36, (Color){75, 0, 8, 255});
    DrawCircle(365, 39, 9, (Color){75, 0, 8, 255});

    DrawRectangle(575, 0, 12, 24, (Color){42, 0, 5, 255});
    DrawCircle(581, 28, 6, (Color){42, 0, 5, 255});

    DrawRectangle(735, 0, 18, 40, (Color){75, 0, 8, 255});
    DrawCircle(744, 44, 9, (Color){75, 0, 8, 255});

    DrawCircle(740, 120, 2, (Color){90, 0, 10, 170});
    DrawCircle(720, 130, 1, (Color){70, 0, 8, 150});
    DrawCircle(755, 140, 3, (Color){60, 0, 7, 170});
    DrawCircle(25, 520, 3, (Color){75, 0, 8, 150});
    DrawCircle(18, 535, 1, (Color){90, 0, 10, 140});
    DrawCircle(35, 540, 2, (Color){55, 0, 5, 170});

    DrawRectangle(0, WINDOW_HEIGHT - 5, WINDOW_WIDTH, 5, (Color){42, 0, 5, 255});
}

// ==========================================
// IMAGE PUZZLE PIECES
// ==========================================

void DrawPuzzlePiece(int index, int piece, int selectedIndex)
{
    int row = index / GRID_SIZE;
    int col = index % GRID_SIZE;

    Rectangle tile = {
        GRID_X + col * TILE_SIZE,
        GRID_Y + row * TILE_SIZE,
        TILE_SIZE,
        TILE_SIZE};

    Vector2 mouse = GetMousePosition();
    int hovered = CheckCollisionPointRec(mouse, tile);

    float hoverOffset = hovered ? 4.0f : 0.0f;

    Color tileColor = (piece % 2 == 0)
                          ? (Color){32, 8, 13, 255}
                          : (Color){24, 8, 12, 255};

    if (hovered)
        tileColor = (Color){75, 5, 14, 255};

    if (selectedIndex == index)
        tileColor = (Color){100, 3, 16, 255};

    Rectangle displayTile = {
        tile.x,
        tile.y - hoverOffset,
        tile.width,
        tile.height};

    if (hovered || selectedIndex == index)
    {
        DrawRectangleRec(
            (Rectangle){
                displayTile.x - 3,
                displayTile.y - 3,
                displayTile.width + 6,
                displayTile.height + 6},
            (Color){190, 0, 24, hovered ? 100 : 135});
    }

    DrawRectangleRec(displayTile, tileColor);

    // Draw image piece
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

    // Image borders
    DrawRectangleLinesEx(
        displayTile,
        (hovered || selectedIndex == index) ? 3.0f : 1.5f,
        (hovered || selectedIndex == index) ? BLOOD_RED : DARK_BORDER);

    // Selected piece indicator
    if (selectedIndex == index)
    {
        DrawRectangleLinesEx(displayTile, 3, BLOOD_RED);

        DrawText(
            "SELECTED",
            (int)displayTile.x + 12,
            (int)displayTile.y + 78,
            13,
            (Color){235, 20, 40, 255});
    }
}

// ==========================================
// NEXT FLOOR BUTTON
// ==========================================

void DrawNextFloorButton(void)
{
    Vector2 mouse = GetMousePosition();

    Rectangle button = {225, 430, 300, 65};

    int hovered = CheckCollisionPointRec(mouse, button);

    Color buttonColor = hovered ? BUTTON_HOVER : BUTTON_GREEN;

    DrawRectangleRounded(
        (Rectangle){button.x + 3, button.y + 4, button.width, button.height},
        0.12f, 8, (Color){0, 0, 0, 210});

    DrawRectangleRounded(button, 0.12f, 8, buttonColor);

    DrawRectangleRoundedLines(
        button, 0.12f, 8,
        hovered ? (Color){190, 15, 25, 255} : (Color){115, 5, 18, 255});

    const char *text = "NEXT FLOOR";

    int fontSize = 25;
    int textWidth = MeasureText(text, fontSize);

    DrawText(
        text,
        (int)(button.x + (button.width - textWidth) / 2),
        (int)(button.y + (button.height - fontSize) / 2),
        fontSize,
        GHOST_WHITE);
}

// ==========================================
// VICTORY SCREEN
// ==========================================

void DrawVictoryScreen(void)
{
    DrawRectangle(
        0, 0,
        WINDOW_WIDTH, WINDOW_HEIGHT,
        CLITERAL(Color){0, 0, 0, 220});

    DrawText("YOU SURVIVED!", 185, 245, 48, BLOOD_RED);

    DrawText(
        "THE 1ST FLOOR PUZZLE HAS BEEN SOLVED",
        140, 315, 22, GHOST_WHITE);

    DrawText(
        TextFormat("Total swaps: %d / %d", moves, MAX_MOVES),
        255, 370, 24, GHOST_WHITE);

    DrawNextFloorButton();
}

// ==========================================
// GAME OVER SCREEN
// ==========================================

void DrawGameOverScreen(void)
{
    DrawRectangle(
        0, 0,
        WINDOW_WIDTH, WINDOW_HEIGHT,
        CLITERAL(Color){0, 0, 0, 230});

    DrawText("GAME OVER", 235, 260, 50, BLOOD_RED);

    DrawText(
        "YOU LOST ALL 3 LIVES!",
        228, 330, 25, GHOST_WHITE);

    DrawText(
        "Press [R] to Restart",
        270, 400, 23, MUTED_RED);
}

// ==========================================
// IMAGE PREVIEW
// ==========================================

void DrawImagePreview(void)
{
    if (puzzleImage.id == 0)
        return;

    // Crop the image into a square
    Rectangle source = {
        0,
        256,
        (float)puzzleImage.width,
        1536};

    // Square preview
    Rectangle destination = {
        582, 490, 85, 85};

    DrawTexturePro(
        puzzleImage,
        source,
        destination,
        (Vector2){0, 0},
        0.0f,
        WHITE);

    DrawRectangleLinesEx(destination, 2, BLOOD_RED);
}

// ==========================================
// MAIN GAME DRAWING
// ==========================================

void game1Draw(void)
{

    DrawHorrorBackground();

    DrawText("BROKEN IMAGE PUZZLE", 47, 47, 34, (Color){35, 0, 4, 255});
    DrawText("BROKEN IMAGE PUZZLE", 45, 45, 34, BLOOD_RED);

    DrawText("ROOM 404  /  FLOOR 01", 48, 88, 17, GHOST_WHITE);
    DrawText("THE ROOM REMEMBERS EVERY MISTAKE", 45, 120, 13, MUTED_RED);

    for (int i = 0; i < TILE_COUNT; i++)
    {
        DrawPuzzlePiece(i, puzzle[i], selected);
    }

    DrawRectangleRounded(
        (Rectangle){493, 155, 270, 430},
        0.025f, 6,
        (Color){12, 4, 7, 235});

    DrawRectangleLinesEx(
        (Rectangle){493, 155, 270, 430},
        1,
        (Color){90, 8, 20, 255});

    int panelX = 515;

    DrawText("SURVIVAL RECORD", panelX, 170, 21, BLOOD_RED);
    DrawText("GRID: 4 x 4", panelX, 220, 18, GHOST_WHITE);
    DrawText("PIECES: 16", panelX, 255, 18, GHOST_WHITE);

    DrawText(
        TextFormat("SWAPS: %d", moves),
        panelX, 290, 22, GHOST_WHITE);

    DrawText(
        TextFormat("MAX MOVES: %d", MAX_MOVES),
        panelX, 325, 18, BLOOD_RED);

    DrawText(
        TextFormat("REMAINING: %d", MAX_MOVES - moves),
        panelX, 360, 18, GHOST_WHITE);

    // Show remaining lives.
    DrawText(
        TextFormat("LIVES: %d / 3", lives),
        panelX, 390, 20, BLOOD_RED);

    DrawText("OBJECTIVE:", panelX, 410, 18, BLOOD_RED);
    DrawText("Restore the original", panelX, 440, 16, GHOST_WHITE);
    DrawText("image to escape:", panelX, 465, 16, GHOST_WHITE);

    // Original complete image preview
    DrawImagePreview();

    DrawText(
        "[R] RESTART THE NIGHTMARE",
        45, 600, 17, GHOST_WHITE);

    DrawText(
        "RESTORE THE IMAGE. ESCAPE THE ROOM.",
        45, 640, 16, MUTED_RED);

    if (won)
        DrawVictoryScreen();

    if (gameOver)
        DrawGameOverScreen();
}
