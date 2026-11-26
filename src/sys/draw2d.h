// draw2d.h -- simple 2D drawing over the game in screen pixels: soft rounded
// boxes and circles, and text in the 8x16 font. Used by the menu and the
// touch controls. Needs the GL context current.

#ifndef CARNAGE_DRAW2D_H
#define CARNAGE_DRAW2D_H

void draw2d_setup(void);
void draw2d_begin(int w, int h);
void draw2d_end(void);

// A box centred at x,y with half size hw,hh and rounded corners (corner =
// hw = hh makes a circle). Colour components 0..1.
void draw2d_box(float x, float y, float hw, float hh, float corner,
	float r, float g, float b, float a);

// A filled circle without the box rim: soft fades out from the middle
// (glows, smoke), otherwise a plain dot
void draw2d_dot(float x, float y, float radius, int soft, float r, float g, float b, float a);

// A plain rectangle, hard edged (pixels)
void draw2d_rect(float x0, float y0, float x1, float y1, float r, float g, float b, float a);

// The outline of a circle
void draw2d_ring(float x, float y, float radius, float thickness, float r, float g, float b, float a);

// Add light instead of painting over (glows, sparks); off again for normal
void draw2d_additive(int on);

// Text in the 8x16 font at an integer scale. align: -1 left edge at x,
// 0 centred on x, 1 right edge at x. y is the vertical centre.
void draw2d_text(const char *s, float x, float y, float scale, int align,
	float r, float g, float b, float a);
float draw2d_text_width(const char *s, float scale);

#endif
