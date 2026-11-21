// fastclok.cpp -- FASTCLOK.CPP for the port. The game reprograms the PC
// timer to 1193182/4096 Hz (about 291 Hz); every tick runs the music update
// and counts fastclock. Here a timer thread does the same.

#include "sys.h"
#include "CARNAGE.H"
#include <SDL.h>

static volatile i16 fastclock_on = 0;
static volatile u16 fastclock = 0;
u16 timercount = 0;
char fastgameplay = 8;

volatile int sys_fastclock_running = 0;

static Uint64 tick_base;
static Uint64 ticks_done;

// The timer interrupt handler (static and unnamed in the original)
static void timertick(void)
{
	sys_audio_lock();
	musicupdate();
	sys_audio_unlock();
	fastclock++;
}

static int SDLCALL timerthread(void *unused)
{
	Uint64 freq = SDL_GetPerformanceFrequency();
	for (;;)
	{
		if (fastclock_on)
		{
			Uint64 due = (Uint64)((double)(SDL_GetPerformanceCounter() - tick_base) * SYS_FASTCLOCK_HZ / (double)freq);
			int n = 0;
			while (ticks_done < due && n++ < 64) { timertick(); ticks_done++; }
			if (ticks_done < due) ticks_done = due;  // fell behind (debugger, sleep): don't race
		}
		SDL_Delay(1);
	}
	return 0;
}

void sys_timer_start(void)
{
	SDL_CreateThread(timerthread, "fastclock", 0);
}

// lines 70-93
void stop_fastclock(void)
{
	if (fastclock_on == 0)
		return;

	fastclock_on = 0;
	sys_fastclock_running = 0;
}

// lines 104-135
i16 start_fastclock(void)
{
	if (fastclock_on != 0)
		return -1;

	fastclock = 0;
	ticks_done = 0;
	tick_base = SDL_GetPerformanceCounter();
	fastclock_on = 1;
	sys_fastclock_running = 1;
	return 0;
}

// lines 136-138: start of a frame
void checktimer(void)
{
	timercount = fastclock;
}

// lines 139-142: end of a frame: wait until fastgameplay ticks have passed
void synctimer(void)
{
	while ((u16)(unsigned char)fastgameplay > (u16)(fastclock - timercount)) SDL_Delay(1);
}

// lines 143-146: the same for 60 ticks (end sequence)
void synctimer2(void)
{
	while ((u16)(fastclock - timercount) < 60) SDL_Delay(1);
}
