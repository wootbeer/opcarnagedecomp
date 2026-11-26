// main.cpp -- the PC shell on SDL2 and OpenGL. The decompiled game runs on its
// own thread, exactly as the DOS program did; this thread plays the part of
// the PC: it shows VGA memory through the palette (render.cpp), turns key
// presses into scan codes for the keyboard interrupt, and maps gamepads onto
// keys. It also runs the port's settings menu (menu.cpp).

#include "gl_api.h"
#include "sys.h"
#include "settings.h"
#include "render.h"
#include "menu.h"
#include "effects.h"
#include "plat.h"
#include "CARNAGE.H"
#include <SDL.h>
#include <stdio.h>

int carnage_main(int argc, char *argv[]);

static SDL_Window *window;
static SDL_GLContext glcontext;
static volatile int game_finished;

// ---- keyboard: SDL scancodes to PC set 1 (E0-prefixed keys + 0x100) -----

static int pc_scancode(SDL_Scancode s)
{
	if (s >= SDL_SCANCODE_A && s <= SDL_SCANCODE_Z)
	{
		static const unsigned char letters[26] = {
			0x1E, 0x30, 0x2E, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17, 0x24, 0x25, 0x26, 0x32,
			0x31, 0x18, 0x19, 0x10, 0x13, 0x1F, 0x14, 0x16, 0x2F, 0x11, 0x2D, 0x15, 0x2C };
		return letters[s - SDL_SCANCODE_A];
	}
	if (s >= SDL_SCANCODE_1 && s <= SDL_SCANCODE_0) return 0x02 + (s - SDL_SCANCODE_1);
	if (s >= SDL_SCANCODE_F1 && s <= SDL_SCANCODE_F10) return 0x3B + (s - SDL_SCANCODE_F1);
	switch (s)
	{
	case SDL_SCANCODE_ESCAPE: return 0x01;
	case SDL_SCANCODE_MINUS: return 0x0C;
	case SDL_SCANCODE_EQUALS: return 0x0D;
	case SDL_SCANCODE_BACKSPACE: return 0x0E;
	case SDL_SCANCODE_TAB: return 0x0F;
	case SDL_SCANCODE_LEFTBRACKET: return 0x1A;
	case SDL_SCANCODE_RIGHTBRACKET: return 0x1B;
	case SDL_SCANCODE_RETURN: return 0x1C;
	case SDL_SCANCODE_LCTRL: return 0x1D;
	case SDL_SCANCODE_SEMICOLON: return 0x27;
	case SDL_SCANCODE_APOSTROPHE: return 0x28;
	case SDL_SCANCODE_GRAVE: return 0x29;
	case SDL_SCANCODE_LSHIFT: return 0x2A;
	case SDL_SCANCODE_BACKSLASH: return 0x2B;
	case SDL_SCANCODE_COMMA: return 0x33;
	case SDL_SCANCODE_PERIOD: return 0x34;
	case SDL_SCANCODE_SLASH: return 0x35;
	case SDL_SCANCODE_RSHIFT: return 0x36;
	case SDL_SCANCODE_KP_MULTIPLY: return 0x37;
	case SDL_SCANCODE_LALT: return 0x38;
	case SDL_SCANCODE_SPACE: return 0x39;
	case SDL_SCANCODE_CAPSLOCK: return 0x3A;
	case SDL_SCANCODE_KP_7: return 0x47;
	case SDL_SCANCODE_KP_8: return 0x48;
	case SDL_SCANCODE_KP_9: return 0x49;
	case SDL_SCANCODE_KP_MINUS: return 0x4A;
	case SDL_SCANCODE_KP_4: return 0x4B;
	case SDL_SCANCODE_KP_5: return 0x4C;
	case SDL_SCANCODE_KP_6: return 0x4D;
	case SDL_SCANCODE_KP_PLUS: return 0x4E;
	case SDL_SCANCODE_KP_1: return 0x4F;
	case SDL_SCANCODE_KP_2: return 0x50;
	case SDL_SCANCODE_KP_3: return 0x51;
	case SDL_SCANCODE_KP_0: return 0x52;
	case SDL_SCANCODE_KP_PERIOD: return 0x53;
	case SDL_SCANCODE_KP_ENTER: return 0x11C;
	case SDL_SCANCODE_RCTRL: return 0x11D;
	case SDL_SCANCODE_KP_DIVIDE: return 0x135;
	case SDL_SCANCODE_RALT: return 0x138;
	case SDL_SCANCODE_HOME: return 0x147;
	case SDL_SCANCODE_UP: return 0x148;
	case SDL_SCANCODE_PAGEUP: return 0x149;
	case SDL_SCANCODE_LEFT: return 0x14B;
	case SDL_SCANCODE_RIGHT: return 0x14D;
	case SDL_SCANCODE_END: return 0x14F;
	case SDL_SCANCODE_DOWN: return 0x150;
	case SDL_SCANCODE_PAGEDOWN: return 0x151;
	case SDL_SCANCODE_INSERT: return 0x152;
	case SDL_SCANCODE_DELETE: return 0x153;
	default: return 0;
	}
}


