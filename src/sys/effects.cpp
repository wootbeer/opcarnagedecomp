// effects.cpp -- see effects.h. Everything is in game pixels (320x200) and
// seconds, scaled to the screen when drawn. The game thread only queues its
// events; the shell thread does the rest.

#include "draw2d.h"
#include "effects.h"
#include "sys.h"
#include "settings.h"
#include "CARNAGE.H"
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

enum { P_GLOW, P_SPARK, P_SMOKE, P_RING, P_BLOOD, P_LIGHT, P_GIB, P_DEBRIS };
// P_LIGHT: for Lighting only, not drawn. P_GIB and P_DEBRIS leave blood or
// dirt where they land.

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

// Layers: scorch, blood and dirt waiting to be drawn into the kept layer
enum { D_SCORCH, D_BLOOD, D_DIRT };
struct decal { int kind; float x, y, size; };
static decal decals[64];
static int ndecals, room_changed;

static void add_decal(int kind, float x, float y, float size)
{
	if (!settings.fx_decals || ndecals >= 64) return;
	decals[ndecals++] = { kind, x, y, size };
}

// Hit flash: the sprites just hit
struct flash { float x, y, w, h, age; };
static flash flashes[16];
static int nflashes;

static float shake_amount, shake_x, shake_y;
static float quake;   // seconds of the mega bomb's long shake left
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

// A light for the Lighting setting (separate from the glows, which have their own switch)
static void light(float x, float y, float radius, float life, float r, float g, float b, float a)
{
	if (!settings.fx_lighting) return;
	particle *p = spawn(P_LIGHT, x, y, life);
	if (!p) return;
	p->size = radius;
	p->r = r; p->g = g; p->b = b; p->a = a;
}

// Blood thrown out, dir: the way the shot was going (0, 0: all ways)
static void spurt(float x, float y, float dx, float dy, int n, float speed)
{
	for (int i = 0; i < n; i++)
	{
		particle *p = spawn(P_BLOOD, x, y, frand(0.25f, 0.5f));
		if (!p) return;
		float angle = frand(0, 6.2832f), v = frand(speed * 0.3f, speed);
		p->vx = cosf(angle) * v * 0.5f + dx * v;
		p->vy = sinf(angle) * v * 0.5f + dy * v;
		p->size = frand(0.6f, 1.3f);
		p->r = frand(0.45f, 0.7f); p->g = 0; p->b = 0; p->a = 0.95f;
	}
}

