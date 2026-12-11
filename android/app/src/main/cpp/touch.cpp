// touch.cpp -- on-screen touch controls: a d-pad on the left, Fire, Bomb and
// Weapon on the right, Esc, Pause and Menu (the settings) at the top. With
// Touch fire on Aim stick, Fire is a stick: push it to aim and fire that way
// while moving freely (like the right stick); a tap fires straight on. They
// press the same virtual gamepad buttons as a real gamepad, so menus and Y/N
// questions work too. In Auto mode they show when the screen is touched and
// hide when a gamepad or keyboard is used; Off leaves only Menu.

#include "touch.h"
#include "sys.h"
#include "settings.h"
#include "draw2d.h"
#include "hud.h"
#include <math.h>

enum { C_DPAD, C_FIRE, C_BOMB, C_WEAPON, C_ESC, C_PAUSE, C_MENU, NCONTROLS };

struct control
{
	float x, y, hw, hh, corner;   // pixels
	unsigned bit;
	const char *label;
};

static control controls[NCONTROLS];
static int pointer_on[10];          // control each pointer is holding, -1 = none
static unsigned pointer_dir[10];    // d-pad directions held by that pointer
static int visible, laid_out;
static int layout_w, layout_h;
static float textscale = 1;
static float size_setting = 1, alpha_setting = 1;
static int mode_setting;           // 0 Auto, 1 Always, 2 Off
static float aim_x[10], aim_y[10];  // Aim stick: each pointer's push from Fire's centre
static int menu_request;

void touch_settings(float scale, float alpha, int mode)
{
	size_setting = scale;
	alpha_setting = alpha;
	mode_setting = mode;
	laid_out = laid_out ? 2 : 0;   // lay out again at the new size
}

int touch_menu_requested(void)
{
	int r = menu_request;
	menu_request = 0;
	return r;
}

// ---- layout ----------------------------------------------------------------

void touch_layout(int w, int h, float density)
{
	if (w == layout_w && h == layout_h && laid_out == 1) return;
	layout_w = w;
	layout_h = h;
	if (!laid_out)
		for (int i = 0; i < 10; i++) pointer_on[i] = -1;
	laid_out = 1;

	float d = (density > 0 ? density : 1) * size_setting;
#define DP(v) ((v) * d)
	controls[C_DPAD] = { DP(100), h - DP(100), DP(72), DP(72), DP(72), 0, "" };
	controls[C_FIRE] = { w - DP(96), h - DP(104), DP(46), DP(46), DP(46), ACT_BIT(ACT_FIRE), "FIRE" };
	controls[C_BOMB] = { w - DP(58), h - DP(226), DP(34), DP(34), DP(34), ACT_BIT(ACT_BOMB), "BOMB" };
	controls[C_WEAPON] = { w - DP(148), h - DP(214), DP(34), DP(34), DP(34), ACT_BIT(ACT_WEAPON), "WPN" };
	controls[C_ESC] = { DP(56), DP(36), DP(40), DP(20), DP(10), ACT_BIT(ACT_ESC), "ESC" };
	controls[C_PAUSE] = { w - DP(56), DP(36), DP(40), DP(20), DP(10), ACT_BIT(ACT_PAUSE), "PAUSE" };
	controls[C_MENU] = { w - DP(56), DP(88), DP(40), DP(20), DP(10), 0, "MENU" };
#undef DP

	// keep everything on screen
	for (int i = 0; i < NCONTROLS; i++)
	{
		control *c = &controls[i];
		if (c->x < c->hw) c->x = c->hw;
		if (c->y < c->hh) c->y = c->hh;
		if (c->x > w - c->hw) c->x = w - c->hw;
		if (c->y > h - c->hh) c->y = h - c->hh;
	}
	textscale = floorf(14 * d / 16 + 0.5f);
	if (textscale < 1) textscale = 1;
}

// ---- input -----------------------------------------------------------------

