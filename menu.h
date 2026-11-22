#ifndef MENU_H
#define MENU_H

#include <stdbool.h>

void menuSetup(void);
int menuUpdate(void);
void menuDraw(void);
void menuUnload(void);

bool menuShouldQuit(void);

#endif
