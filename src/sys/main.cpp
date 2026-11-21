// main.cpp -- the SDL2 shell. The decompiled game runs on its own thread,
// exactly as the DOS program did; this thread plays the part of the PC:
// it shows VGA memory through the palette, turns key presses into scan
// codes for the keyboard interrupt, and maps gamepads onto keys.

#include "sys.h"
#include "CARNAGE.H"
#include <SDL.h>
#include <stdio.h>

int carnage_main(int argc, char *argv[]);

unsigned char sys_vram[65536];
volatile unsigned char sys_dac[768];
volatile int sys_videomode = 3;
volatile char sys_textscreen[25][80];
volatile unsigned char sys_textattr[25][80];

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *screen, *scaled;
static volatile int game_finished;

// ---- vertical retrace: mode 13h runs at 70 Hz --------------------------

void sys_wait_retrace(void)
{
	Uint64 freq = SDL_GetPerformanceFrequency();
	Uint64 period = freq / 70;
	Uint64 now = SDL_GetPerformanceCounter();
	Uint64 next = (now / period + 1) * period;
	while ((now = SDL_GetPerformanceCounter()) < next)
		if (next - now > freq / 500) SDL_Delay(1);
}

// ---- text mode: cout output at the cursor, like the DOS console ---------

#include "textfont.h"
#include <streambuf>

static int cursorx, cursory;
static SDL_Texture *textscreen;

void sys_text_clear(void)
{
	memset((void *)sys_textscreen, ' ', sizeof sys_textscreen);
	memset((void *)sys_textattr, 7, sizeof sys_textattr);
	cursorx = cursory = 0;
}

static void text_put(char c)
{
	if (c == '\n') { cursorx = 0; cursory++; }
	else if (c == '\r') cursorx = 0;
	else
	{
		sys_textscreen[cursory][cursorx] = c;
		sys_textattr[cursory][cursorx] = 7;
		if (++cursorx == 80) { cursorx = 0; cursory++; }
	}
	if (cursory == 25)
	{
		memmove((void *)sys_textscreen, (void *)sys_textscreen[1], 24 * 80);
		memmove((void *)sys_textattr, (void *)sys_textattr[1], 24 * 80);
		memset((void *)sys_textscreen[24], ' ', 80);
		memset((void *)sys_textattr[24], 7, 80);
		cursory = 24;
	}
}

class textbuf : public std::streambuf
{
	std::streambuf *chained;
protected:
	int overflow(int c)
	{
		if (c != EOF) { text_put((char)c); chained->sputc((char)c); }
		return c;
	}
public:
	textbuf(std::streambuf *next) : chained(next) {}
};

void sys_text_install(void)
{
	static textbuf buf(std::cout.rdbuf());
	sys_text_clear();
	std::cout.rdbuf(&buf);
}

// text2 sets the BIOS cursor as it writes
void sys_text_cursor(int x, int y)
{
	cursorx = x < 80 ? x : 79;
	cursory = y < 25 ? y : 24;
}

static void draw_text(void)
{
	static const Uint32 vga[16] = {
		0x000000, 0x0000AA, 0x00AA00, 0x00AAAA, 0xAA0000, 0xAA00AA, 0xAA5500, 0xAAAAAA,
		0x555555, 0x5555FF, 0x55FF55, 0x55FFFF, 0xFF5555, 0xFF55FF, 0xFFFF55, 0xFFFFFF };
	void *pixels;
	int pitch;
	if (SDL_LockTexture(textscreen, NULL, &pixels, &pitch) != 0) return;
	for (int row = 0; row < 25; row++)
		for (int col = 0; col < 80; col++)
		{
			unsigned char c = sys_textscreen[row][col], a = sys_textattr[row][col];
			Uint32 fg = 0xFF000000u | vga[a & 15], bg = 0xFF000000u | vga[(a >> 4) & 7];
			const unsigned char *glyph = c >= 32 && c < 127 ? textfont[c - 32] : textfont[0];
			for (int y = 0; y < 16; y++)
			{
				Uint32 *p = (Uint32 *)((Uint8 *)pixels + (row * 16 + y) * pitch) + col * 8;
				for (int x = 0; x < 8; x++) p[x] = glyph[y] & (0x80 >> x) ? fg : bg;
			}
		}
	SDL_UnlockTexture(textscreen);
}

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

// Send a make or break code through the keyboard interrupt handler.
// index is the keybstatus index (scan code, +128 for E0 keys).
static void send_key(int index, int down)
{
	if (index <= 0 || index > 255) return;
	if (index >= 128)
	{
		newkeybhandler(0xE0);
		newkeybhandler((unsigned char)((index - 128) | (down ? 0 : 0x80)));
	}
	else newkeybhandler((unsigned char)(index | (down ? 0 : 0x80)));
}

