// menu.cpp -- see menu.h.

#include "gl_api.h"
#include "menu.h"
#include "draw2d.h"
#include "plat.h"
#include "sys.h"
#include "settings.h"
#include "version.h"
#include <stdio.h>
#include <math.h>

enum { PAGE_MAIN, PAGE_REMAP, PAGE_EFFECTS, PAGE_PICTURE, PAGE_ACCESS, PAGE_SOUND, PAGE_CONTROLS, PAGE_MORE, PAGE_CHEATS, PAGE_ABOUT };

struct item
{
	const char *label;
	int *value;              // choice rows: the setting, NULL for actions
	const char *const *names; // choice names, or NULL for numbers
	int count, step, first;  // number choices: count values from first by step
	int action;              // what an action row does
	int disabled;
	int text;                // a line of text (About), not a row to pick
};

enum { DO_RESUME = 1, DO_REMAP, DO_QUIT, DO_RESET, DO_BACK, DO_EFFECTS, DO_ALL_ON, DO_ALL_OFF, DO_PICTURE, DO_ACCESS, DO_SOUND, DO_CONTROLS, DO_MORE, DO_CHEATS, DO_SHARELOG, DO_ABOUT };

static int open_state, page, selected;
static int changed, quit;
static item items[24];
static int nitems;

static const char *const display_names[] = { "Default", "Stretch", "Integer" };
static const char *const wide_names[] = { "Off", "16:9", "Full" };
static const char *const hud_names[] = { "Default", "Minimal" };
static const char *const intensity_names[] = { "Normal", "Carnage" };
static const char *const aim_names[] = { "Off", "Aim and fire", "Aim" };
static const char *const aimdir_names[] = { "8", "16" };
static const char *const light_names[] = { "Off", "On", "Dark" };
static const char *const impact_names[] = { "Off", "On", "Carnage" };
static const char *const reverb_names[] = { "Off", "Low", "Medium", "High" };
static const char *const onoff_names[] = { "Off", "On" };
static const char *const touch_names[] = { "Auto", "Always", "Off" };
static const char *const touch_fire_names[] = { "Default", "Aim stick" };
static const char *const filter_names[] = { "Off", "LCD", "CRT", "CRT curved", "Scanlines", "Smooth (xBR)" };
static const char *const bloom_names[] = { "Off", "Low", "Medium", "High", "Very high" };
static const char *const color_names[] = { "Default", "Vivid", "Warm", "Cool", "Cinematic", "Muted", "By sector" };
static const char *const action_names[] = { "None", "Fire", "Esc", "Bomb", "Weapon", "Pause" };
static const char *const button_names[] = { "A", "B", "X", "Y", "L1", "R1", "L2", "R2", "L3", "R3", "Start" };
static const char *const start_names[] = { "Menu" };
static int dummy_start;

static int share_log;   // Share log picked (Android)

// Screen rate (Android): Default, then the rates this screen can run at
static int rates[8], nrates, rate_index;
static char rate_text[8][16];
static const char *rate_names[9] = { "Default" };

void menu_set_refresh_rates(const int *hz, int n)
{
	nrates = n > 8 ? 8 : n;
	for (int i = 0; i < nrates; i++)
	{
		rates[i] = hz[i];
		snprintf(rate_text[i], sizeof rate_text[i], "%d Hz", hz[i]);
		rate_names[i + 1] = rate_text[i];
	}
}

static item *add(const char *label)
{
	if (nitems == (int)(sizeof items / sizeof items[0])) nitems--;   // never past the end
	item *it = &items[nitems++];
	memset(it, 0, sizeof *it);
	it->label = label;
	return it;
}

static void action(const char *label, int what)
{
	add(label)->action = what;
}

static void text(const char *line)
{
	item *it = add(line);
	it->text = it->disabled = 1;
}

static void choice(const char *label, int *value, const char *const *names, int count)
{
	item *it = add(label);
	it->value = value;
	it->names = names;
	it->count = count;
}

