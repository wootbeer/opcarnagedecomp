// settings.cpp -- see settings.h. The file is plain "key=value" lines.

#include "sys.h"
#include "settings.h"
#include <stdio.h>

sys_settings_t settings;

const int default_map[PAD_NREMAP] = {
	ACT_FIRE, ACT_ESC, ACT_BOMB, ACT_WEAPON,   // A B X Y
	ACT_WEAPON, ACT_WEAPON,                    // L1 R1
	ACT_NONE, ACT_FIRE,                        // L2 R2
	ACT_PAUSE, ACT_NONE,                       // L3 R3
	ACT_ESC };                                 // Start: Esc, the game's own menu key                               // Select

static const char *map_names[PAD_NREMAP] = { "a", "b", "x", "y", "l1", "r1", "l2", "r2", "l3", "r3", "start" };

void settings_defaults(void)
{
	settings.display = DISPLAY_DEFAULT;
	settings.fullscreen = 0;
	settings.widescreen = WIDE_OFF;
	settings.hud = HUD_DEFAULT;
	settings.volume = 100;
	settings.touch_mode = TOUCH_AUTO;
	settings.touch_fire = TOUCH_FIRE_BUTTON;
	settings.refresh_hz = 0;
	settings.touch_size = 100;
	settings.touch_opacity = 100;
	for (int i = 0; i < PAD_NREMAP; i++) settings.map[i] = default_map[i];
	settings.aim_stick = AIM_ONLY;   // the original has no right stick; this only adds it
	settings.aim16 = settings.swap_sticks = settings.mouse_aim = 0;
	settings.dead_zone = 35;
	settings.left_sens = settings.right_sens = 100;
	settings.fx_muzzle = settings.fx_sparks = settings.fx_explosions = 0;
	settings.fx_shake = settings.fx_damage = settings.rumble = 0;
	settings.fx_decals = settings.fx_shadows = settings.fx_hitflash = settings.fx_gore = settings.fx_crackle = 0;
	settings.fx_scores = settings.fx_treads = settings.fx_lava = settings.fx_sparkles = 0;
	settings.fx_wallmarks = settings.fx_casings = 0;
	settings.fx_lighting = LIGHT_OFF;
	settings.fx_dynshadows = settings.fx_roomglow = settings.fx_relief = 0;
	settings.fx_intensity = INTENSITY_NORMAL;
	settings.skip_waits = 1;
	settings.level_select = 1;
	for (int i = 0; i < 7; i++) settings.cheat[i] = 0;
	settings.screen_filter = FILTER_OFF;
	settings.bloom = BLOOM_OFF;
	settings.color = COLOR_DEFAULT;
	settings.brightness = 100;
	settings.shimmer = settings.ao = 0;
	settings.reduce_flash = settings.reduce_motion = 0;
	settings.more_voices = settings.stereo = settings.bass = settings.variety = 0;
	settings.impacts = IMPACTS_OFF;
	settings.music_volume = settings.fx_volume = settings.voice_volume = 100;
	settings.gun_volume = settings.explosion_volume = 100;
	settings.reverb = REVERB_OFF;
}