// ---- gamepads: mapped onto the game's keys by sys_pad_update ------------

static SDL_GameController *pad;

static float axis(SDL_GameControllerAxis a)
{
	return SDL_GameControllerGetAxis(pad, a) / 32768.0f;
}

static void read_pad(sys_pad *p)
{
	static const struct { SDL_GameControllerButton b; int pad; } map[] = {
		{ SDL_CONTROLLER_BUTTON_A, PAD_A }, { SDL_CONTROLLER_BUTTON_B, PAD_B },
		{ SDL_CONTROLLER_BUTTON_X, PAD_X }, { SDL_CONTROLLER_BUTTON_Y, PAD_Y },
		{ SDL_CONTROLLER_BUTTON_LEFTSHOULDER, PAD_L1 }, { SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, PAD_R1 },
		{ SDL_CONTROLLER_BUTTON_LEFTSTICK, PAD_L3 }, { SDL_CONTROLLER_BUTTON_RIGHTSTICK, PAD_R3 },
		{ SDL_CONTROLLER_BUTTON_BACK, PAD_SELECT }, { SDL_CONTROLLER_BUTTON_START, PAD_START },
		{ SDL_CONTROLLER_BUTTON_DPAD_UP, PAD_UP }, { SDL_CONTROLLER_BUTTON_DPAD_DOWN, PAD_DOWN },
		{ SDL_CONTROLLER_BUTTON_DPAD_LEFT, PAD_LEFT }, { SDL_CONTROLLER_BUTTON_DPAD_RIGHT, PAD_RIGHT } };
	memset(p, 0, sizeof *p);
	if (!pad) return;
	for (unsigned i = 0; i < sizeof map / sizeof map[0]; i++)
		if (SDL_GameControllerGetButton(pad, map[i].b)) p->buttons |= PAD_BIT(map[i].pad);
	p->lx = axis(SDL_CONTROLLER_AXIS_LEFTX);
	p->ly = axis(SDL_CONTROLLER_AXIS_LEFTY);
	p->rx = axis(SDL_CONTROLLER_AXIS_RIGHTX);
	p->ry = axis(SDL_CONTROLLER_AXIS_RIGHTY);
	p->lt = axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT);
	p->rt = axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT);
}

// ---- menu ------------------------------------------------------------------

static int fullscreen_now = -1;