static void number(const char *label, int *value, int first, int step, int count)
{
	item *it = add(label);
	it->value = value;
	it->first = first;
	it->step = step;
	it->count = count;
}

static void build(void)
{
	nitems = 0;
	if (page == PAGE_MAIN)
	{
		action("Resume", DO_RESUME);
		choice("Display", &settings.display, display_names, DISPLAY_COUNT);
		choice("Widescreen", &settings.widescreen, wide_names, WIDE_COUNT);
		choice("HUD", &settings.hud, hud_names, HUD_COUNT);
#ifndef __ANDROID__
		choice("Full screen", &settings.fullscreen, onoff_names, 2);
#endif
		choice("Skip waits", &settings.skip_waits, onoff_names, 2);
		choice("Level select", &settings.level_select, onoff_names, 2);
#ifdef __ANDROID__
		choice("Touch controls", &settings.touch_mode, touch_names, TOUCH_COUNT);
		choice("Touch fire", &settings.touch_fire, touch_fire_names, TOUCH_FIRE_COUNT);
		number("Touch size", &settings.touch_size, 50, 10, 16);
		number("Touch opacity", &settings.touch_opacity, 25, 25, 8);
		if (nrates > 1)
		{
			rate_index = 0;
			for (int i = 0; i < nrates; i++)
				if (rates[i] == settings.refresh_hz) rate_index = i + 1;
			choice("Screen rate", &rate_index, rate_names, nrates + 1);
		}
#endif
		action("Sound", DO_SOUND);
		action("Picture", DO_PICTURE);
		action("Effects", DO_EFFECTS);
		action("Accessibility", DO_ACCESS);
		action("Controls", DO_CONTROLS);
		action("Cheats", DO_CHEATS);
		action("About", DO_ABOUT);
#ifdef __ANDROID__
		action("Share log", DO_SHARELOG);
#endif
		action("Quit", DO_QUIT);
	}
	else if (page == PAGE_PICTURE)
	{
		choice("Screen filter", &settings.screen_filter, filter_names, FILTER_COUNT);
		choice("Color", &settings.color, color_names, COLOR_COUNT);
		number("Brightness", &settings.brightness, 50, 10, 11);
		action("Back", DO_BACK);
	}
	else if (page == PAGE_SOUND)
	{
		number("Volume", &settings.volume, 0, 10, 11);
		number("Music", &settings.music_volume, 0, 10, 11);
		number("Sound effects", &settings.fx_volume, 0, 10, 11);
		number("Gunfire", &settings.gun_volume, 0, 10, 11);
		number("Explosions", &settings.explosion_volume, 0, 10, 11);
		number("Voices", &settings.voice_volume, 0, 10, 11);
		choice("More channels", &settings.more_voices, onoff_names, 2);
		choice("Stereo", &settings.stereo, onoff_names, 2);
		choice("Reverb", &settings.reverb, reverb_names, REVERB_COUNT);
		choice("Bass boost", &settings.bass, onoff_names, 2);
		choice("Sound variety", &settings.variety, onoff_names, 2);
		choice("Heavy impacts", &settings.impacts, impact_names, IMPACTS_COUNT);
		action("Back", DO_BACK);
	}
	else if (page == PAGE_MORE)
	{
		// marks left behind
		choice("Scorch and blood", &settings.fx_decals, onoff_names, 2);
		choice("Wall marks", &settings.fx_wallmarks, onoff_names, 2);
		choice("Shell casings", &settings.fx_casings, onoff_names, 2);
		choice("Tread marks", &settings.fx_treads, onoff_names, 2);
		// little extras
		choice("Score popups", &settings.fx_scores, onoff_names, 2);
		choice("Electric crackle", &settings.fx_crackle, onoff_names, 2);
		choice("Lava bubbles", &settings.fx_lava, onoff_names, 2);
		choice("Sparkles", &settings.fx_sparkles, onoff_names, 2);
		action("Back", DO_BACK);
	}
	else if (page == PAGE_ABOUT)
	{
		text("Operation Carnage");
		text("Version " CARNAGE_VERSION);
		text("By wootbeer");
		text("github.com/wootbeer");
		text("");
		text("Original game by Robert and");
		text("Patrick Maidorn, Midnight Synergy");
		text("Screen filters by Gigaherz,");
		text("Timothy Lottes and Hyllian");
		text("Source: wootbeer/opcarnagedecomp");
		action("Back", DO_BACK);
	}
	else if (page == PAGE_CHEATS)
	{
		choice("God mode", &settings.cheat[0], onoff_names, 2);
		choice("Unlimited ammo", &settings.cheat[1], onoff_names, 2);
		choice("Unlimited bombs", &settings.cheat[2], onoff_names, 2);
		choice("Always power weapons", &settings.cheat[3], onoff_names, 2);
		choice("Always triple", &settings.cheat[4], onoff_names, 2);
		choice("Always shield", &settings.cheat[5], onoff_names, 2);
		choice("Always killer", &settings.cheat[6], onoff_names, 2);
		action("Back", DO_BACK);
	}
	else if (page == PAGE_CONTROLS)
	{
		choice("Right stick", &settings.aim_stick, aim_names, AIM_COUNT);
		choice("Aim directions", &settings.aim16, aimdir_names, 2);
		choice("Swap sticks", &settings.swap_sticks, onoff_names, 2);
		number("Stick dead zone", &settings.dead_zone, 10, 5, 11);
		number("Left stick sensitivity", &settings.left_sens, 50, 10, 16);
		number("Right stick sensitivity", &settings.right_sens, 50, 10, 16);
#ifndef __ANDROID__
		choice("Mouse aim", &settings.mouse_aim, onoff_names, 2);
#endif
		action("Remap Gamepad", DO_REMAP);
		action("Back", DO_BACK);
	}
	else if (page == PAGE_ACCESS)
	{
		choice("Reduce flashing", &settings.reduce_flash, onoff_names, 2);
		choice("Reduce motion", &settings.reduce_motion, onoff_names, 2);
		action("Back", DO_BACK);
	}
	else if (page == PAGE_EFFECTS)
	{
		choice("Intensity", &settings.fx_intensity, intensity_names, INTENSITY_COUNT);
		// feel
		choice("Screen shake", &settings.fx_shake, onoff_names, 2);
		choice("Rumble", &settings.rumble, onoff_names, 2);
		choice("Damage flash", &settings.fx_damage, onoff_names, 2);
		choice("Hit flash", &settings.fx_hitflash, onoff_names, 2);
		// shots and blasts
		choice("Muzzle flash", &settings.fx_muzzle, onoff_names, 2);
		choice("Sparks", &settings.fx_sparks, onoff_names, 2);
		choice("Explosions", &settings.fx_explosions, onoff_names, 2);
		choice("Gore and debris", &settings.fx_gore, onoff_names, 2);
		// light and shade
		choice("Lighting", &settings.fx_lighting, light_names, LIGHT_COUNT);
		choice("Shadows", &settings.fx_shadows, onoff_names, 2);
		choice("Moving shadows", &settings.fx_dynshadows, onoff_names, 2);
		choice("Ambient occlusion", &settings.ao, onoff_names, 2);
		choice("Surface relief", &settings.fx_relief, onoff_names, 2);
		choice("Bloom", &settings.bloom, bloom_names, BLOOM_COUNT);
		choice("Lava glow", &settings.fx_roomglow, onoff_names, 2);
		choice("Heat shimmer", &settings.shimmer, onoff_names, 2);
		action("More effects", DO_MORE);
		action("All On", DO_ALL_ON);
		action("All Off", DO_ALL_OFF);
		action("Back", DO_BACK);
	}
	else
	{
		for (int i = 0; i < PAD_NREMAP; i++)
			choice(button_names[i], &settings.map[i], action_names, ACT_COUNT);
		item *start = add("Select");
		start->value = &dummy_start;
		start->names = start_names;
		start->count = 1;
		start->disabled = 1;
		action("Reset to Default", DO_RESET);
		action("Back", DO_BACK);
	}
	(void)touch_names;
	(void)touch_fire_names;
}

