// screen.cpp -- the VGA side of the emulated PC: video memory and palette,
// the 70 Hz retrace, the text-mode console the start-up messages go to, and
// turning all of that into pixels for the shell to show.

#include "sys.h"
#include "plat.h"
#include "textfont.h"
#include <streambuf>

unsigned char sys_vram[65536];
unsigned char sys_vram_mask[64000];
volatile unsigned char sys_dac[768];
volatile int sys_videomode = 3;
volatile char sys_textscreen[25][80];
volatile unsigned char sys_textattr[25][80];
volatile int sys_hold;
volatile int sys_playfield_on;
volatile int sys_hitstop_ms;

volatile unsigned sys_frames_shown;

void sys_frame_shown(void)
{
	sys_frames_shown++;
	int ms = sys_hitstop_ms;
	if (ms > 0)
	{
		sys_hitstop_ms = 0;
		plat_delay((unsigned)ms);
	}
}

void sys_playfield(int on)
{
	sys_playfield_on = on;
}
volatile int sys_textinput;

void sys_text_input(int on)
{
	sys_textinput = on;
}

// ---- vertical retrace: mode 13h runs at 70 Hz --------------------------

void sys_wait_retrace(void)
{
	while (sys_hold) plat_delay(10);
	const uint64_t period = 1000000 / 70;
	uint64_t now = plat_ticks_us();
	uint64_t next = (now / period + 1) * period;
	while ((now = plat_ticks_us()) < next)
		if (next - now > 2000) plat_delay(1);
}

// ---- text mode: cout output at the cursor, like the DOS console ---------

static int cursorx, cursory;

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

// ---- pixels for the shell --------------------------------------------------

static inline uint32_t pixel(int r, int g, int b, int order)
{
	return order == SYS_RGBA ? 0xFF000000u | (uint32_t)b << 16 | (uint32_t)g << 8 | (uint32_t)r
		: 0xFF000000u | (uint32_t)r << 16 | (uint32_t)g << 8 | (uint32_t)b;
}

void sys_draw_graphics(uint32_t *out, int pitch, int order)
{
	uint32_t pal[256];
	for (int i = 0; i < 256; i++)
	{
		int r = sys_dac[i * 3] & 63, g = sys_dac[i * 3 + 1] & 63, b = sys_dac[i * 3 + 2] & 63;
		pal[i] = pixel(r * 255 / 63, g * 255 / 63, b * 255 / 63, order);
	}
	for (int y = 0; y < 200; y++)
	{
		uint32_t *row = out + y * pitch;
		const unsigned char *src = sys_vram + y * 320;
		for (int x = 0; x < 320; x++) row[x] = pal[src[x]];
	}
}

void sys_draw_text(uint32_t *out, int pitch, int order)
{
	static const uint32_t vga[16] = {
		0x000000, 0x0000AA, 0x00AA00, 0x00AAAA, 0xAA0000, 0xAA00AA, 0xAA5500, 0xAAAAAA,
		0x555555, 0x5555FF, 0x55FF55, 0x55FFFF, 0xFF5555, 0xFF55FF, 0xFFFF55, 0xFFFFFF };
	for (int row = 0; row < 25; row++)
		for (int col = 0; col < 80; col++)
		{
			unsigned char c = sys_textscreen[row][col], a = sys_textattr[row][col];
			uint32_t f = vga[a & 15], k = vga[(a >> 4) & 7];
			uint32_t fg = pixel(f >> 16, (f >> 8) & 255, f & 255, order);
			uint32_t bg = pixel(k >> 16, (k >> 8) & 255, k & 255, order);
			const unsigned char *glyph = c >= 32 && c < 127 ? textfont[c - 32] : textfont[0];
			for (int y = 0; y < 16; y++)
			{
				uint32_t *p = out + (row * 16 + y) * pitch + col * 8;
				for (int x = 0; x < 8; x++) p[x] = glyph[y] & (0x80 >> x) ? fg : bg;
			}
		}
}
