#ifndef DIALOGUE_H
#define DIALOGUE_H

// Dialogue "cartridge" for Room 404.
//
// Usage from main.c:
//   dialogueSetup(DIALOGUE_CHUNK1);           // once, when entering a dialogue state
//   while in that state:
//       if (dialogueUpdate() == G_FINISHED)   // every frame
//           -> move on to the next state (e.g. Game 1)
//       dialogueDraw();                       // every frame, between Begin/EndDrawing

// One entry per playable dialogue block. The doc's "After Game 1" section
// gets its own entry because a mini-game sits between it and the scene before.
// IMPORTANT: the order here must match the order of dialogueChunks[] in dialogue.c.
typedef enum
{
    DIALOGUE_CHUNK1,             // Scene 1 (hospital) + Scene 2 (first descent) -> GAME 1
    DIALOGUE_CHUNK1_AFTER_GAME1, // photo restored -> GAME 2
    DIALOGUE_CHUNK2,             // after Game 2: belongings + hidden frames -> GAME 3
    DIALOGUE_CHUNK3,             // the argument memory -> truck flash
    DIALOGUE_CHUNK4,             // the realization
    DIALOGUE_CHUNK5              // resolution + ending card
} dialogueChunk;

void dialogueSetup(dialogueChunk chunk);
int dialogueUpdate(void);
void dialogueDraw(void);
void dialogueUnload(void);

#endif // DIALOGUE_H