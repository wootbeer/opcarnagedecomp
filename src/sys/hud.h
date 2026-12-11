// hud.h -- the Minimal HUD (settings: HUD). Needs the GL context current.

#ifndef CARNAGE_HUD_H
#define CARNAGE_HUD_H

// Draw it over the picture: x, y, vw, vh where the game's 320x200 goes
void hud_draw_minimal(int x, int y, int vw, int vh, int w, int h);

// Buttons drawn over the top of the screen (Android's touch controls), in
// screen pixels; the HUD moves out from under them. Set each frame.
struct hud_rect { float x0, y0, x1, y1; };
extern hud_rect hud_avoid[4];
extern int hud_navoid;

#endif