// on/off settings saved by name
static struct { const char *name; int *value; } flags[] = {
	{ "fx_muzzle", &settings.fx_muzzle }, { "fx_sparks", &settings.fx_sparks }, { "fx_explosions", &settings.fx_explosions },
	{ "fx_shake", &settings.fx_shake }, { "fx_damage", &settings.fx_damage }, { "rumble", &settings.rumble },
	{ "skip", &settings.skip_waits }, { "level_select", &settings.level_select }, { "cheat_god", &settings.cheat[0] },
	{ "cheat_ammo", &settings.cheat[1] }, { "cheat_bombs", &settings.cheat[2] }, { "cheat_power", &settings.cheat[3] },
	{ "cheat_triple", &settings.cheat[4] }, { "cheat_shield", &settings.cheat[5] }, { "cheat_killer", &settings.cheat[6] },
	{ "reduce_flash", &settings.reduce_flash }, { "reduce_motion", &settings.reduce_motion }, { "more_voices", &settings.more_voices },
	{ "stereo", &settings.stereo }, { "bass", &settings.bass }, { "variety", &settings.variety },
	{ "fx_decals", &settings.fx_decals }, { "fx_shadows", &settings.fx_shadows }, { "fx_hitflash", &settings.fx_hitflash },
	{ "fx_gore", &settings.fx_gore }, { "fx_dynshadows", &settings.fx_dynshadows }, { "fx_roomglow", &settings.fx_roomglow },
	{ "fx_relief", &settings.fx_relief }, { "fx_crackle", &settings.fx_crackle }, { "fx_scores", &settings.fx_scores },
	{ "fx_treads", &settings.fx_treads }, { "fx_lava", &settings.fx_lava }, { "fx_sparkles", &settings.fx_sparkles },
	{ "fx_wallmarks", &settings.fx_wallmarks }, { "fx_casings", &settings.fx_casings }, { "shimmer", &settings.shimmer },
	{ "ao", &settings.ao }, { "aim16", &settings.aim16 }, { "swap_sticks", &settings.swap_sticks },
	{ "mouse_aim", &settings.mouse_aim }
};
#define NFLAGS (int)(sizeof flags / sizeof flags[0])

static void path(char *out, size_t size)
{
	snprintf(out, size, "%s%sopcarnage.ini", sys_datadir, sys_datadir[0] ? "/" : "");
}

static void clamp(int *v, int lo, int hi)
{
	if (*v < lo) *v = lo;
	if (*v > hi) *v = hi;
}

void settings_load(void)
{
	settings_defaults();
	char name[1100];
	path(name, sizeof name);
	FILE *f = fopen(name, "r");
	if (!f) return;
	char line[256];
	while (fgets(line, sizeof line, f))
	{
		char key[64];
		int v;
		if (sscanf(line, " %63[^= ] = %d", key, &v) != 2) continue;
		if (!strcmp(key, "display")) settings.display = v;
		else if (!strcmp(key, "fullscreen")) settings.fullscreen = v;
		else if (!strcmp(key, "widescreen")) settings.widescreen = v;
		else if (!strcmp(key, "hud")) settings.hud = v;
		else if (!strcmp(key, "volume")) settings.volume = v;
		else if (!strcmp(key, "touch_mode")) settings.touch_mode = v;
		else if (!strcmp(key, "touch_fire")) settings.touch_fire = v;
		else if (!strcmp(key, "refresh_hz")) settings.refresh_hz = v;
		else if (!strcmp(key, "touch_size")) settings.touch_size = v;
		else if (!strcmp(key, "touch_opacity")) settings.touch_opacity = v;
		else if (!strcmp(key, "screen_filter")) settings.screen_filter = v;
		else if (!strcmp(key, "bloom")) settings.bloom = v;
		else if (!strcmp(key, "color")) settings.color = v;
		else if (!strcmp(key, "brightness")) settings.brightness = v;
		else if (!strcmp(key, "reverb")) settings.reverb = v;
		else if (!strcmp(key, "impacts")) settings.impacts = v;
		else if (!strcmp(key, "fx_lighting")) settings.fx_lighting = v;
		else if (!strcmp(key, "aim_stick")) settings.aim_stick = v;
		else if (!strcmp(key, "dead_zone")) settings.dead_zone = v;
		else if (!strcmp(key, "left_sens")) settings.left_sens = v;
		else if (!strcmp(key, "right_sens")) settings.right_sens = v;
		else if (!strcmp(key, "fx_intensity")) settings.fx_intensity = v;
		else if (!strcmp(key, "music_volume")) settings.music_volume = v;
		else if (!strcmp(key, "fx_volume")) settings.fx_volume = v;
		else if (!strcmp(key, "voice_volume")) settings.voice_volume = v;
		else if (!strcmp(key, "gun_volume")) settings.gun_volume = v;
		else if (!strcmp(key, "explosion_volume")) settings.explosion_volume = v;
		else if (!strncmp(key, "map_", 4))
		{
			for (int i = 0; i < PAD_NREMAP; i++)
				if (!strcmp(key + 4, map_names[i])) settings.map[i] = v;
		}
		else
			for (int i = 0; i < NFLAGS; i++)
				if (!strcmp(key, flags[i].name)) *flags[i].value = v != 0;
	}
	fclose(f);
	clamp(&settings.display, 0, DISPLAY_COUNT - 1);
	clamp(&settings.fullscreen, 0, 1);
	clamp(&settings.widescreen, 0, WIDE_COUNT - 1);
	clamp(&settings.hud, 0, HUD_COUNT - 1);
	clamp(&settings.volume, 0, 100);
	clamp(&settings.touch_mode, 0, TOUCH_COUNT - 1);
	clamp(&settings.touch_fire, 0, TOUCH_FIRE_COUNT - 1);
	clamp(&settings.touch_size, 25, 300);
	clamp(&settings.touch_opacity, 0, 400);
	clamp(&settings.refresh_hz, 0, 1000);
	for (int i = 0; i < PAD_NREMAP; i++) clamp(&settings.map[i], 0, ACT_COUNT - 1);
	clamp(&settings.screen_filter, 0, FILTER_COUNT - 1);
	clamp(&settings.bloom, 0, BLOOM_COUNT - 1);
	clamp(&settings.color, 0, COLOR_COUNT - 1);
	clamp(&settings.brightness, 50, 150);
	clamp(&settings.reverb, 0, REVERB_COUNT - 1);
	clamp(&settings.impacts, 0, IMPACTS_COUNT - 1);
	clamp(&settings.fx_lighting, 0, LIGHT_COUNT - 1);
	clamp(&settings.aim_stick, 0, AIM_COUNT - 1);
	clamp(&settings.dead_zone, 10, 60);
	clamp(&settings.left_sens, 50, 200);
	clamp(&settings.right_sens, 50, 200);
	clamp(&settings.fx_intensity, 0, INTENSITY_COUNT - 1);
	clamp(&settings.music_volume, 0, 100);
	clamp(&settings.fx_volume, 0, 100);
	clamp(&settings.voice_volume, 0, 100);
	clamp(&settings.gun_volume, 0, 100);
	clamp(&settings.explosion_volume, 0, 100);
}