// the index of a number row's current value
static int number_index(const item *it)
{
	int i = (*it->value - it->first + it->step / 2) / it->step;
	return i < 0 ? 0 : i >= it->count ? it->count - 1 : i;
}

static void value_text(const item *it, char *out, size_t size)
{
	if (it->names) snprintf(out, size, "%s", it->names[*it->value]);
	else snprintf(out, size, "%d%%", it->first + number_index(it) * it->step);
}

int menu_is_open(void) { return open_state; }

void menu_open(void)
{
	open_state = 1;
	page = PAGE_MAIN;
	selected = 0;
	build();
}

void menu_close(void)
{
	open_state = 0;
}

int menu_changed(void)
{
	int c = changed;
	changed = 0;
	return c;
}

int menu_share_log(void)
{
	int s = share_log;
	share_log = 0;
	return s;
}

int menu_quit(void)
{
	int q = quit;
	quit = 0;
	return q;
}

static void set_page(int p)
{
	page = p;
	build();
	for (selected = 0; selected < nitems - 1 && items[selected].disabled; selected++)
		;   // the first row that can be picked
}

// Back a page, to the row that opened the one left
static void go_back(void)
{
	static const int opened_by[] = { 0, DO_REMAP, DO_EFFECTS, DO_PICTURE, DO_ACCESS, DO_SOUND, DO_CONTROLS, DO_MORE, DO_CHEATS, DO_ABOUT };
	int from = page;
	set_page(from == PAGE_REMAP ? PAGE_CONTROLS : from == PAGE_MORE ? PAGE_EFFECTS : PAGE_MAIN);
	for (int i = 0; i < nitems; i++)
		if (items[i].action == opened_by[from]) selected = i;
}

