// hud.cpp -- the Minimal HUD (like gotandroid's): health, weapon and ammo,
// lives and bombs and the power-up stacked small in the top left, the score
// small in the top right, with the status line and the game's own corner
// counters hidden (statusline's PORT hooks). Drawn from the game's own HUD
// sprites, in its palette, with drop shadows like the game's.

#include "draw2d.h"
#include "effects.h"
#include "hud.h"
#include "sys.h"
#include "settings.h"
#include "CARNAGE.H"
#include <stdio.h>

int sys_hud_minimal(void)
{
	return settings.hud == HUD_MINIMAL;
}

static float hs;   // screen pixels per HUD pixel

hud_rect hud_avoid[4];
int hud_navoid;

// the button the box x0, y0 - x1, y1 is under, or NULL
static const hud_rect *under(float x0, float y0, float x1, float y1)
{
	for (int i = 0; i < hud_navoid; i++)
	{
		const hud_rect *r = &hud_avoid[i];
		if (x0 < r->x1 && x1 > r->x0 && y0 < r->y1 && y1 > r->y0) return r;
	}
	return 0;
}

// A game sprite (width at [0], height at [2], pixels from [4], 0 clear) at
// x, y in screen pixels; its shadow first, a HUD pixel down and right
static void sprite(const char *buf, float x, float y)
{
	int w = (unsigned char)buf[0], h = (unsigned char)buf[2];
	const unsigned char *px = (const unsigned char *)buf + 4;
	for (int pass = 0; pass < 2; pass++)
		for (int j = 0; j < h; j++)
			for (int i = 0; i < w; i++)
			{
				int c = px[j * w + i];
				if (!c) continue;
				float sx = x + i * hs, sy = y + j * hs;
				if (pass == 0) draw2d_rect(sx + hs, sy + hs, sx + 2 * hs, sy + 2 * hs, 0, 0, 0, 0.7f);
				else draw2d_rect(sx, sy, sx + hs, sy + hs, (sys_dac[c * 3] & 63) / 63.0f,
					(sys_dac[c * 3 + 1] & 63) / 63.0f, (sys_dac[c * 3 + 2] & 63) / 63.0f, 1);
			}
}

// A number in the game's 8x8 digits, left edge at x (right edge if right)
static void number(unsigned long n, int digits, float x, float y, int right)
{
	char text[16];
	if (digits > 0) snprintf(text, sizeof text, "%0*lu", digits, n);
	else snprintf(text, sizeof text, "%lu", n);
	int len = 0;
	while (text[len]) len++;
	if (right) x -= len * 8 * hs;
	for (int i = 0; i < len; i++) sprite(digits88[text[i] - '0'], x + i * 8 * hs, y);
}

void hud_draw_minimal(int x, int y, int vw, int vh, int w, int h)
{
	// small, but readable on a phone: about two thirds of a game pixel
	hs = (float)(int)(vh / 290.0f);
	if (hs < 1) hs = 1;
	float m = 4 * hs, left = x + m, top = (y > 0 ? y : 0) + m, score_top = top;
	// clear of the touch buttons: down below them on the left, the score in from them on the right
	for (int i = 0; i < 4; i++)
		if (const hud_rect *r = under(left, top, left + 108 * hs, top + 50 * hs)) top = r->y1 + m;
	unsigned long points = (unsigned long)morescore * 10000 + score;
	int digits = 1;
	for (unsigned long p = points; p >= 10; p /= 10) digits++;
	float score_right = x + vw - m;
	for (int i = 0; i < 4; i++)
		if (const hud_rect *r = under(score_right - digits * 8 * hs, score_top, score_right, score_top + 9 * hs)) score_right = r->x0 - m;
	unsigned f = sys_frames_shown;
	draw2d_begin(w, h);

	// health: the heart and the bar, as on the status line
	sprite(var88[0], left, top);
	if (health > 0)
	{
		sprite(var88[1], left + 10 * hs, top);
		const char *bar = var88[((f >> 1) & 3) + 2];
		for (int i = 0; i < health && i < 10; i++) sprite(bar, left + (18 + i * 8) * hs, top);
		sprite(var88[6], left + (18 + health * 8) * hs, top);
	}
	float row = top + 11 * hs;

	// the weapon and its ammo
	if (playerfiringconfig >= 1 && playerfiringconfig <= 3)
	{
		sprite(weapons[playerfiringconfig - 1], left, row);
		number((unsigned)(ammo[playerfiringconfig] >> 4) % 100, 2, left + 52 * hs, row, 0);
	}
	row += 11 * hs;

	// lives and bombs, their little animations as in the corner
	const char *anim = spritebuffer + extraanimoffset;
	sprite(anim + ((f % 20) >> 2) * 148 + 1148, left, row);
	number(lives > 9 ? 9 : lives < 0 ? 0 : lives, 1, left + 14 * hs, row + 2 * hs, 0);
	sprite(anim + ((f % 24) >> 2) * 148 + 5952, left + 28 * hs, row);
	number(bombs > 9 ? 9 : bombs < 0 ? 0 : bombs, 1, left + 42 * hs, row + 2 * hs, 0);
	row += 15 * hs;

	// the power-up, flashing when it's about to run out
	if (powerup >= 1 && powerup <= 4 && (((f / 6) & 1) || powerupcounter > 50))
		sprite(powers[powerup - 1], left, row);

	// the score, without the leading zeros
	number(points, 0, score_right, score_top, 1);

	// Electric crackle along the bar: the status line's, moved here (its x 100
	// and row 192 are the heart's top left)
	draw2d_additive(1);
	effects_draw_crackle(left - 100 * hs, top - 192 * hs, hs, hs, 0, 1);
	draw2d_additive(0);
	draw2d_end();
}
