// render.h -- the shared OpenGL renderer (PC and Android). Needs the GL
// context current.

#ifndef CARNAGE_RENDER_H
#define CARNAGE_RENDER_H

// Make the GL objects, again after the context is lost (Android)
void render_setup(void);

// Clear the screen and draw the game picture as the Display setting says
void render_game(int w, int h);

// Where the picture goes in a w x h screen
void render_rect(int w, int h, int *x, int *y, int *vw, int *vh);

#endif
