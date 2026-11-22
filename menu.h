
#ifndef MENU_H
#define MENU_H

#define MENU_NONE 0
#define MENU_START 1
#define MENU_QUIT 2

void menuSetup(void);
int menuUpdate(void);
void menuDraw(void);
void menuUnload(void);

#endif
