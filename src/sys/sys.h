// sys.h -- the PC/Android platform layer under the decompiled game.
// The game runs on its own thread, like the DOS program; the "hardware"
// (VGA memory and palette, keyboard interrupt, timer interrupt, sound card)
// is emulated here and driven by the shell (main.cpp on PC, the Android
// activity on Android).

#ifndef CARNAGE_SYS_H
#define CARNAGE_SYS_H

#include "compat.h"
#include <stdint.h>

// VGA mode 13h: the A000 window and the DAC (6-bit R,G,B per colour)
extern unsigned char sys_vram[65536];
// 1 where the shown frame has a sprite drawn over the background (for the
// Layers effects: scorch and blood go under sprites, sprites cast shadows)
extern unsigned char sys_vram_mask[64000];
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

// Pixels for the shell: mode 13h through the palette (320x200), or the text
// screen (640x400). order picks the byte order of the 32-bit pixels.
#define SYS_ARGB 0   // 0xAARRGGBB words (SDL ARGB8888)
#define SYS_RGBA 1   // R,G,B,A bytes in memory (GL_RGBA)
void sys_draw_graphics(uint32_t *out, int pitch, int order);
void sys_draw_text(uint32_t *out, int pitch, int order);

// 1 while the game wants letters typed (see sys_text_input in compat.h)
extern volatile int sys_textinput;

// Carnage: hold the game this many ms after the next frame is shown (a hit
// stop); flipscreen does it
extern volatile int sys_hitstop_ms;
extern volatile unsigned sys_frames_shown;   // counts the game's frames (the effects freeze when it stops)
void sys_frame_shown(void);

// 1 while the game shows its rooms (see sys_playfield in compat.h), for Widescreen
extern volatile int sys_playfield_on;

// Set while the app is in the background: the game, timer and sound stop
extern volatile int sys_hold;

// The Sound settings hear the game's effects events too (dws.cpp)
void sound_event(int type, int x, int value);

// Something was loaded at p; voice: from the game's voice store (the
// announcer). For the Voices volume.
void sys_sound_loaded(const void *p, int voice);

// A key, button or tap, for the Skip waits setting
void sys_skip_press(void);

// Keyboard: make/break for a keybstatus index (scan code, +128 for E0 keys)
void sys_send_key(int index, int down);

// Gamepad state as the shell reads it: buttons are PAD_BIT(PAD_*) from
// settings.h, sticks -1..1, triggers 0..1. sys_pad_update maps it onto the
// game's keys through the remap in the settings, together with actions held
// on the touch controls (ACT_BIT(ACT_*) and the SYS_MOVE_* directions).
struct sys_pad
{
	unsigned buttons;
	float lx, ly, rx, ry, lt, rt;
};
#define ACT_BIT(a) (1u << (a))
#define SYS_MOVE_UP (1u << 8)
#define SYS_MOVE_DOWN (1u << 9)
#define SYS_MOVE_LEFT (1u << 10)
#define SYS_MOVE_RIGHT (1u << 11)
void sys_pad_update(const sys_pad *pad, unsigned touch);
// Mouse aim (PC): from the player toward the pointer, in game pixels; 0, 0
// for none. fire: the button is held.
void sys_mouse_aim(float dx, float dy, int fire);
void sys_touch_aim(float dx, float dy);
void sys_pad_hold_off(void);
int sys_wall_fixture(int index);   // sd[index] is set into a wall (a turret or spawn tunnel): no shadows on or from it   // the buttons held now do nothing more until let go (a skip used them)   // Touch fire Aim stick: its push, 0, 0 for none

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