// Chunks: flesh (gibs) or metal (debris), flying out and landing
static void chunks(int kind, float x, float y, int n, float speed)
{
	for (int i = 0; i < n; i++)
	{
		particle *p = spawn(kind, x + frand(-3, 3), y + frand(-3, 3), frand(0.35f, 0.7f));
		if (!p) return;
		float angle = frand(0, 6.2832f), v = frand(speed * 0.4f, speed);
		p->vx = cosf(angle) * v;
		p->vy = sinf(angle) * v;
		p->size = frand(0.9f, 1.8f);
		if (kind == P_GIB) { p->r = frand(0.4f, 0.6f); p->g = frand(0.02f, 0.12f); p->b = frand(0.02f, 0.1f); }
		else { float c = frand(0.3f, 0.6f); p->r = c; p->g = c; p->b = c * 1.1f; }
		p->a = 1;
	}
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
		{
			const float *d = dir8[e.value & 7];
			light(x + 1 + d[0] * 7, y + 1 + d[1] * 7, 22, 0.07f, 1, 0.8f, 0.45f, 0.8f);
		}
		break;
	case SYS_EV_HIT:
	{
		int flesh = (e.value & 255) == 25;   // enemies that blow up into blood
		// away from the player, the way the shot was going
		float dx = x - (sd[0][9] + sd[0][2] / 2.0f), dy = y - (sd[0][10] + sd[0][3] / 2.0f), d = sqrtf(dx * dx + dy * dy);
		if (d > 0.5f) { dx /= d; dy /= d; } else dx = dy = 0;
		if (settings.fx_sparks && !flesh)
		{
			glow(x, y, 3, 0.05f, 1, 0.9f, 0.6f, 0.8f);
			sparks(x, y, 5, 90, 0.25f);
		}
		if (settings.fx_gore)
		{
			if (flesh)
			{
				spurt(x, y, dx, dy, 9, 70);
				add_decal(D_BLOOD, x + dx * 5, y + dy * 5, 0.4f);
			}
			else
			{
				sparks(x, y, 8, 150, 0.3f);
				chunks(P_DEBRIS, x, y, 2, 50);
				glow(x, y, 4, 0.05f, 1, 0.95f, 0.75f, 0.7f);
			}
		}
		light(x, y, 10, 0.06f, 1, 0.85f, 0.55f, 0.6f);
		if (!flesh && rand() % 3 == 0) add_decal(D_DIRT, x, y, 4);
		break;
	}
	case SYS_EV_HITBOX:
		if (settings.fx_hitflash && nflashes < 16)
			flashes[nflashes++] = { x, y, (float)(e.value >> 8), (float)(e.value & 255), 0 };
		break;
	case SYS_EV_KILL:
	{
		int flesh = (e.value & 255) == 25, boss = (e.value & 255) == 99;
		float w = (float)(e.value >> 8 & 255), big = boss ? 3 : w > 30 ? 1.6f : 1;
		if (settings.fx_gore)
		{
			if (flesh)
			{
				spurt(x, y, 0, 0, (int)(28 * big), 110);
				chunks(P_GIB, x, y, (int)(7 * big), 80);
				add_decal(D_BLOOD, x, y, 1.6f * big);
				for (int i = 0; i < 3; i++) add_decal(D_BLOOD, x + frand(-12, 12), y + frand(-12, 12), 0.7f);
			}
			else
			{
				sparks(x, y, (int)(22 * big), 170, 0.5f);
				chunks(P_DEBRIS, x, y, (int)(9 * big), 90);
				glow(x, y, 10 * big, 0.12f, 1, 0.85f, 0.5f, 0.8f);
				smoke(x, y, (int)(4 * big), 14 * big);
			}
			shake(flesh ? 1.5f : 1.2f * big);
			rumble(0.35f * big, 120);
		}
		light(x, y, 30 * big, 0.3f, 1, flesh ? 0.5f : 0.7f, 0.35f, flesh ? 0.4f : 0.9f);
		break;
	}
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
		light(x, y, s * 2.4f, 0.45f, 1, 0.6f, 0.25f, 1.0f);
		add_decal(D_SCORCH, x, y, s);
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
		add_decal(D_BLOOD, x, y, 1);
		shake(1.5f);
		rumble(0.4f, 100);
		break;
	case SYS_EV_HURT:
		if (settings.fx_damage && !settings.reduce_flash) damage_flash = 1;
		shake(2);
		rumble(0.5f, 150);
		break;
	case SYS_EV_DEATH:
		add_decal(D_BLOOD, x, y, 2);
		if (settings.fx_damage && !settings.reduce_flash) damage_flash = 1;
		shake(5);
		rumble(1.0f, 400);
		break;
	case SYS_EV_ROOM:
		ndecals = 0;
		room_changed = 1;
		break;
	case SYS_EV_BOMB:
		if (settings.fx_explosions)
		{
			ring(x, y, 10, 140, 0.6f, 0.7f);
			glow(x, y, 40, 0.2f, 1, 0.8f, 0.5f, 0.6f);
		}
		light(x, y, 120, 0.6f, 1, 0.75f, 0.45f, 1.0f);
		add_decal(D_SCORCH, x, y, 28);
		shake(3.6f);
		rumble(0.72f, 300);
		break;
	case SYS_EV_NUKE:
		// the mega bomb: the game whites out the screen; this is the blast
		// behind it, from the player across the whole room
		if (settings.fx_explosions)
		{
			ring(x, y, 10, 420, 0.9f, 0.9f);
			ring(x, y, 5, 300, 1.3f, 0.6f);
			ring(x, y, 0, 200, 1.8f, 0.4f);
			glow(x, y, 120, 0.7f, 1, 0.9f, 0.7f, 0.9f);
			glow(x, y, 60, 1.2f, 1, 0.55f, 0.2f, 0.8f);
			smoke(x, y, 24, 50);
			for (int i = 0; i < 14; i++) smoke(frand(20, 300), frand(20, 175), 2, frand(15, 30));
			if (settings.fx_sparks) sparks(x, y, 60, 220, 1.0f);
		}
		light(x, y, 420, 1.1f, 1, 0.85f, 0.6f, 1.0f);
		add_decal(D_SCORCH, x, y, 45);
		shake(6);
		if (settings.fx_shake && !settings.reduce_motion) quake = 1.4f;
		rumble(1.0f, 1000);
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
		if (p->age >= p->life)
		{
			// gibs and debris leave a mark where they land
			if (p->kind == P_GIB) add_decal(D_BLOOD, p->x, p->y, 0.35f);
			else if (p->kind == P_DEBRIS) add_decal(D_DIRT, p->x, p->y, 2);
			continue;
		}
		p->x += p->vx * dt;
		p->y += p->vy * dt;
		if (p->kind == P_SPARK || p->kind == P_BLOOD || p->kind == P_GIB || p->kind == P_DEBRIS)
		{
			float drag = expf(-dt * (p->kind == P_GIB || p->kind == P_DEBRIS ? 5 : 6));
			p->vx *= drag;
			p->vy *= drag;
		}
		parts[n++] = *p;
	}
	nparts = n;
	n = 0;
	for (int i = 0; i < nflashes; i++)
	{
		flashes[i].age += dt;
		if (flashes[i].age < 0.08f) flashes[n++] = flashes[i];
	}
	nflashes = n;

	shake_amount *= expf(-dt * 8);
	if (quake > 0)
	{
		// a long rumbling shake that dies away
		quake -= dt;
		float q = quake > 0 ? 5.0f * quake / 1.4f : 0;
		if (shake_amount < q) shake_amount = q;
	}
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
			case P_GIB:
			case P_DEBRIS:   // solid until they land
				if (pass == 0) draw2d_dot(px, py, r, 0, p->r, p->g, p->b, p->a);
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

