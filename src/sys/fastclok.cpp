// fastclok.cpp -- FASTCLOK.CPP for the port. The game reprograms the PC
// timer to 1193182/4096 Hz (about 291 Hz); every tick runs the music update
// and counts fastclock. Here a timer thread does the same.

#include "sys.h"
#include "CARNAGE.H"
#include "plat.h"

static volatile i16 fastclock_on = 0;
static volatile u16 fastclock = 0;
u16 timercount = 0;
char fastgameplay = 8;

volatile int sys_fastclock_running = 0;

static uint64_t tick_base;   // microseconds
static uint64_t ticks_done;

// The timer interrupt handler (static and unnamed in the original)
static void timertick(void)
{
	sys_audio_lock();
	musicupdate();
	sys_audio_unlock();
	fastclock++;
}

static uint64_t ticks_due(void)
{
	return (uint64_t)((double)(plat_ticks_us() - tick_base) * SYS_FASTCLOCK_HZ / 1000000.0);
}

static void timerthread(void)
{
	for (;;)
	{
		if (sys_hold)
		{
			// the app is paused: the PC is frozen, carry on from here afterwards
			while (sys_hold) plat_delay(10);
			if (fastclock_on) tick_base = plat_ticks_us() - (uint64_t)(ticks_done * 1000000.0 / SYS_FASTCLOCK_HZ);
		}
		if (fastclock_on)
		{
			uint64_t due = ticks_due();
			int n = 0;
			while (ticks_done < due && n++ < 64) { timertick(); ticks_done++; }
			if (ticks_done < due) ticks_done = due;  // fell behind (debugger, sleep): don't race
		}
		plat_delay(1);
	}
}

void sys_timer_start(void)
{
	plat_thread(timerthread, "fastclock");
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
	tick_base = plat_ticks_us();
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
	while ((u16)(unsigned char)fastgameplay > (u16)(fastclock - timercount)) plat_delay(1);
}

// lines 143-146: the same for 60 ticks (end sequence)
void synctimer2(void)
{
	while ((u16)(fastclock - timercount) < 60) plat_delay(1);
}
