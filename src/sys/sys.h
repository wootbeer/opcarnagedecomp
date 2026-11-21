// sys.h -- the PC/Android platform layer under the decompiled game.
// The game runs on its own thread, like the DOS program; the "hardware"
// (VGA memory and palette, keyboard interrupt, timer interrupt, sound card)
// is emulated here and driven by the SDL2 shell.

#ifndef CARNAGE_SYS_H
#define CARNAGE_SYS_H

#include "compat.h"

// VGA mode 13h: the A000 window and the DAC (6-bit R,G,B per colour)
extern unsigned char sys_vram[65536];
extern volatile unsigned char sys_dac[768];
extern volatile int sys_videomode;          // 3 = text, 0x13 = graphics

// The two off-screen pages as one block, laid out like the DOS allocation
// (screen2 starts 64000 bytes after screen1; segments wrap at 64 KB)
extern unsigned char sys_pages[64000 + 65536];

// Text mode (the start-up messages), 80x25 characters with VGA attributes.
// cout goes to the cursor like DOS console output; text2 writes directly.
extern volatile char sys_textscreen[25][80];
extern volatile unsigned char sys_textattr[25][80];
void sys_text_clear(void);
void sys_text_install(void);
void sys_text_cursor(int x, int y);

// Timer: 1193182 / 4096 Hz while the game's fast clock runs
#define SYS_FASTCLOCK_HZ (1193182.0 / 4096.0)
extern volatile int sys_fastclock_running;
void sys_timer_start(void);

// Wait for the next vertical retrace (70 Hz, as in mode 13h)
void sys_wait_retrace(void);

// Sound card
void sys_audio_open(void);
void sys_audio_close(void);
void sys_audio_lock(void);
void sys_audio_unlock(void);

// Joystick port 0x201 buttons, bit set = released (as the hardware reports)
extern volatile unsigned char sys_joyport;

// Data folder with the player's own copy of the game files ("" = current)
extern char sys_datadir[1024];
FILE *sys_fopen(const char *name, const char *mode);

void sys_log(const char *fmt, ...);

#endif
