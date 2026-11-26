// effects.cpp -- see effects.h. Everything is in game pixels (320x200) and
// seconds, scaled to the screen when drawn. The game thread only queues its
// events; the shell thread does the rest.

#include "draw2d.h"
#include "effects.h"
#include "sys.h"
#include "settings.h"
#include <atomic>
#include <math.h>
#include <stdlib.h>

// ---- events from the game thread (single producer, single consumer) ----

struct event { int type, x, y, value; };
static event events[256];
static std::atomic<unsigned> ev_head(0), ev_tail(0);

void sys_event(int type, int x, int y, int value)
{
	sound_event(type, x, value);   // stereo and Heavy impacts
	unsigned h = ev_head.load(std::memory_order_relaxed);
	if (h - ev_tail.load(std::memory_order_acquire) >= 256) return;   // full: drop it
	events[h & 255] = { type, x, y, value };
	ev_head.store(h + 1, std::memory_order_release);
}

// ---- particles ----

enum { P_GLOW, P_SPARK, P_SMOKE, P_RING, P_BLOOD };

struct particle
{
	int kind;
	float x, y, vx, vy;
	float age, life;
	float size, grow;        // radius, and how much it grows over its life
	float r, g, b, a;
};

#define MAXPARTS 768
static particle parts[MAXPARTS];
static int nparts;

static float shake_amount, shake_x, shake_y;
static float damage_flash;
static float rumble_strength;
static int rumble_ms;

static float frand(float lo, float hi)
{
	return lo + (hi - lo) * (rand() / (float)RAND_MAX);
}

static particle *spawn(int kind, float x, float y, float life)
{
	if (nparts >= MAXPARTS) return NULL;
	particle *p = &parts[nparts++];
	p->kind = kind;
	p->x = x; p->y = y;
	p->vx = p->vy = 0;
	p->age = 0; p->life = life;
	p->size = 1; p->grow = 0;
	p->r = p->g = p->b = p->a = 1;
	return p;
}

static void glow(float x, float y, float radius, float life, float r, float g, float b, float a)
{
	if (settings.reduce_flash) a *= 0.4f;
	particle *p = spawn(P_GLOW, x, y, life);
	if (!p) return;
	p->size = radius;
	p->r = r; p->g = g; p->b = b; p->a = a;
}

static void sparks(float x, float y, int n, float speed, float life)
{
	for (int i = 0; i < n; i++)
	{
		particle *p = spawn(P_SPARK, x, y, frand(life * 0.6f, life));
		if (!p) return;
		float angle = frand(0, 6.2832f), v = frand(speed * 0.4f, speed);
		p->vx = cosf(angle) * v;
		p->vy = sinf(angle) * v;
		p->size = frand(0.6f, 1.0f);
		p->r = 1; p->g = frand(0.6f, 0.9f); p->b = 0.3f; p->a = 1;
	}
}

static void ring(float x, float y, float from, float to, float life, float a)
{
	if (settings.reduce_motion) return;   // no shockwaves
	particle *p = spawn(P_RING, x, y, life);
	if (!p) return;
	p->size = from;
	p->grow = to - from;
	p->r = 1; p->g = 0.85f; p->b = 0.6f; p->a = a;
}

static void smoke(float x, float y, int n, float size)
{
	for (int i = 0; i < n; i++)
	{
		particle *p = spawn(P_SMOKE, x + frand(-size, size) * 0.4f, y + frand(-size, size) * 0.4f, frand(0.8f, 1.4f));
		if (!p) return;
		p->vx = frand(-6, 6);
		p->vy = frand(-10, -3);   // drifts up the screen
		if (settings.reduce_motion) p->vx = p->vy = 0;
		p->size = size * frand(0.25f, 0.4f);
		p->grow = size * 0.4f;
		float c = frand(0.25f, 0.4f);
		p->r = p->g = p->b = c;
		p->a = 0.35f;
	}
}

