// menu.h -- the port's settings menu, drawn over the game with draw2d on PC
// and Android. The game waits while it's open (sys_hold).
// Opened with Start on a gamepad, F10 on a keyboard or MENU on the touch
// controls. A/Enter picks, B/Esc goes back, Start closes.

#ifndef CARNAGE_MENU_H
#define CARNAGE_MENU_H

enum { MENU_UP, MENU_DOWN, MENU_LEFT, MENU_RIGHT, MENU_OK, MENU_BACK, MENU_CLOSE };

int menu_is_open(void);
void menu_open(void);
void menu_close(void);

void menu_key(int key);
void menu_pad(unsigned buttons, float lx, float ly);   // call every frame while open
void menu_touch(int action, float x, float y);        // MotionEvent-style actions 0 down, 1 up, 2 move
void menu_draw(int w, int h);

// Read and clear: a setting changed / the player picked Quit
int menu_changed(void);
// Android: Share log was picked
int menu_share_log(void);
// Android: the refresh rates the screen offers, for the Screen rate setting
void menu_set_refresh_rates(const int *hz, int n);
int menu_quit(void);

#endif
