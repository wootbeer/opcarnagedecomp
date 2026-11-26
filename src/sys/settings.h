// settings.h -- the port's own settings (the game keeps its own in
// CONFIG.DAT). Saved as opcarnage.ini in the data folder.

#ifndef CARNAGE_SETTINGS_H
#define CARNAGE_SETTINGS_H

// Gamepad buttons as the shells report them (sys_pad.buttons)
enum
{
	PAD_A, PAD_B, PAD_X, PAD_Y, PAD_L1, PAD_R1, PAD_L2, PAD_R2, PAD_L3, PAD_R3, PAD_SELECT,
	PAD_NREMAP,                    // the buttons above can be remapped
	PAD_START = PAD_NREMAP,        // always opens the menu
	PAD_UP, PAD_DOWN, PAD_LEFT, PAD_RIGHT,
	PAD_NBUTTONS
};
#define PAD_BIT(b) (1u << (b))

// What a remappable button does
enum { ACT_NONE, ACT_FIRE, ACT_ESC, ACT_BOMB, ACT_WEAPON, ACT_PAUSE, ACT_COUNT };

enum { DISPLAY_DEFAULT, DISPLAY_STRETCH, DISPLAY_INTEGER, DISPLAY_COUNT };
enum { TOUCH_AUTO, TOUCH_ALWAYS, TOUCH_OFF, TOUCH_COUNT };

struct sys_settings_t
{
	int display;         // DISPLAY_*
	int fullscreen;      // PC
	int volume;          // percent
	int touch_mode;      // TOUCH_*, Android
	int touch_size;      // percent
	int touch_opacity;   // percent
	int map[PAD_NREMAP]; // ACT_* for each remappable button
	// Effects, all off by Default (the original look)
	int fx_muzzle;       // muzzle flash
	int fx_sparks;       // sparks where shots hit
	int fx_explosions;   // smoke, shockwave rings and glow
	int fx_shake;        // screen shake
	int fx_damage;       // red flash when hurt
	int rumble;          // gamepad / phone rumble
	int skip_waits;      // any key skips logos and screen waits
};

extern sys_settings_t settings;
extern const int default_map[PAD_NREMAP];

void settings_defaults(void);
void settings_load(void);     // from the data folder (sys_datadir)
void settings_save(void);

#endif