static void shake(float amount)
{
	if (!settings.fx_shake || settings.reduce_motion) return;
	shake_amount += amount;
	if (shake_amount > 6) shake_amount = 6;
}

static void rumble(float strength, int ms)
{
	if (!settings.rumble) return;
	if (strength > rumble_strength) rumble_strength = strength;
	if (ms > rumble_ms) rumble_ms = ms;
}

// the direction each shootrotation fires in
static const float dir8[8][2] = { { 0, -1 }, { 0.71f, -0.71f }, { 1, 0 }, { 0.71f, 0.71f },
	{ 0, 1 }, { -0.71f, 0.71f }, { -1, 0 }, { -0.71f, -0.71f } };

static void handle(const event &e)
{
	float x = (float)e.x, y = (float)e.y;
	switch (e.type)
	{
	case SYS_EV_FIRE:
		if (settings.fx_muzzle)
		{
			const float *d = dir8[e.value & 7];
			// shots start partway along the gun; the barrel ends about 6 pixels on
			glow(x + 1 + d[0] * 7, y + 1 + d[1] * 7, 5, 0.06f, 1, 0.85f, 0.45f, 0.9f);
		}
		break;
	case SYS_EV_HIT:
		if (settings.fx_sparks)
		{
			glow(x, y, 3, 0.05f, 1, 0.9f, 0.6f, 0.8f);
			sparks(x, y, 5, 90, 0.25f);
		}
		break;
	case SYS_EV_EXPLODE:
	{
		float s = (float)e.value;
		if (settings.fx_explosions)
		{
			glow(x, y, s * 0.9f, 0.15f, 1, 0.7f, 0.35f, 0.7f);
			ring(x, y, s * 0.3f, s * 1.6f, 0.35f, 0.6f);
			smoke(x, y, (int)(s / 4), s);
			if (settings.fx_sparks) sparks(x, y, (int)(s / 2), 120, 0.4f);
		}
		shake(s / 32 * 2.5f);
		rumble(s / 32 * 0.6f, 120);
		break;
	}
	case SYS_EV_BLOOD:
		if (settings.fx_explosions)
			for (int i = 0; i < 10; i++)
			{
				particle *p = spawn(P_BLOOD, x, y, frand(0.3f, 0.6f));
				if (!p) break;
				float angle = frand(0, 6.2832f), v = frand(20, 70);
				p->vx = cosf(angle) * v;
				p->vy = sinf(angle) * v;
				p->size = frand(0.8f, 1.6f);
				p->r = frand(0.45f, 0.65f); p->g = 0; p->b = 0; p->a = 0.9f;
			}
		shake(1.5f);
		rumble(0.4f, 100);
		break;
	case SYS_EV_HURT:
		if (settings.fx_damage && !settings.reduce_flash) damage_flash = 1;
		shake(2);
		rumble(0.5f, 150);
		break;
	case SYS_EV_DEATH:
		if (settings.fx_damage && !settings.reduce_flash) damage_flash = 1;
		shake(5);
		rumble(1.0f, 400);
		break;
	case SYS_EV_BOMB:
		if (settings.fx_explosions)
		{
			ring(x, y, 10, 140, 0.6f, 0.7f);
			glow(x, y, 40, 0.2f, 1, 0.8f, 0.5f, 0.6f);
		}
		shake(4);
		rumble(0.8f, 300);
		break;
	}
}

