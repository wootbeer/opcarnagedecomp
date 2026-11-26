// effects.cpp -- see effects.h. Everything is in game pixels (320x200) and
// seconds, scaled to the screen when drawn. The game thread only queues its
// events; the shell thread does the rest.

#include "draw2d.h"
#include "effects.h"
#include "sys.h"
#include "settings.h"
#include "CARNAGE.H"
#include "plat.h"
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
	// Carnage: a hit stop, the game holding still for a moment on big kills
	if (settings.fx_intensity == INTENSITY_CARNAGE && !settings.reduce_motion)
	{
		int how = value & 255, points = value >> 16;
		if (type == SYS_EV_KILL && how == 99) sys_hitstop_ms = 140;
		else if (type == SYS_EV_KILL && points >= 150 && sys_hitstop_ms < 60) sys_hitstop_ms = 45 + (points > 300 ? 25 : 0);
		else if (type == SYS_EV_NUKE) sys_hitstop_ms = 110;
	}
	unsigned h = ev_head.load(std::memory_order_relaxed);
	if (h - ev_tail.load(std::memory_order_acquire) >= 256) return;   // full: drop it
	events[h & 255] = { type, x, y, value };
	ev_head.store(h + 1, std::memory_order_release);
}

// ---- particles ----

enum { P_GLOW, P_SPARK, P_SMOKE, P_RING, P_BLOOD, P_LIGHT, P_GIB, P_DEBRIS, P_MIST, P_EMBER,
	P_BUBBLE, P_TWINKLE, P_CASING };
// P_CASING: a spent shell flying out of the cannon, tumbling, landing as a decal
// P_BUBBLE: a lava bubble growing and popping into embers; P_TWINKLE: a
// little four-pointed sparkle
// Blood, gibs, debris, sparks, mist and embers are drawn as the game's own
// pixels. P_MIST: a faint fine spray (blood, dust); P_EMBER: faint glowing
// specks.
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
enum { D_SCORCH, D_BLOOD, D_DIRT, D_SCRAP, D_TREAD, D_STEP, D_HOLE, D_BURN, D_CASING, D_CRATER };
// D_HOLE: a bullet hole in a wall. D_BURN: a scorch on a wall, dx how dark.
// D_CASING: a spent shell on the floor.
// D_SCRAP: a bit of metal, size in pixels. D_TREAD: a tank's tracks, size its
// width, (dx, dy) the way it's going. D_STEP: a walker's footprint.
struct decal { int kind; float x, y, size, dx, dy; };
static decal decals[160];
static int ndecals, room_changed;

static void add_decal(int kind, float x, float y, float size, float dx = 0, float dy = 0)
{
	if (ndecals >= 160) return;
	if (kind == D_HOLE || kind == D_BURN) { if (!settings.fx_wallmarks) return; }
	else if (kind == D_CASING) { if (!settings.fx_casings) return; }
	else if (!settings.fx_decals && kind != D_TREAD && kind != D_STEP) return;
	decals[ndecals++] = { kind, x, y, size, dx, dy };
}

// Score popups: points floating up where an enemy died (bosses big and flashing gold)
struct popup { float x, y, age; int points; };
static popup popups[16];
static int npopups;

static float shake_amount, shake_x, shake_y;
static double clock_s;   // effects time: stops with the game
static float ambient_quiet;   // seconds before sparkles and bubbles start in a new room

double effects_clock(void)
{
	return clock_s;
}
static float quake;   // seconds of the mega bomb's long shake left
static float recoil_x, recoil_y;   // Carnage: the picture kicks back from each shot
static float damage_flash;
static float rumble_strength;
static int rumble_ms;

// Intensity Carnage: more particles, longer smoke, harder shake and rumble
static int more(int n)
{
	return settings.fx_intensity == INTENSITY_CARNAGE ? (n * 9 + 4) / 5 : n;
}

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
	n = more(n);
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

// delay: seconds before it starts
static void ring(float x, float y, float from, float to, float life, float a, float delay = 0)
{
	if (settings.reduce_motion) return;   // no shockwaves
	particle *p = spawn(P_RING, x, y, life);
	if (!p) return;
	p->age = -delay;
	p->size = from;
	p->grow = to - from;
	p->r = 1; p->g = 0.85f; p->b = 0.6f; p->a = a;
}

// A light for the Lighting setting (separate from the glows, which have their own switch)
static void light(float x, float y, float radius, float life, float r, float g, float b, float a)
{
	if (!settings.fx_lighting && !settings.fx_dynshadows) return;
	particle *p = spawn(P_LIGHT, x, y, life);
	if (!p) return;
	p->size = radius;
	p->r = r; p->g = g; p->b = b; p->a = a;
}

