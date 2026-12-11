// compat.h -- what the 1996 game code got from Borland's DOS headers, for a
// modern 32/64-bit compiler. Included first by every game module.

#ifndef CARNAGE_COMPAT_H
#define CARNAGE_COMPAT_H

#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <iostream>
// only cout from std: the game has globals like "count" that clash with std names
using std::cout;

// The game was written for 16-bit ints; the port keeps them 16-bit.
typedef int16_t i16;
typedef uint16_t u16;
typedef int32_t i32;
typedef uint32_t u32;

// 16-bit pointer and calling-convention keywords (windows.h may have
// defined some of these already, in the shell's files)
#ifndef far
#define far
#endif
#ifndef near
#define near
#endif
#define huge
#ifndef pascal
#define pascal
#endif
#ifndef cdecl
#define cdecl
#endif
#define interrupt

// Borland C++ stdlib.h: random(n) and randomize() on Borland's own rand()
i16 bc_random(i16 num);
void bc_randomize(void);
#undef random
#define random(num) bc_random(num)
#define randomize() bc_randomize()

// Borland dos.h
void delay(u16 milliseconds);
unsigned char inportb(u16 port);
void outportb(u16 port, unsigned char value);
void disable(void);
void enable(void);

// MK_FP turns the game's segment values (the two off-screen pages and the
// VGA window at A000) into pointers into the emulated 64 KB segments.
void *sys_mkfp(u16 segment, u16 offset);
#define MK_FP(seg, ofs) sys_mkfp((u16)(seg), (u16)(ofs))

// The game's buffers get 64 KB of slack: it sometimes copies a little past
// the end of one (65000 bytes out of the 64000-byte sprite buffer), which on
// DOS just read the next heap block.
void *sys_calloc(size_t count, size_t size);
#define calloc(count, size) sys_calloc(count, size)

// A writable copy of a string literal, kept for the whole run like the
// original (the game writes digits into some of its strings).
#define WSTR(s) ([]() -> char * { static char wstr_[] = s; return wstr_; }())

// Things happening in the game, for the shell's effects and rumble
// (src/sys/effects.cpp). x, y are screen pixels.
enum
{
	SYS_EV_FIRE = 1,   // player fired; value = shootrotation (0-7)
	SYS_EV_HIT,        // player shot hit something; value = shot type
	SYS_EV_EXPLODE,    // explosion made; value = its size (10, 16, 32), | 256 a scatter bomb's, | 512 one going off on its own
	SYS_EV_BLOOD,      // blood explosion made
	SYS_EV_HURT,       // player hurt; value = damage
	SYS_EV_DEATH,      // player died
	SYS_EV_BOMB,       // scatter bomb released
	SYS_EV_ROOM,       // a new room is being set up (value: its number)
	SYS_EV_KILL,       // an enemy blown up: x, y its middle, value how (25 = blood) | width << 8 | points << 16
	SYS_EV_NUKE,       // the mega bomb picked up: x, y the player
	SYS_EV_SPAWN,      // an enemy comes out of a spawn tunnel: x, y its middle
	SYS_EV_WALLHIT     // a player shot hit a wall: x, y on the wall, value the shot type
};
void sys_event(int type, int x, int y, int value);

// True for a moment after a key, button or tap when the Skip waits setting
// is on: delay() and the waits for speech end early
int sys_skip_active(void);
void sys_skip_screen_shown(void);

// Sound (dws.cpp). soundplay_at: soundplay from x (game pixels), for stereo.
// sys_sound_replaced: a channel's sound is being replaced by a new one; it's
// cut off as in the original, or with More voices left to ring out.
void soundplay_at(int x, char channel, char page, u16 offset, i16 priority, i16 count);
void sys_sound_at(int x);
void sys_sound_replaced(u16 soundnum);

// Controls: where the player aims with the right stick or the mouse, 0-15
// (0 up, clockwise, as adddeltx), or -1; whether that also fires; and the
// direction (0-15) a shot goes in for the player's shootrotation
int sys_aim_dir(void);
int sys_aim_fires(void);
int sys_shot_dir(int shootrotation);

// Hit flash: sprite sd[index] was hit; its next couple of drawings are
// marked to flash white (glib1.cpp)
void sys_hit_flash(int index);

// The game is waiting on its pause screen (1, for P or Esc) or on the abort
// question in a room (2, for Y or N); 0 when it's playing again
void sys_game_paused(int on);

// Widescreen: on while the game shows its rooms with the status line at the
// bottom (statusline() was drawn), off when a full screen picture or a cleared
// screen comes up
void sys_playfield(int on);

// Set while the game wants letters typed (password, high-score name), so the
// shell can show an on-screen keyboard.
void sys_text_input(int on);
// Level select: on the password screen Up and Down fill in each level's password
void sys_level_select(char *letters, i16 *xpos);
// Cheats (the settings menu's Cheats page)
enum { CHEAT_GOD, CHEAT_AMMO, CHEAT_BOMBS, CHEAT_POWER, CHEAT_TRIPLE, CHEAT_SHIELD, CHEAT_KILLER, CHEAT_COUNT };
int sys_cheat(int which);
int sys_power(int n);        // power-up n (1 triple, 2 power weapon, 3 shield, 4 killer) is on
void sys_cheats_frame(void); // once a frame in the rooms: keep health, bombs and ammo up
int sys_cheated(void);       // a cheat was on in the game just over (reading clears it)
int sys_hud_minimal(void);   // Minimal HUD: the game leaves out its corner counters (hud.cpp)
static inline int sys_clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

#endif
