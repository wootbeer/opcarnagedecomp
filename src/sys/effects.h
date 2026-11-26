// effects.h -- optional modern effects drawn over the game picture, driven by
// the game's events (sys_event): muzzle flash, sparks, explosion smoke,
// shockwave rings and glow, screen shake, a red flash when hurt, and rumble.
// Each has its own setting; all are off by Default.

#ifndef CARNAGE_EFFECTS_H
#define CARNAGE_EFFECTS_H

// Shell thread, once a frame: advance by dt seconds (frozen while the game
// waits), then draw into the picture rectangle (needs the GL context)
void effects_update(float dt);
void effects_draw(int x, int y, int vw, int vh, int w, int h);

// Seconds of effects time; stops while the game is held or paused
double effects_clock(void);

// Screen shake for this frame, in game pixels
void effects_shake(float *dx, float *dy);

// Rumble asked for since the last call: strength 0..1 and length in ms,
// 0 when nothing is due
float effects_rumble(int *ms);

// Layers (render.cpp), drawn in game pixels into a 320x200 target with
// draw2d begun:
// 1 once after a new room came up: clear the kept scorch and blood
int effects_room_changed(void);
// the scorch, blood and dirt made since the last call, to add to the kept
// layer (premultiplied alpha)
void effects_draw_decals(void);
// Electric crackle (additive, draw2d begun): little arcs around the player's
// plasma shots and along the health bar. Game pixel (gx, gy) is drawn at
// (ox + gx * sx, oy + gy * sy).
void effects_draw_crackle(float ox, float oy, float sx, float sy, int shots, int bar);

// The strongest light this frame, for the moving shadows: its strength 0..1
// (0: none) and where it is
float effects_main_light(float *x, float *y);

// this frame's lights, added up on black
void effects_draw_lights(void);

#endif
