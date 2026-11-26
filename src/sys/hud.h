// hud.h -- the Minimal HUD (settings: HUD). Needs the GL context current.

#ifndef CARNAGE_HUD_H
#define CARNAGE_HUD_H

// Draw it over the picture: x, y, vw, vh where the game's 320x200 goes
void hud_draw_minimal(int x, int y, int vw, int vh, int w, int h);

#endif