void settings_save(void)
{
	char name[1100];
	path(name, sizeof name);
	// written to a new file first: a phone can stop the app mid-write
	char temp[1110];
	snprintf(temp, sizeof temp, "%s.new", name);
	FILE *f = fopen(temp, "w");
	if (!f) return;
	fprintf(f, "display=%d\nfullscreen=%d\nwidescreen=%d\nhud=%d\nvolume=%d\n",
		settings.display, settings.fullscreen, settings.widescreen, settings.hud, settings.volume);
	fprintf(f, "touch_mode=%d\ntouch_fire=%d\ntouch_size=%d\ntouch_opacity=%d\nrefresh_hz=%d\n",
		settings.touch_mode, settings.touch_fire, settings.touch_size, settings.touch_opacity, settings.refresh_hz);
	for (int i = 0; i < PAD_NREMAP; i++) fprintf(f, "map_%s=%d\n", map_names[i], settings.map[i]);
	for (int i = 0; i < NFLAGS; i++) fprintf(f, "%s=%d\n", flags[i].name, *flags[i].value);
	fprintf(f, "screen_filter=%d\nbloom=%d\ncolor=%d\nbrightness=%d\nreverb=%d\nimpacts=%d\n",
		settings.screen_filter, settings.bloom, settings.color, settings.brightness, settings.reverb, settings.impacts);
	fprintf(f, "music_volume=%d\nfx_volume=%d\ngun_volume=%d\nexplosion_volume=%d\nvoice_volume=%d\n",
		settings.music_volume, settings.fx_volume, settings.gun_volume, settings.explosion_volume, settings.voice_volume);
	fprintf(f, "fx_lighting=%d\nfx_intensity=%d\naim_stick=%d\ndead_zone=%d\nleft_sens=%d\nright_sens=%d\n",
		settings.fx_lighting, settings.fx_intensity, settings.aim_stick, settings.dead_zone,
		settings.left_sens, settings.right_sens);
	int ok = fflush(f) == 0 && !ferror(f);
	fclose(f);
	if (!ok) { remove(temp); return; }
#ifdef _WIN32
	remove(name);   // rename doesn't replace on Windows
#endif
	rename(temp, name);
}