// ---- gamepads: mapped onto the keys the game reads ----------------------
//
// left stick / d-pad  -> movement keys (and the arrow keys the menus use)
// right stick         -> fire directions (the Advanced control method)
// A / right trigger   -> fire, Enter, Y (yes in the Y/N questions)
// B                   -> Esc, N (no)      X -> Space       Back -> P (pause)
// Y, shoulders        -> weapon cycle (Shift)              Start -> Enter

static SDL_GameController *pad;
static unsigned char padheld[256];

static void pad_update(void)
{
	unsigned char want[256];
	memset(want, 0, sizeof want);
	if (pad)
	{
		const int dead = 12000;
		int lx = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX);
		int ly = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY);
		int rx = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_RIGHTX);
		int ry = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_RIGHTY);
		int up = ly < -dead || SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_UP);
		int down = ly > dead || SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_DOWN);
		int left = lx < -dead || SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_LEFT);
		int right = lx > dead || SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
		// the configured movement keys, plus the E0 arrow keys the menus read
		if (up) want[keyup] = want[200] = 1;
		if (down) want[keydown] = want[208] = 1;
		if (left) want[keyleft] = want[203] = 1;
		if (right) want[keyright] = want[205] = 1;
		if (ry < -dead) want[keyfireup] = 1;
		if (ry > dead) want[keyfiredown] = 1;
		if (rx < -dead) want[keyfireleft] = 1;
		if (rx > dead) want[keyfireright] = 1;
		if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_A) ||
			SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 16000)
			want[keyfire] = 1;
		if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_A)) want[0x1C] = want[0x15] = 1;
		if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_START)) want[0x1C] = 1;
		if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_B)) want[0x01] = want[0x31] = 1;
		if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_BACK)) want[0x19] = 1;
		if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_X)) want[0x39] = 1;
		if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_Y) ||
			SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_LEFTSHOULDER) ||
			SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) want[0x2A] = 1;
	}
	want[0] = 0;
	for (int i = 1; i < 256; i++)
		if (want[i] != padheld[i]) { padheld[i] = want[i]; send_key(i, want[i]); }
}

// ---- display -------------------------------------------------------------

static void present(void)
{
	void *pixels;
	int pitch;
	if (SDL_LockTexture(screen, NULL, &pixels, &pitch) == 0)
	{
		Uint32 pal[256];
		for (int i = 0; i < 256; i++)
		{
			int r = sys_dac[i * 3] & 63, g = sys_dac[i * 3 + 1] & 63, b = sys_dac[i * 3 + 2] & 63;
			pal[i] = 0xFF000000u | ((r * 255 / 63) << 16) | ((g * 255 / 63) << 8) | (b * 255 / 63);
		}
		for (int y = 0; y < 200; y++)
		{
			Uint32 *row = (Uint32 *)((Uint8 *)pixels + y * pitch);
			const unsigned char *src = sys_vram + y * 320;
			if (sys_videomode == 0x13)
				for (int x = 0; x < 320; x++) row[x] = pal[src[x]];
			else
				for (int x = 0; x < 320; x++) row[x] = 0xFF000000u;
		}
		SDL_UnlockTexture(screen);
	}

	// 320x200 -> 4x nearest, then filtered to a 4:3 picture in the window
	SDL_SetRenderTarget(renderer, scaled);
	if (sys_videomode == 0x13) SDL_RenderCopy(renderer, screen, NULL, NULL);
	else { draw_text(); SDL_RenderCopy(renderer, textscreen, NULL, NULL); }
	SDL_SetRenderTarget(renderer, NULL);
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
	SDL_RenderClear(renderer);
	int w, h;
	SDL_GetRendererOutputSize(renderer, &w, &h);
	SDL_Rect dst;
	if (w * 3 > h * 4) { dst.h = h; dst.w = h * 4 / 3; }
	else { dst.w = w; dst.h = w * 3 / 4; }
	dst.x = (w - dst.w) / 2;
	dst.y = (h - dst.h) / 2;
	SDL_RenderCopy(renderer, scaled, NULL, &dst);
	SDL_RenderPresent(renderer);
}

// ---- test hooks (environment variables, for automated runs) -------------
//
// CARNAGE_SCRIPT  "ms:index:d|u ..."  press (d) / release (u) keybstatus index
//                 (hex, E0 keys +80) at a time after start
// CARNAGE_SHOTS   "ms ms ..."  save the screen as shot-<ms>.bmp
// CARNAGE_QUIT    ms   exit

