// touch.h -- on-screen touch controls. They work as a virtual gamepad: the
// buttons they hold are merged with a real gamepad's (sys_pad buttons).

#ifndef CARNAGE_TOUCH_H
#define CARNAGE_TOUCH_H

#define TOUCH_MAX 8

// What the render thread needs to draw them
struct touch_view
{
	int visible, count;
	float alpha;                       // opacity setting, 1 = Default
	struct
	{
		float x, y, hw, hh, corner;   // centre, half size and corner radius in pixels
		int pressed, show;
		const char *label;
		int knob;                      // the d-pad's knob, at knobx/knoby
		float knobx, knoby, knobr;
	} shape[TOUCH_MAX];
	float textscale;
};

// Called with android_main.cpp's lock held
void touch_layout(int w, int h, float density);
void touch_event(int action, int pointer, float x, float y);  // MotionEvent actions
unsigned touch_buttons(void);
void touch_set_visible(int visible);
void touch_snapshot(touch_view *out);
int touch_menu_requested(void);   // the MENU button was pressed (reading clears it)
// Settings: size and opacity (1 = Default), mode 0 = Auto, 1 = Always, 2 = Off
void touch_settings(float scale, float alpha, int mode);

// Render thread, with the GL context current
void touch_gl_setup(void);
void touch_draw(const touch_view *v, int w, int h);

#endif