static void adjust(item *it, int by)
{
	if (!it->value || it->disabled) return;
	if (it->names) *it->value = (*it->value + by + it->count) % it->count;
	else
	{
		int i = number_index(it) + by;
		if (i < 0 || i >= it->count) return;   // numbers stop at the ends
		*it->value = it->first + i * it->step;
	}
	if (it->value == &rate_index) settings.refresh_hz = rate_index ? rates[rate_index - 1] : 0;
	changed = 1;
	settings_save();
}

static void activate(item *it)
{
	if (it->disabled) return;
	if (it->value) { adjust(it, 1); return; }
	switch (it->action)
	{
	case DO_RESUME: menu_close(); break;
	case DO_REMAP: set_page(PAGE_REMAP); break;
	case DO_QUIT: quit = 1; break;
	case DO_RESET:
		for (int i = 0; i < PAD_NREMAP; i++) settings.map[i] = default_map[i];
		changed = 1;
		settings_save();
		break;
	case DO_BACK: go_back(); break;
	case DO_EFFECTS: set_page(PAGE_EFFECTS); break;
	case DO_PICTURE: set_page(PAGE_PICTURE); break;
	case DO_ACCESS: set_page(PAGE_ACCESS); break;
	case DO_SOUND: set_page(PAGE_SOUND); break;
	case DO_CONTROLS: set_page(PAGE_CONTROLS); break;
	case DO_MORE: set_page(PAGE_MORE); break;
	case DO_CHEATS: set_page(PAGE_CHEATS); break;
	case DO_SHARELOG: share_log = 1; break;
	case DO_ABOUT: set_page(PAGE_ABOUT); break;
	case DO_ALL_ON:
	case DO_ALL_OFF:
		settings.fx_muzzle = settings.fx_sparks = settings.fx_explosions = settings.fx_shake =
			settings.fx_damage = settings.rumble = settings.fx_decals = settings.fx_shadows =
			settings.fx_lighting = settings.fx_hitflash = settings.fx_gore = settings.fx_crackle =
			settings.fx_dynshadows = settings.fx_roomglow = settings.fx_relief =
			settings.fx_scores = settings.fx_treads = settings.fx_lava = settings.fx_sparkles =
			settings.fx_wallmarks = settings.fx_casings = settings.shimmer = settings.ao = it->action == DO_ALL_ON;
		settings.bloom = it->action == DO_ALL_ON ? BLOOM_MEDIUM : BLOOM_OFF;
		changed = 1;
		settings_save();
		break;
	}
}