void effects_update(float dt)
{
	unsigned t = ev_tail.load(std::memory_order_relaxed);
	unsigned h = ev_head.load(std::memory_order_acquire);
	for (; t != h; t++)
	{
		event e = events[t & 255];
		if (!sys_hold) handle(e);
	}
	ev_tail.store(t, std::memory_order_release);
	if (sys_hold) dt = 0;   // frozen with the game
	if (dt > 0.1f) dt = 0.1f;

	int n = 0;
	for (int i = 0; i < nparts; i++)
	{
		particle *p = &parts[i];
		p->age += dt;
		if (p->age >= p->life) continue;
		p->x += p->vx * dt;
		p->y += p->vy * dt;
		if (p->kind == P_SPARK || p->kind == P_BLOOD)
		{
			float drag = expf(-dt * 6);
			p->vx *= drag;
			p->vy *= drag;
		}
		parts[n++] = *p;
	}
	nparts = n;

	shake_amount *= expf(-dt * 8);
	if (shake_amount < 0.05f) shake_amount = 0;
	if (dt > 0)
	{
		float angle = frand(0, 6.2832f);
		shake_x = cosf(angle) * shake_amount;
		shake_y = sinf(angle) * shake_amount;
	}
	damage_flash -= dt / 0.35f;
	if (damage_flash < 0) damage_flash = 0;

	// a level change or a menu leaves nothing behind
	if (sys_videomode != 0x13) { nparts = 0; shake_amount = 0; damage_flash = 0; }
}

void effects_shake(float *dx, float *dy)
{
	*dx = settings.fx_shake ? shake_x : 0;
	*dy = settings.fx_shake ? shake_y : 0;
}

float effects_rumble(int *ms)
{
	float s = rumble_strength;
	*ms = rumble_ms;
	rumble_strength = 0;
	rumble_ms = 0;
	return s;
}

void effects_draw(int x, int y, int vw, int vh, int w, int h)
{
	if (!nparts && damage_flash <= 0) return;
	float sx = vw / 320.0f, sy = vh / 200.0f, sr = (sx + sy) / 2;
	float ox = x + shake_x * sx * (settings.fx_shake != 0), oy = y + shake_y * sy * (settings.fx_shake != 0);
	draw2d_begin(w, h);
	// smoke first, painted over the picture; then light on top
	for (int pass = 0; pass < 2; pass++)
	{
		draw2d_additive(pass == 1);
		for (int i = 0; i < nparts; i++)
		{
			const particle *p = &parts[i];
			float t = p->age / p->life, fade = 1 - t;
			float px = ox + p->x * sx, py = oy + p->y * sy, r = (p->size + p->grow * t) * sr;
			switch (p->kind)
			{
			case P_SMOKE:
				if (pass == 0) draw2d_dot(px, py, r, 1, p->r, p->g, p->b, p->a * fade * 1.6f);
				break;
			case P_BLOOD:
				if (pass == 0) draw2d_dot(px, py, r, 0, p->r, p->g, p->b, p->a * fade);
				break;
			case P_GLOW:
				if (pass == 1)
				{
					draw2d_dot(px, py, r * 1.5f, 1, p->r, p->g, p->b, p->a * fade);
					draw2d_dot(px, py, r * 0.6f, 1, 1, 1, 0.9f, p->a * fade);
				}
				break;
			case P_SPARK:
				if (pass == 1) draw2d_dot(px, py, r, 0, p->r, p->g, p->b, p->a * fade);
				break;
			case P_RING:
				if (pass == 1) draw2d_ring(px, py, r, 1.5f * sr, p->r, p->g, p->b, p->a * fade);
				break;
			}
		}
	}
	draw2d_additive(0);
	if (damage_flash > 0)
	{
		// red at the edges of the picture
		float hw = vw / 2.0f, hh = vh / 2.0f, edge = 12 * sr, a = 0.45f * damage_flash;
		draw2d_box(x + hw, y + edge / 2, hw, edge / 2, 0, 0.9f, 0, 0, a);
		draw2d_box(x + hw, y + vh - edge / 2, hw, edge / 2, 0, 0.9f, 0, 0, a);
		draw2d_box(x + edge / 2, y + hh, edge / 2, hh, 0, 0.9f, 0, 0, a);
		draw2d_box(x + vw - edge / 2, y + hh, edge / 2, hh, 0, 0.9f, 0, 0, a);
		draw2d_box(x + hw, y + hh, hw, hh, 0, 0.9f, 0, 0, a * 0.25f);
	}
	draw2d_end();
}