static void save_shot(Uint32 ms)
{
	if (sys_videomode != 0x13)
	{
		SDL_Surface *t = SDL_CreateRGBSurfaceWithFormat(0, 640, 400, 32, SDL_PIXELFORMAT_ARGB8888);
		SDL_SetRenderTarget(renderer, scaled);
		draw_text();
		SDL_RenderCopy(renderer, textscreen, NULL, NULL);
		SDL_Rect r = { 0, 0, 1280, 800 };
		SDL_Surface *big = SDL_CreateRGBSurfaceWithFormat(0, 1280, 800, 32, SDL_PIXELFORMAT_ARGB8888);
		SDL_RenderReadPixels(renderer, &r, SDL_PIXELFORMAT_ARGB8888, big->pixels, big->pitch);
		SDL_SetRenderTarget(renderer, NULL);
		SDL_BlitScaled(big, NULL, t, NULL);
		char name[64];
		snprintf(name, sizeof name, "shot-%06u.bmp", (unsigned)ms);
		SDL_SaveBMP(t, name);
		SDL_FreeSurface(t);
		SDL_FreeSurface(big);
		return;
	}
	SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 320, 200, 8, SDL_PIXELFORMAT_INDEX8);
	if (!s) return;
	SDL_Color c[256];
	for (int i = 0; i < 256; i++)
	{
		c[i].r = (sys_dac[i * 3] & 63) * 255 / 63;
		c[i].g = (sys_dac[i * 3 + 1] & 63) * 255 / 63;
		c[i].b = (sys_dac[i * 3 + 2] & 63) * 255 / 63;
		c[i].a = 255;
	}
	SDL_SetPaletteColors(s->format->palette, c, 0, 256);
	for (int y = 0; y < 200; y++) memcpy((Uint8 *)s->pixels + y * s->pitch, sys_vram + y * 320, 320);
	char name[64];
	snprintf(name, sizeof name, "shot-%06u.bmp", (unsigned)ms);
	SDL_SaveBMP(s, name);
	SDL_FreeSurface(s);
}

static void test_hooks(Uint32 start)
{
	static const char *script = getenv("CARNAGE_SCRIPT");
	static const char *shots = getenv("CARNAGE_SHOTS");
	static const char *quit = getenv("CARNAGE_QUIT");
	Uint32 now = SDL_GetTicks() - start;
	while (script && *script)
	{
		unsigned ms, index; char ud; int n = 0;
		if (sscanf(script, " %u:%x:%c%n", &ms, &index, &ud, &n) != 3) { script = 0; break; }
		if (ms > now) break;
		send_key(index, ud == 'd');
		script += n;
	}
	while (shots && *shots)
	{
		unsigned ms; int n = 0;
		if (sscanf(shots, " %u%n", &ms, &n) != 1) { shots = 0; break; }
		if (ms > now) break;
		save_shot(ms);
		shots += n;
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

	window = SDL_CreateWindow("Operation Carnage", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
		960, 720, SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
	renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_TARGETTEXTURE);
	if (!renderer) renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_TARGETTEXTURE);
	SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
	screen = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, 320, 200);
	SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
	scaled = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, 1280, 800);
	SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
	textscreen = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, 640, 400);
	SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
	sys_text_install();

	sys_timer_start();
	SDL_CreateThread(gamethread, "carnage", 0);

	// full screen from the start on a Steam Deck (Steam sets SteamDeck=1)
	int fullscreen = getenv("SteamDeck") && atoi(getenv("SteamDeck")) == 1;
	if (fullscreen) SDL_SetWindowFullscreen(window, SDL_WINDOW_FULLSCREEN_DESKTOP);
	SDL_ShowCursor(fullscreen ? SDL_DISABLE : SDL_ENABLE);
	Uint32 start = SDL_GetTicks();
	for (;;)
	{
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
						fullscreen = !fullscreen;
						SDL_SetWindowFullscreen(window, fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
						SDL_ShowCursor(fullscreen ? SDL_DISABLE : SDL_ENABLE);
					}
					break;
				}
				if (!e.key.repeat)
				{
					int code = pc_scancode(e.key.keysym.scancode);
					if (code) send_key(code >= 0x100 ? code - 0x100 + 128 : code, e.type == SDL_KEYDOWN);
				}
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
		pad_update();
		test_hooks(start);
		present();
	}
done:
	// The game thread may be anywhere (it's the DOS program; there's no clean
	// way to stop it), so leave without running static destructors under it.
	sys_audio_close();
	SDL_Quit();
	_Exit(0);
}
