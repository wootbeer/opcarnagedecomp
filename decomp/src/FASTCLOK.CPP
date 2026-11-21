// FASTCLOK.CPP -- decompiled from CARNAGE.EXE (Operation Carnage, 1996).
// Reprograms the PC timer to 16x its normal rate (about 291 Hz). Every tick
// updates the music and counts fastclock; the old BIOS handler still runs on
// every 16th tick.

#include <dos.h>
#include "CARNAGE.H"

static int fastclock_on = 0;
static void interrupt (far *oldfunc)(...) = 0;
static unsigned int fastclock = 0;
unsigned int timercount = 0;
char fastgameplay = 8;
static int callmod = 0;

// The timer interrupt handler. It is static, so the debug info has no name for it.
static void interrupt unnamed_fastclok_000d(...)
{
	musicupdate();
	fastclock++;
	callmod = (callmod + 1) % 16;
	if (callmod == 0) (*oldfunc)();
	else outportb(0x20, 0x20);
}

// lines 70-93
void stop_fastclock(void)
{
	if (fastclock_on == 0)
		return;

	disable();

	setvect(8, oldfunc);

	outportb(0x43, 0x36);
	outportb(0x40, 0x00);
	outportb(0x40, 0x00);

	enable();

	fastclock_on = 0;
}

// lines 104-135
int start_fastclock(void)
{
	if (fastclock_on != 0)
		return -1;

	disable();

	oldfunc = getvect(8);

	setvect(8, unnamed_fastclok_000d);

	outportb(0x43, 0x36);
	outportb(0x40, 0x00);
	outportb(0x40, 0x10);

	fastclock = 0;

	enable();

	fastclock_on = 1;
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
	do ; while (fastgameplay > fastclock - timercount);
}

// lines 143-146: the same for 60 ticks (end sequence)
void synctimer2(void)
{
	do ; while (fastclock - timercount < 60);
}