static void apply_settings(void)
{
	if (settings.fullscreen != fullscreen_now)
	{
		fullscreen_now = settings.fullscreen;
		SDL_SetWindowFullscreen(window, fullscreen_now ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
	}
	SDL_ShowCursor(fullscreen_now && !menu_is_open() && !settings.mouse_aim ? SDL_DISABLE : SDL_ENABLE);
}

// Mouse aim (Controls, PC): in the rooms, aim from the player toward the
// pointer; the left button fires, the right button drops a bomb
static void mouse_aim(int w, int h, float scale)
{
	static int bomb_held;
	int mx, my;
	Uint32 b = SDL_GetMouseState(&mx, &my);
	int on = settings.mouse_aim && !menu_is_open() && sys_videomode == 0x13 && sys_playfield_on
		&& (SDL_GetWindowFlags(window) & SDL_WINDOW_MOUSE_FOCUS);
	if (!on)
	{
		sys_mouse_aim(0, 0, 0);
		b = 0;
	}
	else
	{
		int x, y, vw, vh;
		render_rect(w, h, &x, &y, &vw, &vh);
		float gx = (mx * scale - x) * 320.0f / vw, gy = (my * scale - y) * 200.0f / vh;
		float dx = gx - (sd[0][9] + sd[0][2] / 2.0f), dy = gy - (sd[0][10] + sd[0][3] / 2.0f);
		if (dx == 0 && dy == 0) dx = 0.01f;
		sys_mouse_aim(dx, dy, (b & SDL_BUTTON(SDL_BUTTON_LEFT)) != 0);
	}
	int bomb = (b & SDL_BUTTON(SDL_BUTTON_RIGHT)) != 0;
	if (bomb != bomb_held) { bomb_held = bomb; sys_send_key(0x39, bomb); }
}

static void set_menu(int open)
{
	if (open) menu_open();
	else menu_close();
}

// the game waits while the menu is open
static void update_hold(void)
{
	static int held = -1;
	int hold = menu_is_open();
	if (hold != held)
	{
		held = hold;
		sys_hold = hold;
		plat_audio_pause(hold);
		apply_settings();
	}
}

static int menu_key_for(SDL_Scancode s)
{
	switch (s)
	{
	case SDL_SCANCODE_UP: return MENU_UP;
	case SDL_SCANCODE_DOWN: return MENU_DOWN;
	case SDL_SCANCODE_LEFT: return MENU_LEFT;
	case SDL_SCANCODE_RIGHT: return MENU_RIGHT;
	case SDL_SCANCODE_RETURN: case SDL_SCANCODE_KP_ENTER: case SDL_SCANCODE_SPACE: return MENU_OK;
	case SDL_SCANCODE_ESCAPE: case SDL_SCANCODE_BACKSPACE: return MENU_BACK;
	case SDL_SCANCODE_F10: return MENU_CLOSE;
	default: return -1;
	}
}

// ---- test hooks (environment variables, for automated runs) -------------
//
// CARNAGE_SCRIPT  "ms:index:d|u ..."  press (d) / release (u) keybstatus index
//                 (hex, E0 keys +80) at a time after start
// CARNAGE_SHOTS   "ms ms ..."  save the game screen as shot-<ms>.bmp
// CARNAGE_WINSHOTS "ms ms ..." save the whole window as win-<ms>.bmp
// CARNAGE_MENU    "ms:key ..."  menu keys at a time (o open, u d l r, k ok, b back)
// CARNAGE_QUIT    ms   exit
// CARNAGE_WINDOW  "WxH" window size
// CARNAGE_AIM     "from to dx dy fire" aim like the mouse between two times
// CARNAGE_PAD     "ms:buttons ..." gamepad buttons (hex PAD_BIT mask) from each time on

static void save_bmp(const char *name, const uint32_t *argb, int w, int h)
{
	SDL_Surface *s = SDL_CreateRGBSurfaceWithFormatFrom((void *)argb, w, h, 32, w * 4, SDL_PIXELFORMAT_ARGB8888);
	if (s) { SDL_SaveBMP(s, name); SDL_FreeSurface(s); }
}

static void save_shot(Uint32 ms)
{
	static uint32_t pix[640 * 400];
	char name[64];
	snprintf(name, sizeof name, "shot-%06u.bmp", (unsigned)ms);
	if (sys_videomode == 0x13)
	{
		sys_draw_graphics(pix, 320, SYS_ARGB);
		save_bmp(name, pix, 320, 200);
		snprintf(name, sizeof name, "shot-%06u.raw", (unsigned)ms);   // the 8-bit page, for checking colours
		if (FILE *f = fopen(name, "wb")) { fwrite(sys_vram, 1, 64000, f); fclose(f); }
	}
	else
	{
		sys_draw_text(pix, 640, SYS_ARGB);
		save_bmp(name, pix, 640, 400);
	}
}

static void save_window(Uint32 ms, int w, int h)
{
	uint32_t *rgba = (uint32_t *)malloc((size_t)w * h * 4), *argb = (uint32_t *)malloc((size_t)w * h * 4);
	glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
	for (int y = 0; y < h; y++)
		for (int x = 0; x < w; x++)
		{
			uint32_t p = rgba[(h - 1 - y) * w + x];   // bytes R,G,B,A
			argb[y * w + x] = 0xFF000000u | (p & 0xFF) << 16 | (p & 0xFF00) | (p >> 16 & 0xFF);
		}
	char name[64];
	snprintf(name, sizeof name, "win-%06u.bmp", (unsigned)ms);
	save_bmp(name, argb, w, h);
	free(rgba);
	free(argb);
}

static void test_hooks(Uint32 start, int w, int h)
{
	static const char *script = getenv("CARNAGE_SCRIPT");
	static const char *shots = getenv("CARNAGE_SHOTS");
	static const char *winshots = getenv("CARNAGE_WINSHOTS");
	static const char *menu = getenv("CARNAGE_MENU");
	static const char *quit = getenv("CARNAGE_QUIT");
	Uint32 now = SDL_GetTicks() - start;
	while (script && *script)
	{
		unsigned ms, index; char ud; int n = 0;
		if (sscanf(script, " %u:%x:%c%n", &ms, &index, &ud, &n) != 3) { script = 0; break; }
		if (ms > now) break;
		sys_send_key(index, ud == 'd');
		if (ud == 'd') sys_skip_press();
		script += n;
	}
	while (menu && *menu)
	{
		unsigned ms; char k; int n = 0;
		if (sscanf(menu, " %u:%c%n", &ms, &k, &n) != 2) { menu = 0; break; }
		if (ms > now) break;
		switch (k)
		{
		case 'o': set_menu(1); break;
		case 'u': menu_key(MENU_UP); break;
		case 'd': menu_key(MENU_DOWN); break;
		case 'l': menu_key(MENU_LEFT); break;
		case 'r': menu_key(MENU_RIGHT); break;
		case 'k': menu_key(MENU_OK); break;
		case 'b': menu_key(MENU_BACK); break;
		}
		menu += n;
	}
	while (shots && *shots)
	{
		unsigned ms; int n = 0;
		if (sscanf(shots, " %u%n", &ms, &n) != 1) { shots = 0; break; }
		if (ms > now) break;
		save_shot(ms);
		shots += n;
	}
	while (winshots && *winshots)
	{
		unsigned ms; int n = 0;
		if (sscanf(winshots, " %u%n", &ms, &n) != 1) { winshots = 0; break; }
		if (ms > now) break;
		save_window(ms, w, h);
		winshots += n;
	}
	static const char *aim = getenv("CARNAGE_AIM");
	if (aim)
	{
		// "from to dx dy fire": aim (like the mouse) between two times
		unsigned from, to; float dx, dy; int fire;
		if (sscanf(aim, "%u %u %f %f %d", &from, &to, &dx, &dy, &fire) == 5 && now >= from && now < to)
			sys_mouse_aim(dx, dy, fire);
	}
	if (quit && now > (Uint32)atoi(quit)) { fflush(stdout); _Exit(0); }
}

// ---- game thread ---------------------------------------------------------

static int SDLCALL gamethread(void *arg)
{
	static char name[] = "CARNAGE.EXE";
	char *argv[] = { name, 0 };
	carnage_main(1, argv);
	game_finished = 1;
	SDL_Event e;
	SDL_zero(e);
	e.type = SDL_QUIT;
	SDL_PushEvent(&e);
	return 0;
}

static int have_data(const char *dir)
{
	char saved[1024];
	strcpy(saved, sys_datadir);
	snprintf(sys_datadir, sizeof sys_datadir, "%s", dir);
	FILE *f = sys_fopen("resource.1", "rb");
	if (f) { fclose(f); return 1; }
	strcpy(sys_datadir, saved);
	return 0;
}

static int find_data(int argc, char *argv[])
{
	if (argc > 1 && have_data(argv[1])) return 1;
	const char *env = getenv("CARNAGE_DATA");
	if (env && have_data(env)) return 1;
	if (have_data("")) return 1;
	char *base = SDL_GetBasePath();
	if (base)
	{
		char dir[1024];
		snprintf(dir, sizeof dir, "%s", base);
		size_t n = strlen(dir);
		if (n && (dir[n - 1] == '/' || dir[n - 1] == '\\')) dir[n - 1] = 0;
		int ok = have_data(dir);
		// an OpCarna folder next to the program or in a folder above it
		for (int up = 0; up < 5 && !ok; up++)
		{
			char probe[1100];
			snprintf(probe, sizeof probe, "%s/OpCarna", dir);
			ok = have_data(probe);
			char *slash = strrchr(dir, '/'), *bslash = strrchr(dir, '\\');
			if (bslash > slash) slash = bslash;
			if (!slash) break;
			*slash = 0;
		}
		SDL_free(base);
		if (ok) return 1;
	}
	return 0;
}

int main(int argc, char *argv[])
{
	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_TIMER | SDL_INIT_GAMECONTROLLER) != 0)
	{
		fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
		return 1;
	}

	if (!find_data(argc, argv))
	{
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Operation Carnage",
			"Can't find the game files (RESOURCE.1 to RESOURCE.7, RESOURCE.DES, CONFIG.DAT, HIGH.SCR).\n\n"
			"Copy them next to this program, put them in a folder called OpCarna next to it, "
			"or start it with the folder as the first argument.", NULL);
		return 1;
	}
	settings_load();
	// full screen from the start on a Steam Deck (Steam sets SteamDeck=1)
	if (getenv("SteamDeck") && atoi(getenv("SteamDeck")) == 1) settings.fullscreen = 1;

	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
	int win_w = 960, win_h = 720;
	if (getenv("CARNAGE_WINDOW")) sscanf(getenv("CARNAGE_WINDOW"), "%dx%d", &win_w, &win_h);   // for testing
	window = SDL_CreateWindow("Operation Carnage", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
		win_w, win_h, SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI | SDL_WINDOW_OPENGL);
	glcontext = window ? SDL_GL_CreateContext(window) : NULL;
	if (!glcontext || !gl_load())
	{
		char msg[512];
		snprintf(msg, sizeof msg, "Couldn't start OpenGL 2.1 (%s). Updating the graphics driver may help.", SDL_GetError());
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Operation Carnage", msg, window);
		return 1;
	}
	SDL_GL_SetSwapInterval(1);
	render_setup();
	apply_settings();
	sys_text_install();

	sys_timer_start();
	SDL_CreateThread(gamethread, "carnage", 0);

	Uint32 start = SDL_GetTicks();
	for (;;)
	{
		int w, h, ww, wh;
		SDL_GL_GetDrawableSize(window, &w, &h);
		SDL_GetWindowSize(window, &ww, &wh);
		float mouse_scale = ww > 0 ? (float)w / ww : 1;

		SDL_Event e;
		while (SDL_PollEvent(&e))
		{
			switch (e.type)
			{
			case SDL_QUIT:
				goto done;
			case SDL_KEYDOWN:
			case SDL_KEYUP:
				if (e.type == SDL_KEYDOWN && (e.key.keysym.scancode == SDL_SCANCODE_F11 ||
					(e.key.keysym.scancode == SDL_SCANCODE_RETURN && (e.key.keysym.mod & KMOD_ALT))))
				{
					if (!e.key.repeat)
					{
						settings.fullscreen = !settings.fullscreen;
						settings_save();
						apply_settings();
					}
					break;
				}
				if (e.type == SDL_KEYDOWN && e.key.keysym.scancode == SDL_SCANCODE_F10 && !menu_is_open())
				{
					set_menu(1);
					break;
				}
				if (menu_is_open())
				{
					// keys go to the menu; releases still reach the game
					if (e.type == SDL_KEYDOWN)
					{
						int k = menu_key_for(e.key.keysym.scancode);
						if (k >= 0) menu_key(k);
						break;
					}
				}
				else if (e.key.repeat) break;
				if (e.type == SDL_KEYDOWN) sys_skip_press();
				{
					int code = pc_scancode(e.key.keysym.scancode);
					if (code) sys_send_key(code >= 0x100 ? code - 0x100 + 128 : code, e.type == SDL_KEYDOWN);
				}
				break;
			case SDL_MOUSEBUTTONDOWN:
			case SDL_MOUSEBUTTONUP:
				if (e.button.button == SDL_BUTTON_LEFT)
					menu_touch(e.type == SDL_MOUSEBUTTONDOWN ? 0 : 1, e.button.x * mouse_scale, e.button.y * mouse_scale);
				break;
			case SDL_CONTROLLERDEVICEADDED:
				if (!pad) pad = SDL_GameControllerOpen(e.cdevice.which);
				break;
			case SDL_CONTROLLERDEVICEREMOVED:
				if (pad && e.cdevice.which == SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad)))
				{
					SDL_GameControllerClose(pad);
					pad = 0;
				}
				break;
			}
		}

		sys_pad p;
		static unsigned last_buttons;
		read_pad(&p);
		int test_pad = 0;
		if (const char *tp = getenv("CARNAGE_PAD"))
		{
			// for testing: "ms:buttons(hex) ..." pad buttons held from each time on
			Uint32 now = SDL_GetTicks() - start;
			unsigned ms, bits; int n = 0;
			while (sscanf(tp, " %u:%x%n", &ms, &bits, &n) == 2 && ms <= now) { p.buttons = bits; test_pad = 1; tp += n; }
		}
		if (menu_is_open())
		{
			menu_pad(p.buttons, p.lx, p.ly);
			sys_pad_update(NULL, 0);
		}
		else
		{
			menu_pad(0, 0, 0);   // before opening: the menu then ignores the Select still held
			if ((p.buttons & ~last_buttons) & PAD_BIT(PAD_SELECT)) set_menu(1);
			else if (p.buttons & ~last_buttons) sys_skip_press();
			sys_pad_update(pad || test_pad ? &p : NULL, 0);
		}
		last_buttons = p.buttons;   // also while the menu is open, so the button that closed it doesn't open it again
		mouse_aim(w, h, mouse_scale);
		if (menu_changed()) apply_settings();
		if (menu_quit()) goto done;
		update_hold();

		static Uint64 last_frame = SDL_GetPerformanceCounter();
		Uint64 now_frame = SDL_GetPerformanceCounter();
		effects_update((float)(now_frame - last_frame) / SDL_GetPerformanceFrequency());
		last_frame = now_frame;
		int rumble_ms;
		float rumble = effects_rumble(&rumble_ms);
		if (rumble > 0 && pad)
			SDL_GameControllerRumble(pad, (Uint16)(rumble * 0xFFFF), (Uint16)(rumble * 0xC000), rumble_ms);

		render_game(w, h);   // the picture, effects and the Widescreen status line
		menu_draw(w, h);
		test_hooks(start, w, h);
		SDL_GL_SwapWindow(window);
	}
done:
	// The game thread may be anywhere (it's the DOS program; there's no clean
	// way to stop it), so leave without running static destructors under it.
	sys_audio_close();
	SDL_Quit();
	_Exit(0);
}
