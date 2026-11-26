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
		return 1;
	}
	return skip_used && now - skip_used < 5000000;
}