static int hit(float x, float y)
{
	const control *p = &controls[C_DPAD];
	float dx = x - p->x, dy = y - p->y;
	if (mode_setting != 2 && dx * dx + dy * dy < p->hw * p->hw * 2.0f) return C_DPAD;
	for (int i = C_FIRE; i < NCONTROLS; i++)
	{
		if (mode_setting == 2 && i != C_MENU) continue;
		const control *c = &controls[i];
		float pad = c->hh * 0.25f;   // a little slack around each button
		dx = fabsf(x - c->x);
		dy = fabsf(y - c->y);
		if (c->corner >= c->hw)
		{
			float r = c->hw + pad;
			if (dx * dx + dy * dy < r * r) return i;
		}
		else if (dx < c->hw + pad && dy < c->hh + pad) return i;
	}
	return -1;
}

// eight directions from the d-pad's centre, nothing in the middle
static unsigned dpad_dir(float x, float y)
{
	const control *p = &controls[C_DPAD];
	float dx = x - p->x, dy = y - p->y;
	if (dx * dx + dy * dy < p->hw * p->hw * 0.06f) return 0;
	int sector = (int)floorf(atan2f(dy, dx) / (float)(M_PI / 4) + 0.5f) & 7;   // 0 = right, 2 = down
	static const unsigned dirs[8] = {
		SYS_MOVE_RIGHT, SYS_MOVE_RIGHT | SYS_MOVE_DOWN, SYS_MOVE_DOWN, SYS_MOVE_DOWN | SYS_MOVE_LEFT,
		SYS_MOVE_LEFT, SYS_MOVE_LEFT | SYS_MOVE_UP, SYS_MOVE_UP, SYS_MOVE_UP | SYS_MOVE_RIGHT };
	return dirs[sector];
}

void touch_event(int action, int pointer, float x, float y)
{
	if (!laid_out || pointer < 0 || pointer >= 10) return;
	switch (action)
	{
	case 0:   // ACTION_DOWN
	case 5:   // ACTION_POINTER_DOWN
		visible = 1;
		pointer_on[pointer] = hit(x, y);
		if (pointer_on[pointer] == C_MENU) menu_request = 1;
		pointer_dir[pointer] = pointer_on[pointer] == C_DPAD ? dpad_dir(x, y) : 0;
		aim_x[pointer] = aim_y[pointer] = 0;
		break;
	case 2:   // ACTION_MOVE
		if (pointer_on[pointer] == C_DPAD) pointer_dir[pointer] = dpad_dir(x, y);
		else if (pointer_on[pointer] == C_FIRE && settings.touch_fire == TOUCH_FIRE_STICK)
		{
			// the aim stick: it keeps hold of the finger however far it slides
			aim_x[pointer] = x - controls[C_FIRE].x;
			aim_y[pointer] = y - controls[C_FIRE].y;
		}
		else
		{
			// slide from one button to another
			int now = hit(x, y);
			if (now != C_DPAD && now != C_MENU && now != -1 && pointer_on[pointer] != C_MENU) pointer_on[pointer] = now;
		}
		break;
	case 1:   // ACTION_UP
	case 6:   // ACTION_POINTER_UP
		pointer_on[pointer] = -1;
		pointer_dir[pointer] = 0;
		aim_x[pointer] = aim_y[pointer] = 0;
		break;
	case 3:   // ACTION_CANCEL
		for (int i = 0; i < 10; i++) { pointer_on[i] = -1; pointer_dir[i] = 0; aim_x[i] = aim_y[i] = 0; }
		break;
	}
}

// The aim stick's push past a small dead zone, or 0 if it isn't pushed
static int aim_push(float *dx, float *dy)
{
	*dx = *dy = 0;
	if (settings.touch_fire != TOUCH_FIRE_STICK || !laid_out) return 0;
	float dead = controls[C_FIRE].hw * 0.3f;
	for (int i = 0; i < 10; i++)
		if (pointer_on[i] == C_FIRE && aim_x[i] * aim_x[i] + aim_y[i] * aim_y[i] > dead * dead)
		{
			*dx = aim_x[i];
			*dy = aim_y[i];
			return 1;
		}
	return 0;
}

void touch_aim_update(void)
{
	float dx, dy;
	aim_push(&dx, &dy);
	sys_touch_aim(dx, dy);
}

