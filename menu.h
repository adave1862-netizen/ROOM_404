#ifndef MENU_H
#define MENU_H

#include <stdbool.h>

void menuSetup(void);
int menuUpdate(void); // returns G_FINISHED when Start is clicked, G_RUNNING otherwise
void menuDraw(void);
void menuUnload(void);

// True once the player has clicked Quit. main.c checks this to close the game.
bool menuShouldQuit(void);

#endif