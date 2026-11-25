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

// Screen shake for this frame, in game pixels
void effects_shake(float *dx, float *dy);

// Rumble asked for since the last call: strength 0..1 and length in ms,
// 0 when nothing is due
float effects_rumble(int *ms);

#endif