unsigned touch_buttons(void)
{
	unsigned b = 0;
	if (!laid_out) return 0;
	for (int i = 0; i < 10; i++)
	{
		if (pointer_on[i] == C_DPAD) b |= pointer_dir[i];
		else if (pointer_on[i] >= 0) b |= controls[pointer_on[i]].bit;
	}
	return b;
}

void touch_set_visible(int v)
{
	visible = v;
}

static int shown(int i)
{
	if (mode_setting == 2) return i == C_MENU;
	return mode_setting == 1 || visible;
}

void touch_snapshot(touch_view *out)
{
	out->visible = laid_out != 0;
	out->count = NCONTROLS;
	out->alpha = alpha_setting;
	out->textscale = textscale;
	unsigned held = touch_buttons();
	unsigned dirs = 0;
	for (int i = 0; i < 10; i++)
		if (pointer_on[i] == C_DPAD) dirs |= pointer_dir[i];
	for (int i = 0; i < NCONTROLS; i++)
	{
		const control *c = &controls[i];
		out->shape[i].x = c->x;
		out->shape[i].y = c->y;
		out->shape[i].hw = c->hw;
		out->shape[i].hh = c->hh;
		out->shape[i].corner = c->corner;
		out->shape[i].label = c->label;
		out->shape[i].show = shown(i);
		out->shape[i].pressed = i == C_DPAD ? dirs != 0 : (held & c->bit) != 0;
		out->shape[i].knob = i == C_DPAD || (i == C_FIRE && settings.touch_fire == TOUCH_FIRE_STICK);
		float kx = (dirs & SYS_MOVE_LEFT) ? -1.0f : (dirs & SYS_MOVE_RIGHT) ? 1.0f : 0.0f;
		float ky = (dirs & SYS_MOVE_UP) ? -1.0f : (dirs & SYS_MOVE_DOWN) ? 1.0f : 0.0f;
		if (kx != 0 && ky != 0) { kx *= 0.7071f; ky *= 0.7071f; }
		if (i == C_FIRE)
		{
			// the aim stick's knob follows the push, out to the edge
			float dx, dy;
			kx = ky = 0;
			if (aim_push(&dx, &dy))
			{
				float d = sqrtf(dx * dx + dy * dy);
				kx = dx / d;
				ky = dy / d;
			}
		}
		out->shape[i].knobx = c->x + kx * c->hw * 0.5f;
		out->shape[i].knoby = c->y + ky * c->hw * 0.5f;
		out->shape[i].knobr = c->hw * 0.42f;
	}
}

// ---- drawing ---------------------------------------------------------------

void touch_hud_avoid(const touch_view *v, int h)
{
	hud_navoid = 0;
	if (!v || !v->visible) return;
	for (int i = 0; i < v->count && hud_navoid < 4; i++)
	{
		const auto &s = v->shape[i];
		if (!s.show || s.y - s.hh > h * 0.3f) continue;   // the buttons along the top
		hud_avoid[hud_navoid++] = { s.x - s.hw, s.y - s.hh, s.x + s.hw, s.y + s.hh };
	}
}

void touch_draw(const touch_view *v, int w, int h)
{
	if (!v->visible) return;
	draw2d_begin(w, h);
	float a = v->alpha;
	for (int i = 0; i < v->count; i++)
	{
		const auto &s = v->shape[i];
		if (!s.show) continue;
		if (s.knob)
		{
			draw2d_box(s.x, s.y, s.hw, s.hh, s.corner, 1, 1, 1, 0.10f * a);
			draw2d_box(s.knobx, s.knoby, s.knobr, s.knobr, s.knobr, 1, 1, 1, (s.pressed ? 0.35f : 0.22f) * a);
		}
		else draw2d_box(s.x, s.y, s.hw, s.hh, s.corner, 1, 1, 1, (s.pressed ? 0.35f : 0.15f) * a);
	}
	for (int i = 0; i < v->count; i++)
		if (v->shape[i].show && v->shape[i].label[0])
			draw2d_text(v->shape[i].label, v->shape[i].x, v->shape[i].y, v->textscale, 0,
				1, 1, 1, fminf(0.6f * a, 1.0f));
	draw2d_end();
}
