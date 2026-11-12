#ifndef DIALOGUE_H
#define DIALOGUE_H

typedef enum
{
    CHUNK1,
    CHUNK1_AFTER_GAME1,
    CHUNK2,
    CHUNK3,
    CHUNK4,
    CHUNK5
} DialogueChunk;

void dialogueSetup(DialogueChunk chunk);
void dialogueUpdate(void);
void dialogueDraw(void);
int dialogueIsDone(void);

#endif