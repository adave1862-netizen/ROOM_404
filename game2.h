#ifndef GAME2_H
#define GAME2_H

void game2Setup(void);
int game2Update(void); // returns G_FINISHED only when the player WINS, G_RUNNING otherwise
void game2Draw(void);
void game2Unload(void);

#endif