// Blood thrown out, dir: the way the shot was going (0, 0: all ways)
static void spurt(float x, float y, float dx, float dy, int n, float speed)
{
	n = more(n);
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

// Chunks: flesh (gibs) or metal (debris), flying out and landing.
// bigger: added to their size in pixels (big machines throw big bits)
static void chunks(int kind, float x, float y, int n, float speed, float bigger = 0)
{
	n = more(n);
	for (int i = 0; i < n; i++)
	{
		particle *p = spawn(kind, x + frand(-3, 3), y + frand(-3, 3), frand(0.35f, 0.7f));
		if (!p) return;
		float angle = frand(0, 6.2832f), v = frand(speed * 0.4f, speed);
		p->vx = cosf(angle) * v;
		p->vy = sinf(angle) * v;
		p->size = frand(0.9f, 1.8f) + frand(0, bigger);
		if (kind == P_GIB) { p->r = frand(0.4f, 0.6f); p->g = frand(0.02f, 0.12f); p->b = frand(0.02f, 0.1f); }
		else { float c = frand(0.25f, 0.45f); p->r = c; p->g = c; p->b = c * 1.1f; }
		p->a = 1;
	}
}

// A fine spray: many faint single pixels drifting out and settling.
// kind P_MIST (blood, dust) or P_EMBER (glowing)
static void mist(int kind, float x, float y, int n, float speed, float r, float g, float b)
{
	n = more(n);
	for (int i = 0; i < n; i++)
	{
		particle *p = spawn(kind, x + frand(-2, 2), y + frand(-2, 2), frand(0.35f, 0.9f));
		if (!p) return;
		float angle = frand(0, 6.2832f), v = frand(speed * 0.1f, speed);
		p->vx = cosf(angle) * v;
		p->vy = sinf(angle) * v - (kind == P_EMBER ? 8 : 0);   // embers rise a little
		float k = frand(0.8f, 1.1f);
		p->r = r * k; p->g = g * k; p->b = b * k;
		p->a = kind == P_EMBER ? frand(0.4f, 0.8f) : frand(0.25f, 0.45f);
	}
}

static void smoke(float x, float y, int n, float size)
{
	n = more(n);
	for (int i = 0; i < n; i++)
	{
		float life = frand(0.8f, 1.4f) * (settings.fx_intensity == INTENSITY_CARNAGE ? 1.6f : 1);
		particle *p = spawn(P_SMOKE, x + frand(-size, size) * 0.4f, y + frand(-size, size) * 0.4f, life);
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
	int carnage = settings.fx_intensity == INTENSITY_CARNAGE;
	shake_amount += amount * (carnage ? 1.4f : 1);
	if (shake_amount > (carnage ? 8 : 6)) shake_amount = carnage ? 8.0f : 6.0f;
}

static void rumble(float strength, int ms)
{
	if (!settings.rumble) return;
	if (settings.fx_intensity == INTENSITY_CARNAGE) { strength *= 1.3f; if (strength > 1) strength = 1; ms = ms * 4 / 3; }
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
		if (settings.fx_intensity == INTENSITY_CARNAGE && settings.fx_shake && !settings.reduce_motion)
		{
			const float *d = dir8[e.value & 7];
			recoil_x = -d[0] * 1.2f;
			recoil_y = -d[1] * 1.2f;
		}
		if (settings.fx_muzzle)
		{
			const float *d = dir8[e.value & 7];
			// shots start partway along the gun; the barrel ends about 6 pixels on
			glow(x + 1 + d[0] * 7, y + 1 + d[1] * 7, 4.5f, 0.06f, 1, 0.8f, 0.42f, 0.7f);
		}
		{
			const float *d = dir8[e.value & 7];
			light(x + 1 + d[0] * 7, y + 1 + d[1] * 7, 20, 0.07f, 1, 0.78f, 0.42f, 0.6f);
		}
		if (settings.fx_casings && playerfiringconfig < 2)
		{
			// out of the right side of the gun, a little back, in a short hop
			const float *d = dir8[e.value & 7];
			particle *p = spawn(P_CASING, x + 1 - d[0] * 2, y + 1 - d[1] * 2, frand(0.32f, 0.45f));
			if (p)
			{
				float v = frand(30, 75), back = frand(0, 0.6f);
				p->vx = (-d[1] - d[0] * back) * v + frand(-12, 12);
				p->vy = (d[0] - d[1] * back) * v + frand(-12, 12);
				p->grow = frand(2.5f, 4);   // how high it hops
				p->size = (float)(rand() % 4);   // which way it starts turned
			}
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
				spurt(x, y, dx, dy, 7, 70);
				spurt(x, y, 0, 0, 6, 60);   // and some every way
				mist(P_MIST, x + dx * 2, y + dy * 2, 18, 50, 0.55f, 0.02f, 0.02f);
				if (rand() % 2) add_decal(D_BLOOD, x + frand(-8, 8), y + frand(-8, 8), 0.3f);
				add_decal(D_BLOOD, x + dx * 5, y + dy * 5, 0.4f);
			}
			else
			{
				sparks(x, y, 7, 150, 0.3f);
				chunks(P_DEBRIS, x, y, 3, 55);
				mist(P_EMBER, x, y, 6, 70, 1, 0.65f, 0.25f);
				mist(P_MIST, x, y, 6, 35, 0.45f, 0.43f, 0.4f);
				glow(x, y, 4, 0.05f, 1, 0.95f, 0.75f, 0.7f);
			}
		}
		light(x, y, 10, 0.06f, 1, 0.85f, 0.55f, 0.6f);
		if (!flesh && rand() % 3 == 0) add_decal(D_DIRT, x, y, 4);
		break;
	}
	case SYS_EV_WALLHIT:
	{
		int type = e.value;
		if (type == 1)   // the cannon: a hole and a puff of grit
		{
			add_decal(D_HOLE, x + frand(-1, 1), y + frand(-1, 1), 1);
			if (settings.fx_wallmarks)
			{
				mist(P_MIST, x, y, 3, 30, 0.5f, 0.47f, 0.42f);
				if (settings.fx_sparks && rand() % 2) sparks(x, y, 1, 70, 0.15f);
			}
		}
		else if (type == 3 || type == 7)   // flames: a scorch that builds up
		{
			if (rand() % 2) add_decal(D_BURN, x + frand(-2, 2), y + frand(-2, 2), type == 7 ? 12 : 9, 1);
		}
		else if (type == 2 || type == 5)   // plasma: a lighter scorch
			add_decal(D_BURN, x + frand(-1, 1), y + frand(-1, 1), type == 5 ? 9 : 7, 0.55f);
		break;
	}
	case SYS_EV_KILL:
	{
		int how = e.value & 255, flesh = how == 25, boss = how == 99, points = e.value >> 16;
		if (how == 4) break;   // shots shot down
		if (settings.fx_scores && points > 0 && npopups < 16) popups[npopups++] = { x, y, 0, points };
		float w = (float)(e.value >> 8 & 255), big = boss ? 3 : w > 30 ? 1.6f : 1;
		// only the tough ones (worth 150 points or more; small fry are 0-50) shake the screen
		float tough = boss ? 3 : points >= 150 ? (points > 500 ? 2.5f : points / 200.0f) : 0;
		if (settings.fx_gore)
		{
			if (flesh)
			{
				spurt(x, y, 0, 0, (int)(22 * big), 110);
				mist(P_MIST, x, y, (int)(40 * big), 60, 0.55f, 0.02f, 0.02f);
				chunks(P_GIB, x, y, (int)(7 * big), 80);
				add_decal(D_BLOOD, x, y, 1.6f * big);
				for (int i = 0; i < 3; i++) add_decal(D_BLOOD, x + frand(-12, 12), y + frand(-12, 12), 0.7f);
			}
			else
			{
				sparks(x, y, (int)(18 * big), 170, 0.5f);
				mist(P_EMBER, x, y, (int)(24 * big), 90, 1, 0.6f, 0.2f);
				mist(P_MIST, x, y, (int)(20 * big), 45, 0.4f, 0.38f, 0.36f);
				// the bits fly past the crater big machines leave, and are bigger
				int bits = w > 30 ? (int)(14 * big + w / 3) : (int)(10 + w / 4);   // small robots a few less
				chunks(P_DEBRIS, x, y, bits, 5.5f * (w + 12), w / 12);
				glow(x, y, 10 * big, 0.12f, 1, 0.85f, 0.5f, 0.8f);
				smoke(x, y, (int)(4 * big), 14 * big);
			}
			if (tough > 0)
			{
				shake(tough);
				rumble(0.25f + 0.15f * tough, 150);
			}
		}
		light(x, y, 30 * big, 0.3f, 1, flesh ? 0.5f : 0.7f, 0.35f, flesh ? 0.4f : 0.9f);
		break;
	}
	case SYS_EV_EXPLODE:
	{
		float s = (float)(e.value & 255);
		if (e.value & (256 | 512))
		{
			// a scatter bomb's bomb: bits of the floor and metal thrown about, like a robot's
			if (settings.fx_gore) chunks(P_DEBRIS, x, y, 4, 110, 0.8f);
			if (e.value & 512)   // these had no effects of their own
			{
				add_decal(D_SCORCH, x, y, 14);
				break;
			}
		}
		if (settings.fx_explosions)
		{
			glow(x, y, s * 0.9f, 0.15f, 1, 0.7f, 0.35f, 0.7f);
			ring(x, y, s * 0.3f, s * 1.6f, 0.35f, 0.6f);
			smoke(x, y, (int)(s / 4), s);
			if (settings.fx_sparks)
			{
				sparks(x, y, (int)(s / 2), 120, 0.4f);
				mist(P_EMBER, x, y, (int)(s / 2), 70, 1, 0.55f, 0.2f);
			}
		}
		light(x, y, s * 2.4f, 0.45f, 1, 0.6f, 0.25f, 1.0f);
		add_decal(D_SCORCH, x, y, s);
		if (s >= 32)   // the small ones (most enemies) don't shake the screen
		{
			shake(2.2f);
			rumble(0.55f, 120);
		}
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
		// a new room: nothing from the last one carries over
		ndecals = 0;
		room_changed = 1;
		nparts = 0;
		npopups = 0;
		ambient_quiet = 0.3f;   // and nothing new until the new room's sprites are in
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
			// two shockwaves: the second starts a moment later but is faster,
			// catches the first about 215 pixels out, where they add up, and
			// goes on ahead; and a slow faint one behind
			ring(x, y, 10, 420, 1.1f, 0.9f);
			ring(x, y, 10, 420, 0.8f, 0.8f, 0.15f);
			ring(x, y, 0, 200, 1.8f, 0.4f);
			glow(x, y, 120, 0.7f, 1, 0.9f, 0.7f, 0.9f);
			glow(x, y, 60, 1.2f, 1, 0.55f, 0.2f, 0.8f);
			smoke(x, y, 24, 50);
			for (int i = 0; i < 14; i++) smoke(frand(20, 300), frand(20, 175), 2, frand(15, 30));
			if (settings.fx_sparks) sparks(x, y, 60, 220, 1.0f);
		}
		light(x, y, 420, 1.1f, 1, 0.85f, 0.6f, 1.0f);
		add_decal(D_SCORCH, x, y, 45);
		add_decal(D_CRATER, x, y, 15);
		if (settings.fx_gore) chunks(P_DEBRIS, x, y, 14, 200, 2);
		shake(6);
		if (settings.fx_shake && !settings.reduce_motion) quake = 1.4f;
		rumble(1.0f, 1000);
		break;
	}
}