static void move(int by)
{
	for (int n = 0; n < nitems; n++)
	{
		selected = (selected + by + nitems) % nitems;
		if (!items[selected].disabled) break;
	}
}

void menu_key(int key)
{
	if (!open_state) return;
	switch (key)
	{
	case MENU_UP: move(-1); break;
	case MENU_DOWN: move(1); break;
	case MENU_LEFT: adjust(&items[selected], -1); break;
	case MENU_RIGHT: adjust(&items[selected], 1); break;
	case MENU_OK: activate(&items[selected]); break;
	case MENU_BACK:
		if (page != PAGE_MAIN) go_back();
		else menu_close();
		break;
	case MENU_CLOSE: menu_close(); break;
	}
}

// ---- gamepad: presses, and held directions repeating ----

void menu_pad(unsigned buttons, float lx, float ly)
{
	static unsigned last = ~0u;   // ignore whatever is held when the menu opens
	static int held_dir = -1;
	static uint64_t next_repeat;

	if (!open_state) { last = ~0u; held_dir = -1; return; }
	unsigned b = buttons;
	if (ly < -0.5f) b |= PAD_BIT(PAD_UP);
	if (ly > 0.5f) b |= PAD_BIT(PAD_DOWN);
	if (lx < -0.5f) b |= PAD_BIT(PAD_LEFT);
	if (lx > 0.5f) b |= PAD_BIT(PAD_RIGHT);
	if (last == ~0u) last = b;
	unsigned pressed = b & ~last;
	last = b;

	if (pressed & (PAD_BIT(PAD_A) | PAD_BIT(PAD_START))) menu_key(MENU_OK);
	if (pressed & PAD_BIT(PAD_B)) menu_key(MENU_BACK);
	if (pressed & PAD_BIT(PAD_SELECT)) menu_key(MENU_CLOSE);

	static const int dirs[4][2] = { { PAD_UP, MENU_UP }, { PAD_DOWN, MENU_DOWN },
		{ PAD_LEFT, MENU_LEFT }, { PAD_RIGHT, MENU_RIGHT } };
	uint64_t now = plat_ticks_us();
	int dir = -1;
	for (int i = 0; i < 4; i++)
		if (b & PAD_BIT(dirs[i][0])) { dir = i; break; }
	if (dir < 0) held_dir = -1;
	else if (dir != held_dir)
	{
		held_dir = dir;
		next_repeat = now + 400000;
		menu_key(dirs[dir][1]);
	}
	else if (now >= next_repeat)
	{
		next_repeat = now + 120000;
		menu_key(dirs[dir][1]);
	}
}

// ---- layout, drawing and touch ----

struct layout
{
	float scale, x0, x1, top, row_h;
};

static layout get_layout(int w, int h)
{
	layout l;
	l.scale = floorf(h / 360.0f);
	if (l.scale < 1) l.scale = 1;
	// rows close up a little, or the text gets smaller, so a long page fits
	float avail = h * 0.94f / (nitems + 2.5f);
	for (;;)
	{
		l.row_h = 16 * l.scale * 1.6f;
		if (l.row_h > avail) l.row_h = avail;
		if (l.row_h >= 16 * l.scale * 1.15f || l.scale <= 1) break;
		l.scale--;
	}
	float width = 38 * 8 * l.scale;
	if (width > w * 0.95f) width = w * 0.95f;
	l.x0 = (w - width) / 2;
	l.x1 = l.x0 + width;
	float height = (nitems + 2) * l.row_h;
	l.top = (h - height) / 2 + 2 * l.row_h;
	if (l.top < 2 * l.row_h) l.top = 2 * l.row_h;
	return l;
}