// ---- Layers ----------------------------------------------------------------

int effects_room_changed(void)
{
	int r = room_changed;
	room_changed = 0;
	return r;
}

static void scorch(float x, float y, float s)
{
	// soft and patchy, so a few on the same spot build up instead of making a hole
	draw2d_dot(x, y, s * 0.6f, 1, 0.08f, 0.06f, 0.04f, 0.32f);
	for (int i = 0; i < 4; i++)
		draw2d_dot(x + frand(-s, s) * 0.35f, y + frand(-s, s) * 0.35f, s * frand(0.15f, 0.3f), 1, 0.07f, 0.05f, 0.03f, 0.2f);
	// dirt and bits thrown out
	for (int i = 0; i < (int)(s / 2.5f); i++)
	{
		float a = frand(0, 6.2832f), d = frand(s * 0.3f, s * 1.2f);
		draw2d_dot(x + cosf(a) * d, y + sinf(a) * d, frand(0.5f, 1.0f), 0, 0.13f, 0.11f, 0.09f, 0.65f);
	}
}

static void blood(float x, float y, float big)
{
	draw2d_dot(x, y, 2.5f * big, 0, 0.30f, 0.02f, 0.02f, 0.7f);
	draw2d_dot(x, y, 4.5f * big, 1, 0.28f, 0.01f, 0.01f, 0.5f);
	for (int i = 0; i < (int)(10 * big); i++)
	{
		float a = frand(0, 6.2832f), d = frand(2, 12 * big);
		draw2d_dot(x + cosf(a) * d, y + sinf(a) * d, frand(0.5f, 1.3f), 0, frand(0.3f, 0.45f), 0.02f, 0.02f, 0.8f);
	}
	// a couple of streaks
	for (int k = 0; k < 2; k++)
	{
		float a = frand(0, 6.2832f), len = frand(5, 10 * big);
		for (float d = 2; d < len; d += 0.8f)
			draw2d_dot(x + cosf(a) * d, y + sinf(a) * d, 0.7f * (1 - d / len) + 0.3f, 0, 0.33f, 0.02f, 0.02f, 0.7f);
	}
}