static void pop_bubble(float x, float y)
{
	mist(P_EMBER, x, y - 1, 3, 25, 1, 0.55f, 0.15f);
	light(x, y, 8, 0.15f, 1, 0.5f, 0.2f, 0.5f);
}

// Is the game's pixel there lava (a strong red)?
static int lava_at(int x, int y)
{
	if (x < 0 || x >= 320 || y < 0 || y >= 192) return 0;
	int c = sys_vram[y * 320 + x];
	int r = sys_dac[c * 3] & 63, g = sys_dac[c * 3 + 1] & 63, b = sys_dac[c * 3 + 2] & 63;
	return r >= 22 && r >= g * 2 && r >= b * 2;
}

// Things that happen on their own in the rooms: lava bubbles, pickups
// sparkling, tread marks and footprints
static void ambient_effects(float dt)
{
	if (ambient_quiet > 0) { ambient_quiet -= dt; return; }
	if (settings.fx_lava)
	{
		int n = nofwater > 20 ? 20 : nofwater;
		for (int i = 0; i < n; i++)
		{
			int x1 = water[i][0], y1 = water[i][1], x2 = water[i][2], y2 = water[i][3];
			if (x2 <= x1 || y2 <= y1) continue;
			float rate = (x2 - x1) * (y2 - y1) / 2500.0f;   // bubbles a second
			if (frand(0, 1) > rate * dt) continue;
			float x = frand((float)x1 + 2, (float)x2 - 2), y = frand((float)y1 + 2, (float)y2 - 2);
			if (!lava_at((int)x, (int)y)) continue;   // water stays still
			particle *p = spawn(P_BUBBLE, x, y, frand(0.35f, 0.6f));
			if (p) p->a = 0.9f;
		}
	}
	int n = nofs > 50 ? 50 : nofs;
	if (settings.fx_sparkles)
		for (int i = 1; i < n; i++)
		{
			// pickups: objects (type 7) made by initextra, which marks them 48 = 2
			if (sd[i][1] != 7 || sd[i][48] != 2 || sd[i][18] <= 0 || sd[i][18] > 25 || frand(0, 1) > dt * 1.5f) continue;
			particle *p = spawn(P_TWINKLE, sd[i][9] + frand(-1, sd[i][2] + 1), sd[i][10] + frand(-1, sd[i][3] + 1), frand(0.3f, 0.5f));
			if (p) { p->r = 1; p->g = 0.95f; p->b = 0.7f; p->a = 0.45f; p->size = 1; }   // size 1: a small one
		}
	static short last_x[50], last_y[50], last_type[50];
	static float moved[50];
	for (int i = 1; i < 50; i++)
	{
		int type = i < n ? sd[i][1] : 0, x = i < n ? sd[i][9] : 0, y = i < n ? sd[i][10] : 0;
		if (settings.fx_treads && (type == 16 || type == 13) && type == last_type[i])
		{
			float dx = (float)(x - last_x[i]), dy = (float)(y - last_y[i]), d = sqrtf(dx * dx + dy * dy);
			if (d > 0 && d < 8)   // further is a different sprite in this slot
			{
				moved[i] += d;
				float w = (float)sd[i][2], h = (float)sd[i][3];
				if (type == 16 && moved[i] >= 2)
				{
					moved[i] = 0;
					add_decal(D_TREAD, x + w / 2, y + h / 2, w, dx / d, dy / d);
				}
				else if (type == 13 && moved[i] >= 7)
				{
					moved[i] = 0;
					static int side;
					side = !side;
					float px = -dy / d, py = dx / d, s = side ? 3.0f : -3.0f;
					add_decal(D_STEP, x + w / 2 + px * s, y + h * 0.75f + py * s, 2);
				}
			}
		}
		else moved[i] = 0;
		last_x[i] = (short)x; last_y[i] = (short)y; last_type[i] = (short)type;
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

	// the game's own pause (and other waits) just stops showing new frames:
	// freeze too once none has come for a moment (longer than a hit stop)
	static unsigned last_frames;
	static float still;
	if (sys_frames_shown != last_frames) { last_frames = sys_frames_shown; still = 0; }
	else still += dt;
	if (still > 0.2f) dt = 0;
	if (dt > 0) clock_s += dt > 0.1f ? 0.1f : dt;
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
			else if (p->kind == P_DEBRIS) add_decal(D_SCRAP, p->x, p->y, p->size);
			else if (p->kind == P_BUBBLE) pop_bubble(p->x, p->y);
			else if (p->kind == P_CASING) add_decal(D_CASING, p->x, p->y, p->size);
			continue;
		}
		p->x += p->vx * dt;
		p->y += p->vy * dt;
		if (p->kind == P_SPARK || p->kind == P_BLOOD || p->kind == P_GIB || p->kind == P_DEBRIS
			|| p->kind == P_MIST || p->kind == P_EMBER || p->kind == P_CASING)
		{
			float drag = expf(-dt * (p->kind == P_GIB || p->kind == P_DEBRIS || p->kind == P_CASING ? 5 : p->kind == P_MIST ? 7 : 6));
			p->vx *= drag;
			p->vy *= drag;
		}
		parts[n++] = *p;
	}
	nparts = n;
	n = 0;
	for (int i = 0; i < npopups; i++)
	{
		popups[i].age += dt;
		if (popups[i].age < 0.9f) popups[n++] = popups[i];
	}
	npopups = n;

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
		float k = expf(-dt * 22);
		recoil_x *= k;
		recoil_y *= k;
	}
	damage_flash -= dt / 0.35f;
	if (damage_flash < 0) damage_flash = 0;

	if (dt > 0 && sys_videomode == 0x13 && sys_playfield_on) ambient_effects(dt);

	// a level change or a menu leaves nothing behind
	if (sys_videomode != 0x13 || !sys_playfield_on) { nparts = 0; npopups = 0; shake_amount = 0; damage_flash = 0; quake = 0; }
}