static int last_w = 1280, last_h = 720;

void menu_draw(int w, int h)
{
	if (!open_state) return;
	last_w = w;
	last_h = h;
	layout l = get_layout(w, h);
	draw2d_begin(w, h);
	draw2d_box(w / 2.0f, h / 2.0f, w / 2.0f + 2, h / 2.0f + 2, 0, 0, 0, 0, 0.6f);
	// the panel, from the title to the last row
	float ptop = l.top - 2.2f * l.row_h, pbottom = l.top + (nitems + 0.4f) * l.row_h;
	draw2d_box((l.x0 + l.x1) / 2, (ptop + pbottom) / 2, (l.x1 - l.x0) / 2 + 8 * l.scale,
		(pbottom - ptop) / 2, 8 * l.scale, 0.05f, 0.05f, 0.07f, 0.85f);
	draw2d_text(page == PAGE_MAIN ? "SETTINGS" : page == PAGE_EFFECTS ? "EFFECTS" : page == PAGE_PICTURE ? "PICTURE"
		: page == PAGE_ACCESS ? "ACCESSIBILITY" : page == PAGE_SOUND ? "SOUND" : page == PAGE_CONTROLS ? "CONTROLS" : page == PAGE_MORE ? "MORE EFFECTS" : page == PAGE_CHEATS ? "CHEATS" : page == PAGE_ABOUT ? "ABOUT" : "REMAP GAMEPAD", w / 2.0f, l.top - 1.3f * l.row_h,
		l.scale + 1, 0, 1, 0.85f, 0.4f, 1);
	float pad = 8 * l.scale;
	for (int i = 0; i < nitems; i++)
	{
		const item *it = &items[i];
		float y = l.top + (i + 0.5f) * l.row_h;
		if (i == selected)
			draw2d_box((l.x0 + l.x1) / 2, y, (l.x1 - l.x0) / 2, l.row_h / 2 - 1, 4 * l.scale, 1, 1, 1, 0.18f);
		float c = it->disabled && !it->text ? 0.5f : 1;
		if (it->value)
		{
			char v[32], shown[48];
			value_text(it, v, sizeof v);
			snprintf(shown, sizeof shown, it->disabled ? "%s" : "< %s >", v);
			draw2d_text(it->label, l.x0 + pad, y, l.scale, -1, c, c, c, 1);
			draw2d_text(shown, l.x1 - pad, y, l.scale, 1, c, c * 0.9f, c * 0.6f, 1);
		}
		else draw2d_text(it->label, (l.x0 + l.x1) / 2, y, l.scale, 0, c, c, c, 1);
	}
	draw2d_end();
}

void menu_touch(int action, float x, float y)
{
	static int down_row = -1;
	if (!open_state) return;
	layout l = get_layout(last_w, last_h);
	int row = -1;
	if (x >= l.x0 && x <= l.x1 && y >= l.top) row = (int)((y - l.top) / l.row_h);
	if (row >= nitems) row = -1;
	if (action == 0)
	{
		down_row = row;
		if (row >= 0 && !items[row].disabled) selected = row;
	}
	else if (action == 1)
	{
		if (row >= 0 && row == down_row && !items[row].disabled)
		{
			item *it = &items[row];
			// on a choice, the left half of the value steps back
			if (it->value && x < l.x1 - (l.x1 - l.x0) / 4) adjust(it, x > (l.x0 + l.x1) / 2 ? -1 : 1);
			else activate(it);
		}
		down_row = -1;
	}
}