static void dirt(float x, float y)
{
	for (int i = 0; i < 3; i++)
		draw2d_dot(x + frand(-4, 4), y + frand(-4, 4), frand(0.5f, 0.8f), 0, 0.15f, 0.13f, 0.1f, 0.5f);
}

void effects_draw_decals(void)
{
	for (int i = 0; i < ndecals; i++)
	{
		const decal *d = &decals[i];
		if (d->kind == D_SCORCH) scorch(d->x, d->y, d->size);
		else if (d->kind == D_BLOOD) blood(d->x, d->y, d->size);
		else dirt(d->x, d->y);
	}
	ndecals = 0;
}

// The colour a shot's light takes: the shot's own colour on screen
static void shot_colour(int x, int y, float *r, float *g, float *b)
{
	*r = 1; *g = 0.8f; *b = 0.5f;
	if (x < 0 || x >= 320 || y < 0 || y >= 192) return;
	int c = sys_vram[y * 320 + x];
	float cr = sys_dac[c * 3] & 63, cg = sys_dac[c * 3 + 1] & 63, cb = sys_dac[c * 3 + 2] & 63;
	float hi = cr > cg ? (cr > cb ? cr : cb) : (cg > cb ? cg : cb);
	if (hi < 8) return;
	*r = cr / hi; *g = cg / hi; *b = cb / hi;
}

void effects_draw_lights(void)
{
	float k = settings.reduce_flash ? 0.5f : 1;
	for (int i = 0; i < nparts; i++)
	{
		const particle *p = &parts[i];
		if (p->kind != P_LIGHT) continue;
		float t = p->age / p->life, fade = (1 - t) * (1 - t);
		draw2d_dot(p->x, p->y, p->size, 1, p->r, p->g, p->b, p->a * fade * k);
	}
	// the player's shots in flight
	int n = nofpshot;
	if (n > 20) n = 20;
	for (int i = 0; i < n; i++)
	{
		int type = pshot[i][1], w = pshot[i][2], h = pshot[i][3];
		if (type == 6 || w <= 0 || w > 64) continue;   // bombs don't glow
		int cx = pshot[i][9] + w / 2, cy = pshot[i][10] + h / 2;
		float r, g, b;
		shot_colour(cx, cy, &r, &g, &b);
		float radius = 10 + w * 0.8f;
		draw2d_dot((float)cx, (float)cy, radius, 1, r, g, b, 0.55f * k);
	}
	// Dark: a little light around the player so the way ahead shows
	if (settings.fx_lighting == LIGHT_DARK && sd[0][2] > 0)
		draw2d_dot(sd[0][9] + sd[0][2] / 2.0f, sd[0][10] + sd[0][3] / 2.0f, 45, 1, 1, 0.95f, 0.85f, 0.18f);
}

// The hit flash, into the alpha of the light layer: how white the sprites
// there turn
void effects_draw_flashes(void)
{
	for (int i = 0; i < nflashes; i++)
	{
		const flash *f = &flashes[i];
		float a = 1 - f->age / 0.08f;
		draw2d_box(f->x + f->w / 2, f->y + f->h / 2, f->w / 2, f->h / 2, 0, 1, 1, 1, a);
	}
}