void effects_shake(float *dx, float *dy)
{
	*dx = settings.fx_shake ? shake_x + recoil_x : 0;
	*dy = settings.fx_shake ? shake_y + recoil_y : 0;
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
	if (!nparts && damage_flash <= 0 && !npopups) return;
	float sx = vw / 320.0f, sy = vh / 200.0f, sr = (sx + sy) / 2;
	float ox = x + shake_x * sx * (settings.fx_shake != 0), oy = y + shake_y * sy * (settings.fx_shake != 0);
	draw2d_begin(w, h);
	// one of the game's pixels (or n x n), on the game's pixel grid
	auto pixel = [&](float gx, float gy, int n, float r, float g, float b, float a)
	{
		float fx = floorf(gx), fy = floorf(gy);
		draw2d_rect(ox + fx * sx, oy + fy * sy, ox + (fx + n) * sx, oy + (fy + n) * sy, r, g, b, a);
	};
	// smoke first, painted over the picture; then light on top
	for (int pass = 0; pass < 2; pass++)
	{
		draw2d_additive(pass == 1);
		for (int i = 0; i < nparts; i++)
		{
			const particle *p = &parts[i];
			if (p->age < 0) continue;   // not started yet
			float t = p->age / p->life, fade = 1 - t;
			float px = ox + p->x * sx, py = oy + p->y * sy, r = (p->size + p->grow * t) * sr;
			switch (p->kind)
			{
			case P_SMOKE:
				if (pass == 0) draw2d_dot(px, py, r, 1, p->r, p->g, p->b, p->a * fade * 1.6f);
				break;
			case P_BLOOD:
				if (pass == 0) pixel(p->x, p->y, p->size > 1.1f ? 2 : 1, p->r, p->g, p->b, p->a * fade);
				break;
			case P_MIST:
				if (pass == 0) pixel(p->x, p->y, 1, p->r, p->g, p->b, p->a * fade);
				break;
			case P_GIB:   // solid until they land: a ragged lump, darker underneath
				if (pass == 0)
				{
					int n = p->size > 1.3f ? 2 : 1;
					pixel(p->x, p->y, n, p->r, p->g, p->b, 1);
					pixel(p->x + n, p->y + n - 1, 1, p->r * 0.55f, p->g * 0.5f, p->b * 0.5f, 1);
				}
				break;
			case P_CASING:   // two brass pixels turning over as it flies, up off the floor
				if (pass == 0)
				{
					float hop = sinf(t * 3.1416f) * p->grow;
					int turn = ((int)p->size + (int)(t * 9)) & 3;
					float bx = p->x, by = p->y - hop;
					float lit = (turn & 1) ? 0.8f : 1;
					pixel(bx, by, 1, 0.85f * lit, 0.66f * lit, 0.25f * lit, 1);
					if (turn == 0) pixel(bx + 1, by, 1, 0.6f, 0.45f, 0.16f, 1);
					else if (turn == 2) pixel(bx, by + 1, 1, 0.6f, 0.45f, 0.16f, 1);
					else pixel(bx + 1, by + 1, 1, 0.6f, 0.45f, 0.16f, 0.7f);
				}
				break;
			case P_DEBRIS:   // a bit of metal with a glint
				if (pass == 0)
				{
					int n = p->size < 1.4f ? 1 : p->size > 4 ? 4 : (int)p->size;
					pixel(p->x, p->y, n, p->r * 0.7f, p->g * 0.7f, p->b * 0.7f, 1);
					pixel(p->x, p->y, 1, p->r * 1.4f, p->g * 1.4f, p->b * 1.4f, 1);
				}
				break;
			case P_GLOW:
				if (pass == 1)
				{
					draw2d_dot(px, py, r * 1.5f, 1, p->r, p->g, p->b, p->a * fade);
					draw2d_dot(px, py, r * 0.6f, 1, 1, 1, 0.9f, p->a * fade);
				}
				break;
			case P_SPARK:   // a hot pixel with a short trail
				if (pass == 1)
				{
					pixel(p->x - p->vx * 0.02f, p->y - p->vy * 0.02f, 1, p->r, p->g * 0.7f, p->b * 0.5f, p->a * fade * 0.5f);
					pixel(p->x, p->y, 1, p->r, p->g, p->b, p->a * fade);
				}
				break;
			case P_BUBBLE:   // a ring of pixels growing, bright, then gone
				if (pass == 1)
				{
					float rad = 0.4f + 2.2f * t;
					if (rad < 1) pixel(p->x, p->y, 1, 1, 0.65f, 0.25f, p->a);
					else
						for (int k = 0; k < 8; k++)
							pixel(p->x + cosf(k * 0.785f) * rad, p->y + sinf(k * 0.785f) * rad, 1, 1, 0.6f + 0.3f * t, 0.2f, p->a * (0.6f + 0.4f * t));
				}
				break;
			case P_TWINKLE:   // a plus that grows and shrinks
				if (pass == 1)
				{
					int arm = (int)(sinf(t * 3.1416f) * (p->size == 1 ? 1.4f : 2.5f) + 0.5f);
					pixel(p->x, p->y, 1, 1, 1, 1, p->a);
					for (int k = 1; k <= arm; k++)
					{
						float a = p->a * (1 - k / 3.5f);
						pixel(p->x + k, p->y, 1, p->r, p->g, p->b, a);
						pixel(p->x - k, p->y, 1, p->r, p->g, p->b, a);
						pixel(p->x, p->y + k, 1, p->r, p->g, p->b, a);
						pixel(p->x, p->y - k, 1, p->r, p->g, p->b, a);
					}
				}
				break;
			case P_EMBER:
				if (pass == 1) pixel(p->x, p->y, 1, p->r, p->g, p->b, p->a * fade * frand(0.5f, 1));
				break;
			case P_RING:
				if (pass == 1) draw2d_ring(px, py, r, 1.5f * sr, p->r, p->g, p->b, p->a * fade);
				break;
			}
		}
	}
	draw2d_additive(0);
	// score popups, in a small pixel font, rising and fading
	static const unsigned short digits[10] = { 0x7B6F, 0x2C97, 0x73E7, 0x73CF, 0x5BC9, 0x79CF, 0x79EF, 0x7249, 0x7BEF, 0x7BCF };
	for (int i = 0; i < npopups; i++)
	{
		const popup *q = &popups[i];
		float t = q->age / 0.9f, a = t < 0.6f ? 1 : (1 - t) / 0.4f;
		char text[12];
		snprintf(text, sizeof text, "%d", q->points);
		int len = (int)strlen(text), big = q->points >= 1000 ? 2 : 1;
		float gx = q->x - len * 2 * big, gy = q->y - 4 - t * 14;
		for (int c = 0; c < len; c++)
		{
			unsigned bits = digits[text[c] - '0'];
			// bosses: big and hot, gold like the game's own score digits,
			// yellow-white at the top to orange underneath, flashing bright
			float flash = big == 2 ? 0.5f + 0.5f * sinf(q->age * 18) : 0;
			for (int row = 0; row < 5; row++)
			{
				float r = 1, g = 0.9f, b = 0.35f;
				if (big == 2)
				{
					float down = row / 4.0f;
					g = 0.95f - 0.5f * down;
					b = 0.45f - 0.4f * down;
					g += (1 - g) * flash * 0.6f;
					b += (1 - b) * flash * 0.6f;
				}
				for (int col = 0; col < 3; col++)
					if (bits >> (14 - row * 3 - col) & 1)
					{
						float px = gx + (c * 4 + col) * big, py = gy + row * big;
						pixel(px + 1, py + 1, big, 0, 0, 0, a * 0.6f);   // a shadow
						pixel(px, py, big, r, g, b, a);
					}
			}
		}
	}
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

// Decals are drawn in the game's pixels too, ragged at the edges
static void dpx(float x, float y, float r, float g, float b, float a)
{
	float fx = floorf(x), fy = floorf(y);
	draw2d_rect(fx, fy, fx + 1, fy + 1, r, g, b, a);
}

static void scorch(float x, float y, float s)
{
	// burnt patchy pixels, fading out, so a few on one spot build up
	float R = s * 0.65f;
	for (int j = (int)-R; j <= (int)R; j++)
		for (int i = (int)-R; i <= (int)R; i++)
		{
			float d = sqrtf((float)(i * i + j * j)) / (R * frand(0.75f, 1.15f));
			if (d >= 1 || frand(0, 1) < 0.2f) continue;
			float a = 0.42f * powf(1 - d, 0.8f) * frand(0.6f, 1.1f);
			dpx(x + i, y + j, 0.08f, 0.06f, 0.04f, a);
		}
	// dirt and bits thrown out
	for (int i = 0; i < (int)(s / 2); i++)
	{
		float a = frand(0, 6.2832f), d = frand(s * 0.3f, s * 1.2f);
		float c = frand(0.1f, 0.18f);
		dpx(x + cosf(a) * d, y + sinf(a) * d, c, c * 0.85f, c * 0.7f, 0.7f);
	}
}

// A crater blown in the floor, like the ones tanks leave: a dark pit, its
// far side lit (the light comes from the top left), a broken rim, cracks
static void crater(float x, float y, float R)
{
	for (int j = (int)(-R * 1.4f); j <= (int)(R * 1.4f); j++)
		for (int i = (int)(-R * 1.4f); i <= (int)(R * 1.4f); i++)
		{
			float d = sqrtf((float)(i * i + j * j)) / (R * frand(0.9f, 1.1f));
			if (d < 1)
			{
				// the bowl: darkest in the middle, lit on the bottom-right slope
				float lit = (i + j) / (R * 1.41f) * d;   // -1 top left, 1 bottom right
				float c = 0.06f + 0.06f * d + 0.34f * (lit > 0 ? lit : 0);
				if (frand(0, 1) < 0.12f) c *= 0.6f;
				dpx(x + i, y + j, c, c * 0.92f, c * 0.84f, 0.85f);
			}
			else if (d < 1.3f && frand(0, 1) < 0.65f)
			{
				// the rim thrown up: light on the top left, shadowed on the bottom right
				float side = -(i + j) / (R * 1.41f * d);
				float c = side > 0 ? frand(0.4f, 0.55f) : frand(0.08f, 0.15f);
				dpx(x + i, y + j, c, c * 0.93f, c * 0.85f, side > 0 ? 0.55f : 0.5f);
			}
		}
	// cracks out across the floor
	for (int k = 0; k < 7; k++)
	{
		float a = frand(0, 6.2832f), len = R * frand(1.6f, 2.4f), px = x + cosf(a) * R * 1.2f, py = y + sinf(a) * R * 1.2f;
		for (float t = 0; t < len - R * 1.2f; t += 1)
		{
			a += frand(-0.35f, 0.35f);
			px += cosf(a); py += sinf(a);
			dpx(px, py, 0.05f, 0.05f, 0.05f, 0.55f * (1 - t / len));
		}
	}
	// rubble
	for (int k = 0; k < (int)(R * 2); k++)
	{
		float a = frand(0, 6.2832f), d = frand(R * 1.1f, R * 2.2f), c = frand(0.15f, 0.45f);
		dpx(x + cosf(a) * d, y + sinf(a) * d, c, c * 0.92f, c * 0.85f, 0.8f);
	}
}

static void blood(float x, float y, float big)
{
	// a ragged pool
	float R = 2.5f * big;
	for (int j = (int)-R - 1; j <= (int)R + 1; j++)
		for (int i = (int)-R - 1; i <= (int)R + 1; i++)
		{
			float d = sqrtf((float)(i * i + j * j));
			if (d > R * frand(0.6f, 1.3f)) continue;
			dpx(x + i, y + j, frand(0.25f, 0.36f), 0.02f, 0.02f, frand(0.6f, 0.8f));
		}
	// drops
	for (int i = 0; i < (int)(12 * big); i++)
	{
		float a = frand(0, 6.2832f), d = frand(R, 13 * big);
		dpx(x + cosf(a) * d, y + sinf(a) * d, frand(0.3f, 0.45f), 0.02f, 0.02f, 0.8f);
	}
	// a fine mist of it around
	for (int i = 0; i < (int)(20 * big); i++)
	{
		float a = frand(0, 6.2832f), d = frand(R, 16 * big);
		dpx(x + cosf(a) * d, y + sinf(a) * d, 0.4f, 0.02f, 0.02f, frand(0.15f, 0.3f));
	}
	// a couple of streaks, broken up
	for (int k = 0; k < 2; k++)
	{
		float a = frand(0, 6.2832f), len = frand(5, 10 * big);
		for (float d = R; d < len; d += 1)
			if (frand(0, 1) < 0.8f) dpx(x + cosf(a) * d, y + sinf(a) * d, 0.33f, 0.02f, 0.02f, 0.75f * (1.2f - d / len));
	}
}

static void dirt(float x, float y)
{
	for (int i = 0; i < 3; i++)
	{
		float c = frand(0.12f, 0.2f);
		dpx(x + frand(-4, 4), y + frand(-4, 4), c, c * 0.87f, c * 0.7f, 0.55f);
	}
}

// A bit of metal left on the floor: grey, lit on top, dark underneath
static void scrap(float x, float y, float size)
{
	int n = size < 1.4f ? 1 : size > 4 ? 4 : (int)size;
	// dark metal so it shows on the grey floors, a bright edge, a shadow
	float c = frand(0.1f, 0.2f), rust = frand(0, 1) < 0.3f ? 1.5f : 1;
	for (int j = 0; j < n; j++)
		for (int i = 0; i < n; i++)
			if (n < 3 || frand(0, 1) < 0.85f)   // big ones ragged
				dpx(x + i, y + j, c * rust, c, c * (rust > 1 ? 0.8f : 1.1f), 0.95f);
	dpx(x, y, 0.62f, 0.62f, 0.66f, 0.9f);
	if (n > 2) dpx(x + 1, y, 0.5f, 0.5f, 0.54f, 0.8f);
	for (int i = 0; i < n; i++) dpx(x + i + 1, y + n, 0.03f, 0.03f, 0.03f, 0.45f);
	dirt(x, y);
}

void effects_draw_decals(void)
{
	for (int i = 0; i < ndecals; i++)
	{
		const decal *d = &decals[i];
		if (d->kind == D_SCORCH) scorch(d->x, d->y, d->size);
		else if (d->kind == D_BLOOD) blood(d->x, d->y, d->size);
		else if (d->kind == D_SCRAP) scrap(d->x, d->y, d->size);
		else if (d->kind == D_CRATER) crater(d->x, d->y, d->size);
		else if (d->kind == D_TREAD)
		{
			// two tracks either side, each a short dark bar across the way it went
			float px = -d->dy, py = d->dx, side = d->size * 0.32f;
			for (int s = -1; s <= 1; s += 2)
				for (int k = -2; k <= 2; k++)
				{
					float o = s * side + k;
					dpx(d->x + px * o, d->y + py * o, 0.1f, 0.09f, 0.08f, 0.16f);
				}
		}
		else if (d->kind == D_HOLE)
		{
			// a dark pit, a chipped edge, a light fleck of broken wall
			dpx(d->x, d->y, 0.04f, 0.04f, 0.04f, 0.7f);
			int k = rand() % 4;
			dpx(d->x + (k == 0) - (k == 1), d->y + (k == 2) - (k == 3), 0.06f, 0.05f, 0.05f, 0.35f);
			if (rand() % 2) dpx(d->x + frand(-2, 2), d->y + frand(-2, 2), 0.75f, 0.72f, 0.66f, 0.25f);
		}
		else if (d->kind == D_BURN)
		{
			float R = d->size * 0.5f;
			for (int j = (int)-R; j <= (int)R; j++)
				for (int i = (int)-R; i <= (int)R; i++)
				{
					float dd = sqrtf((float)(i * i + j * j)) / (R * frand(0.7f, 1.2f));
					if (dd >= 1 || frand(0, 1) < 0.2f) continue;
					dpx(d->x + i, d->y + j, 0.07f, 0.05f, 0.04f, 0.6f * d->dx * powf(1 - dd, 0.7f) * frand(0.6f, 1.1f));
				}
		}
		else if (d->kind == D_CASING)
		{
			// lying on the floor: brass, a touch dull, one way or the other
			float c = frand(0.75f, 0.9f);
			int k = (int)d->size & 1;
			dpx(d->x, d->y, 0.78f * c, 0.6f * c, 0.24f * c, 0.95f);
			dpx(d->x + !k, d->y + k, 0.55f * c, 0.42f * c, 0.15f * c, 0.95f);
		}
		else if (d->kind == D_STEP)
		{
			dpx(d->x, d->y, 0.1f, 0.09f, 0.08f, 0.35f);
			dpx(d->x + 1, d->y, 0.1f, 0.09f, 0.08f, 0.35f);
			dpx(d->x, d->y + 1, 0.1f, 0.09f, 0.08f, 0.25f);
		}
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
		float r, g, b, a = 0.55f, radius = 10 + w * 0.8f;
		if (type == 1)
		{
			// the cannon's shots swap between yellow and orange every frame:
			// light them with the steady colour between, a little softer
			r = 1; g = 0.72f; b = 0.32f; a = 0.4f; radius = 9;
		}
		else shot_colour(cx, cy, &r, &g, &b);
		draw2d_dot((float)cx, (float)cy, radius, 1, r, g, b, a * k);
	}
	// Dark: a little light around the player so the way ahead shows
	if (settings.fx_lighting == LIGHT_DARK && sd[0][2] > 0)
		draw2d_dot(sd[0][9] + sd[0][2] / 2.0f, sd[0][10] + sd[0][3] / 2.0f, 45, 1, 1, 0.95f, 0.85f, 0.18f);
}


// ---- Electric crackle ----------------------------------------------------------

static unsigned crackle_seed;
static float crand(void)   // the same arcs for a few frames, new ones 25 times a second
{
	crackle_seed = crackle_seed * 1103515245u + 12345u;
	return (crackle_seed >> 9 & 0xFFFF) / 65536.0f;
}

static float c_ox, c_oy, c_sx, c_sy;

static void cpixel(float gx, float gy, float r, float g, float b, float a)
{
	float fx = floorf(gx), fy = floorf(gy);
	draw2d_rect(c_ox + fx * c_sx, c_oy + fy * c_sy, c_ox + (fx + 1) * c_sx, c_oy + (fy + 1) * c_sy, r, g, b, a);
}

// A jagged line of pixels, sometimes forking
static void arc(float x, float y, float angle, int len, float r, float g, float b, float a, int fork)
{
	float dx = cosf(angle), dy = sinf(angle), off = 0;
	for (int i = 0; i < len; i++)
	{
		x += dx;
		y += dy;
		float step = crand();
		off += step < 0.33f ? -1 : step > 0.66f ? 1 : 0;
		if (off > 2) off = 2;
		if (off < -2) off = -2;
		float t = 1 - i / (float)len * 0.6f;
		// white hot along the middle, the colour at the ends
		float w = 1 - i / (float)len;
		cpixel(x - dy * off, y + dx * off, r + (1 - r) * w * 0.6f, g + (1 - g) * w * 0.6f, b + (1 - b) * w * 0.6f, a * t);
		if (fork && i == len / 2 && crand() < 0.35f)
			arc(x - dy * off, y + dx * off, angle + (crand() < 0.5f ? -0.9f : 0.9f), len / 2, r, g, b, a * 0.7f, 0);
	}
}

void effects_draw_crackle(float ox, float oy, float sx, float sy, int shots, int bar)
{
	if (!settings.fx_crackle || sys_hold) return;
	c_ox = ox; c_oy = oy; c_sx = sx; c_sy = sy;
	crackle_seed = (unsigned)(clock_s * 25) * 2654435761u + 1;
	float k = settings.reduce_flash ? 0.5f : 1;
	if (shots)
	{
		int n = nofpshot;
		if (n > 20) n = 20;
		for (int i = 0; i < n; i++)
		{
			int type = pshot[i][1], w = pshot[i][2], h = pshot[i][3];
			if ((type != 2 && type != 5) || w <= 0 || w > 64) continue;   // plasma and the super plasma beam
			float chance = type == 5 ? 0.8f : 0.45f;
			float cx = pshot[i][9] + w / 2.0f, cy = pshot[i][10] + h / 2.0f;
			float r, g, b;
			shot_colour((int)cx, (int)cy, &r, &g, &b);
			if (type == 2)
			{
				// plasma: a few sparkling pixels close around it
				for (int j = 0; j < 3; j++)
				{
					if (crand() > chance) continue;
					float angle = crand() * 6.2832f, d = w / 2.0f + 1 + crand() * 3;
					cpixel(cx + cosf(angle) * d, cy + sinf(angle) * d, r + (1 - r) * 0.5f, g + (1 - g) * 0.5f, b + (1 - b) * 0.5f, 0.85f * k);
				}
				continue;
			}
			for (int j = 0; j < 2; j++)
			{
				if (crand() > chance) continue;
				float angle = crand() * 6.2832f, start = w / 2.0f - 2;
				arc(cx + cosf(angle) * start, cy + sinf(angle) * start, angle, 3 + (int)(crand() * 6), r, g, b, 0.85f * k, 1);
			}
		}
	}
	if (bar && health > 0 && crand() < 0.35f)
	{
		// along the health bar (x 118 on, 8 pixels for each point, rows 192-199)
		float end = 118 + health * 8.0f, from = 118 + crand() * (end - 124);
		arc(from, 195 + crand() * 2, crand() < 0.5f ? 0 : 3.1416f, 5 + (int)(crand() * 8), 0.55f, 1, 0.6f, 0.7f * k, 1);
	}
}

// The strongest light this frame (Moving shadows): where it is and how
// strong, 0..1; 0 when there's none
float effects_main_light(float *x, float *y)
{
	float best = 0;
	for (int i = 0; i < nparts; i++)
	{
		const particle *p = &parts[i];
		if (p->kind != P_LIGHT || p->age < 0) continue;
		float t = p->age / p->life, w = p->a * (1 - t) * (1 - t) * (p->size > 60 ? 1.5f : p->size / 40);
		if (w > best) { best = w; *x = p->x; *y = p->y; }
	}
	return best > 1 ? 1 : best;
}
