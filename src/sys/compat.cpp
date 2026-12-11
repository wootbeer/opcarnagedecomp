// compat.cpp -- Borland runtime pieces the game uses (rand, delay, ports).

#include "sys.h"
#include "CARNAGE.H"
#include "plat.h"
#include "settings.h"
#include <time.h>
#include <stdarg.h>

// Borland C++ 3.x rand(): 32-bit LCG, returns bits 16-30
static u32 bc_seed = 1;

static i16 bc_rand(void)
{
	bc_seed = bc_seed * 0x015A4E35UL + 1;
	return (i16)((bc_seed >> 16) & 0x7FFF);
}

// stdlib.h: inline int random(int num) { return (int)(((long)rand() * num) / (RAND_MAX + 1)); }
i16 bc_random(i16 num)
{
	return (i16)(((i32)bc_rand() * num) / 0x8000L);
}

void bc_randomize(void)
{
	bc_seed = (u16)time(NULL);  // srand((unsigned)time(NULL)), 16-bit unsigned
}

// Borland's delay() is timed off the PC timer. Once the game reprograms the
// timer to 16x speed, delays run 16x shorter, which is how the game was
// tuned (delay(30000) on the logo screen is about 1.9 seconds).
void delay(u16 milliseconds)
{
	u32 ms = milliseconds;
	if (sys_fastclock_running) ms /= 16;
	// in small steps so Skip waits can end it
	uint64_t end = plat_ticks_us() + ms * 1000ull;
	for (;;)
	{
		uint64_t now = plat_ticks_us();
		if (now >= end || sys_skip_active()) break;
		uint64_t left = (end - now) / 1000;
		plat_delay(left < 5 ? (unsigned)left + 1 : 5);
	}
	while (sys_hold) plat_delay(10);
}

#undef calloc
void *sys_calloc(size_t count, size_t size)
{
	return calloc(count * size + 65536, 1);
}

void disable(void) {}
void enable(void) {}

// VGA DAC writes (port 3C8 index, 3C9 data) and the joystick port
static int dac_index, dac_part;

void outportb(u16 port, unsigned char value)
{
	if (port == 0x3C8) { dac_index = value; dac_part = 0; }
	else if (port == 0x3C9)
	{
		// Reduce flashing: the game only writes colour 0 this way, for its
		// full-screen flashes (hit, lightning); keep those dim
		if (dac_index == 0 && settings.reduce_flash) value = (value & 63) / 4;
		sys_dac[dac_index * 3 + dac_part] = value & 63;
		if (++dac_part == 3) { dac_part = 0; dac_index = (dac_index + 1) & 255; }
	}
}

unsigned char inportb(u16 port)
{
	if (port == 0x201) return sys_joyport;
	if (port == 0x3DA) return 0;
	return 0xFF;
}

void *sys_mkfp(u16 segment, u16 offset)
{
	if (segment == 0xA000) return sys_vram + offset;
	if (segment == screen1seg) return sys_pages + offset;
	if (segment == screen2seg) return sys_pages + 64000 + offset;
	sys_log("MK_FP: unknown segment %04x", segment);
	return sys_pages + offset;
}

void sys_log(const char *fmt, ...)
{
	va_list ap;
	va_start(ap, fmt);
	plat_logv(fmt, ap);
	va_end(ap);
}

// Skip waits: the shell calls sys_skip_press on any key, button or tap. A
// press is kept for up to 2 seconds until a wait sees it (it may come during
// a fade). From then on every wait ends, so the whole screen goes, until the
// next screen comes up out of black (sys_skip_screen_shown, from setpallette)
// or 5 seconds pass. So one press skips one screen.
static volatile uint64_t skip_pressed, skip_used;

void sys_skip_press(void)
{
	if (settings.skip_waits) skip_pressed = plat_ticks_us();
}

void sys_skip_screen_shown(void)
{
	skip_used = 0;
}

int sys_skip_active(void)
{
	uint64_t now = plat_ticks_us(), pressed = skip_pressed;
	if (pressed && now - pressed < 2000000)
	{
		skip_pressed = 0;
		skip_used = now;
		// the press that skipped goes no further: the game doesn't see it, and
		// a button still held does nothing until it's let go
		for (int i = 0; i < 256; i++) keybstatus[i] = 0;
		sys_pad_hold_off();
		return 1;
	}
	return skip_used && now - skip_used < 5000000;
}

// ---- Level select ----------------------------------------------------------
// On the password screen Up and Down step through the levels and fill in the
// password; Enter starts it as if it had been typed.

void sys_level_select(char *letters, i16 *xpos)
{
	static int level = -1;
	if (!settings.level_select) return;
	int levels = 0;
	while (levels < 50 && password[levels][0] != 0 && password[levels][0] != ' ') levels++;
	if (levels == 0) return;
	int step = 0;
	if (keybstatus[200] == 1 || keybstatus[72] == 1) step = -1;
	if (keybstatus[208] == 1 || keybstatus[80] == 1) step = 1;
	keybstatus[200] = keybstatus[72] = keybstatus[208] = keybstatus[80] = 0;
	if (step)
	{
		level = level < 0 ? (step > 0 ? 0 : levels - 1) : (level + step + levels) % levels;
		int n = 0;
		for (int i = 0; i < 10; i++)
		{
			letters[i] = password[level][i];
			if (letters[i] != ' ') n = i + 1;
		}
		*xpos = n > 9 ? 9 : n;
	}
	char line[32];
	if (level >= 0)
	{
		snprintf(line, sizeof line, "LEVEL %d  STAGE %d ROOM %d@", level + 1, password2room[level][0], password2room[level][1]);
		menutext(line, 160 - (i16)(strlen(line) - 1) * 6, 130);
	}
	snprintf(line, sizeof line, "UP OR DOWN PICKS A LEVEL@");
	menutext(line, 160 - (i16)(strlen(line) - 1) * 6, 170);
}

// ---- Cheats ------------------------------------------------------------------

int sys_cheat(int which)
{
	return which >= 0 && which < CHEAT_COUNT && settings.cheat[which];
}

int sys_power(int n)
{
	static const int cheat_for[5] = { -1, CHEAT_TRIPLE, CHEAT_POWER, CHEAT_SHIELD, CHEAT_KILLER };
	return powerup == n || (n >= 1 && n <= 4 && sys_cheat(cheat_for[n]));
}

static int cheated;

int sys_cheated(void)
{
	int c = cheated;
	cheated = 0;
	return c;
}

void sys_cheats_frame(void)
{
	for (int i = 0; i < CHEAT_COUNT; i++)
		if (settings.cheat[i] && !demomode) cheated = 1;
	if (sys_cheat(CHEAT_GOD)) health = difficulty < 2 ? 10 : 6;
	if (sys_cheat(CHEAT_BOMBS) && bombs < 9) bombs = 9;
	if (sys_cheat(CHEAT_AMMO))
		for (int i = 2; i < 10; i++)
			if (weapon[i] && ammo[i] < 1584) ammo[i] = 1584;
}
