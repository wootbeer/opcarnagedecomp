// settings.h -- the port's own settings (the game keeps its own in
// CONFIG.DAT). Saved as opcarnage.ini in the data folder.

#ifndef CARNAGE_SETTINGS_H
#define CARNAGE_SETTINGS_H

// Gamepad buttons as the shells report them (sys_pad.buttons)
enum
{
	PAD_A, PAD_B, PAD_X, PAD_Y, PAD_L1, PAD_R1, PAD_L2, PAD_R2, PAD_L3, PAD_R3, PAD_START,
	PAD_NREMAP,                    // the buttons above can be remapped
	PAD_SELECT = PAD_NREMAP,       // always opens our settings menu
	PAD_UP, PAD_DOWN, PAD_LEFT, PAD_RIGHT,
	PAD_NBUTTONS
};
#define PAD_BIT(b) (1u << (b))

// What a remappable button does
enum { ACT_NONE, ACT_FIRE, ACT_ESC, ACT_BOMB, ACT_WEAPON, ACT_PAUSE, ACT_COUNT };

enum { DISPLAY_DEFAULT, DISPLAY_STRETCH, DISPLAY_INTEGER, DISPLAY_COUNT };
enum { INTENSITY_NORMAL, INTENSITY_CARNAGE, INTENSITY_COUNT };
enum { AIM_OFF, AIM_FIRE, AIM_ONLY, AIM_COUNT };
enum { LIGHT_OFF, LIGHT_ON, LIGHT_DARK, LIGHT_COUNT };
enum { IMPACTS_OFF, IMPACTS_ON, IMPACTS_CARNAGE, IMPACTS_COUNT };
enum { REVERB_OFF, REVERB_LOW, REVERB_MEDIUM, REVERB_HIGH, REVERB_COUNT };
enum { WIDE_OFF, WIDE_16_9, WIDE_FULL, WIDE_COUNT };
enum { HUD_DEFAULT, HUD_MINIMAL, HUD_COUNT };
enum { TOUCH_AUTO, TOUCH_ALWAYS, TOUCH_OFF, TOUCH_COUNT };
enum { TOUCH_FIRE_BUTTON, TOUCH_FIRE_STICK, TOUCH_FIRE_COUNT };
enum { FILTER_OFF, FILTER_LCD, FILTER_CRT, FILTER_CRT_CURVED, FILTER_SCANLINES, FILTER_XBR, FILTER_COUNT };
enum { BLOOM_OFF, BLOOM_LOW, BLOOM_MEDIUM, BLOOM_HIGH, BLOOM_VERY_HIGH, BLOOM_COUNT };
enum { COLOR_DEFAULT, COLOR_VIVID, COLOR_WARM, COLOR_COOL, COLOR_CINEMATIC, COLOR_MUTED, COLOR_SECTOR, COLOR_COUNT };

struct sys_settings_t
{
	int display;         // DISPLAY_*
	int fullscreen;      // PC
	int widescreen;      // WIDE_*: the rooms fill a wide screen, status line on top
	int hud;             // HUD_*: Minimal: small in the corners, no status line
	int volume;          // percent
	int touch_mode;      // TOUCH_*, Android
	int touch_size;      // percent
	int touch_opacity;   // percent
	int touch_fire;      // TOUCH_FIRE_*: the Fire button, or a stick that aims and fires
	int refresh_hz;      // Android: the screen's refresh rate to ask for, 0 Default (the system picks)
	int map[PAD_NREMAP]; // ACT_* for each remappable button
	// Controls
	int aim_stick;       // AIM_*: the right stick aims (and fires)
	int aim16;           // aim in 16 directions instead of 8
	int swap_sticks;     // move with the right stick, aim with the left
	int dead_zone;       // percent of the stick's travel
	int left_sens, right_sens;   // stick sensitivity, percent: 100 Default, higher reacts to a smaller push
	int mouse_aim;       // PC: aim at the mouse pointer, left button fires, right button bomb
	// Effects, all off by Default (the original look)
	int fx_muzzle;       // muzzle flash
	int fx_sparks;       // sparks where shots hit
	int fx_explosions;   // smoke, shockwave rings and glow
	int fx_shake;        // screen shake
	int fx_damage;       // red flash when hurt
	int rumble;          // gamepad / phone rumble
	int fx_decals;       // scorch, blood and dirt left on the floor, under the sprites
	int fx_shadows;      // sprites cast shadows
	int fx_lighting;     // LIGHT_*: shots and explosions light up the room
	int fx_dynshadows;   // explosions and shots throw the sprites' shadows away from them
	int fx_roomglow;     // lava and fire light the room around them
	int fx_relief;       // light picks out the bumps of floors and walls
	int fx_hitflash;     // enemies flash white when hit
	int fx_gore;         // blood and gibs from flesh enemies, sparks and debris from machines
	int fx_crackle;      // electric crackle on plasma shots and the health bar
	int fx_scores;       // score popups where enemies die
	int fx_treads;       // tanks leave tread marks, walkers footprints
	int fx_lava;         // bubbles and embers off the lava
	int fx_sparkles;     // pickups sparkle, enemies arrive in a burst
	int fx_wallmarks;    // bullet holes and scorch where shots hit the walls
	int fx_casings;      // the cannon throws out shell casings
	int fx_intensity;    // INTENSITY_*: Carnage: more of everything, hit stop on big kills
	int skip_waits;      // any key skips logos and screen waits
	int level_select;    // Up and Down pick a level on the password screen
	int cheat[7];        // CHEAT_* in compat.h, all off by Default
	// Picture
	int screen_filter;   // FILTER_*
	int bloom;           // BLOOM_*
	int color;           // COLOR_*
	int brightness;      // percent
	int shimmer;         // heat haze over lava and fire
	int ao;              // ambient occlusion: soft shade along walls and under sprites
	// Sound, all off by Default
	int more_voices;     // 8 voices; sounds ring out instead of cutting each other off
	int stereo;          // sounds come from where they happen
	int reverb;          // REVERB_*
	int bass;            // bass boost
	int variety;         // each sound a touch different: pitch, and distance (level, tone, reverb)
	int impacts;         // IMPACTS_*: booms under explosions, kicks under shots, thuds on hits, music dips
	int music_volume;    // percent, of Volume
	int fx_volume;
	int gun_volume;      // the player's weapons, percent
	int explosion_volume;
	int voice_volume;
	// Accessibility
	int reduce_flash;    // softer flashes
	int reduce_motion;   // no shake or shockwaves
};

extern sys_settings_t settings;
extern const int default_map[PAD_NREMAP];

void settings_defaults(void);
void settings_load(void);     // from the data folder (sys_datadir)
void settings_save(void);

#endif
