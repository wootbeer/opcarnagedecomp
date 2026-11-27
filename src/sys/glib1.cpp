// glib1.cpp -- GLIB1.CPP for the port. The C parts are the decompiled code
// unchanged; the inline asm blitters are rewritten in C with the same 16-bit
// offset arithmetic (a segment wraps at 64 KB, screen2 follows screen1).

#include "sys.h"
#include "CARNAGE.H"
#include "settings.h"

i16 error = 0;
u16 screen1seg = 0;
u16 screen2seg = 0;

unsigned char sys_pages[64000 + 65536];

// PORT: which frame page pixels are sprites, not background (see sys_vram_mask):
// 1 a sprite, 2 a sprite that was just hit (Hit flash)
static unsigned char page1_mask[65536];

// PORT: Hit flash. The sprites just hit, and for how many more frames their
// drawings are marked; a sprite is known by being drawn where sd[] says it is
static int flash_index[4], flash_frames[4];

void sys_hit_flash(int index)
{
	if (!settings.fx_hitflash) return;
	// the round cannons set into walls carry a piece of the wall in their
	// sprite; only the ones riding on a tank (the sprite before them) flash
	if (sd[index][1] == 15 && !(index > 0 && sd[index - 1][1] == 16)) return;
	int slot = 0;
	for (int i = 0; i < 4; i++)
	{
		if (flash_frames[i] > 0 && flash_index[i] == index) { slot = i; break; }
		if (flash_frames[i] < flash_frames[slot]) slot = i;
	}
	flash_index[slot] = index;
	flash_frames[slot] = 2;
}

// Set into the walls: spawn tunnels (10), pulse cannons (20), wall cannons
// (22) and round cannons not riding a tank (15). They cast no shadow.
int sys_wall_fixture(int i)
{
	int t = sd[i][1];
	return t == 10 || t == 20 || t == 22 || (t == 15 && !(i > 0 && sd[i - 1][1] == 16));
}

// The mask mark for a sprite drawn at x, y: 2 just hit, 3 set into a wall, 1 any other
static unsigned char sprite_mark(i16 x, i16 y)
{
	for (int i = 0; i < 4; i++)
		if (flash_frames[i] > 0 && sd[flash_index[i]][9] == x && sd[flash_index[i]][10] == y) return 2;
	int n = nofs > 50 ? 50 : nofs;
	for (int i = 1; i < n; i++)
		if (sd[i][9] == x && sd[i][10] == y && sys_wall_fixture(i)) return 3;
	return 1;
}

// 64 KB segment window helpers
static unsigned char *page1(void) { return sys_pages; }
static unsigned char *page2(void) { return sys_pages + 64000; }

// lines 69-93: allocate the two off-screen pages (8000 paragraphs)
i16 screensetup(void)
{
	u16 output;

	// PORT: was a DOS allocation (INT 21h, AH=48h); the pages are static here
	output = 8000;
	screen1seg = 0x1000;

	screen2seg = screen1seg + 4000;
	if (output != 8000)
	{
		cout << "\nError in Screensetup. Return values are\n";
		cout << "BX:" << output << "  AX:" << screen1seg;
		return 1;
	}
	return 0;
}

// lines 94-111
void clearscreen(void)
{
	sys_playfield(0);  // PORT: Widescreen
	memset(page1_mask, 0, sizeof page1_mask);
	memset(page1(), 0, 64000);
}

// lines 112-129
void clearbkg(void)
{
	memset(page2(), 0, 64000);
}

// lines 130-155: background page -> frame page
void copybackground(void)
{
	memcpy(page1(), page2(), 64000);
	memset(page1_mask, 0, sizeof page1_mask);  // PORT: layers
}

// lines 156-187: frame page -> video memory
void flipscreen(void)
{
	memcpy(sys_vram, page1(), 64000);
	memcpy(sys_vram_mask, page1_mask, 64000);  // PORT: layers
	for (int i = 0; i < 4; i++) if (flash_frames[i] > 0) flash_frames[i]--;  // PORT: hit flash
	sys_frame_shown();  // PORT: Carnage's hit stop
}

// The inner loop shared by setsprite, videosprite and bkgsprite:
// width2 x height2 pixels, colour 0 transparent, `skip` added to the screen
// offset and `loffs` to the source after each row. dh counts down as a byte
// (0 means 256 rows), cl as a 16-bit counter set from dl, as in the asm.
static void blit(unsigned char *seg, u16 di, const unsigned char *si, u16 skip, u16 loffs,
	unsigned char width2, unsigned char height2, unsigned char mark = 1)
{
	unsigned char dh = height2;
	unsigned char *mask = seg == page1() ? page1_mask : NULL;  // PORT: layers
	do
	{
		u16 cx = width2;
		do
		{
			unsigned char al = *si++;
			if (al)
			{
				// a hit sprite's pixels flash, but not the bits of wall some
				// carry, drawn the same as the background under them
				if (mask) mask[di] = mark == 2 && di < 64000 && page2()[di] == al ? 1 : mark;
				seg[di] = al;
			}
			di++;
		} while (--cx != 0);
		di += skip;
		si += loffs;
	} while (--dh != 0);
}

static void sprite(unsigned char *seg, char far *buffer, i16 x, i16 y, i16 ymax, char splitterval)
{
	u16 x2, y2, goffs, loffs;
	unsigned char width2, height2, width, height;

	width = buffer[0];
	height = buffer[2];
	x2 = x; y2 = y; loffs = 0; width2 = width; height2 = height;
	goffs = 4;

	if (width > -x && height > -y && x < 319 && ymax - 1 > y)
	{
		if (splitterval == 0)
		{
			if (y < 0)
			{
				y2 = 0;
				goffs -= y * width;
				height2 = height + y;
			}
			else if (y + height > ymax)
				height2 = ymax - y;
		}
		else
		{
			i16 newy = y - height / 2 * splitterval;
			i16 skippedlines = 0;
			if (newy < 0)
			{
				skippedlines = -newy / (splitterval + 1) + 1;
				goffs += skippedlines * width;
				newy = newy + skippedlines * (splitterval + 1);
			}
			y2 = newy;
			height2 = (u16)(ymax - y2) / (u16)(splitterval + 1);
			if (height2 > height - skippedlines) height2 = height - skippedlines;
		}

		if (x < 0)
		{
			x2 = 0;
			goffs -= x;
			loffs = -x;
			width2 = width + x;
		}
		else if (x + width > 320)
		{
			width2 = 320 - x;
			loffs = width - width2;
		}

		u16 di = y2 * 320 + x2;
		u16 skip = (u16)((unsigned char)splitterval * 320 + 320 - width2);
		blit(seg, di, (const unsigned char *)buffer + goffs, skip, loffs, width2, height2,
			seg == page1() ? sprite_mark(x, y) : 1);  // PORT: hit flash
	}
}

// lines 188-315: draw a sprite into the frame page (splitterval > 0 draws
// every (splitterval+1)th row, centred: the splitter-explosion effect)
void setsprite(char far *buffer, i16 x, i16 y, i16 ymax, char splitterval)
{
	sprite(page1(), buffer, x, y, ymax, splitterval);
}

// lines 317-446: the same straight into video memory
void videosprite(char far *buffer, i16 x, i16 y, i16 ymax, char splitterval)
{
	sprite(sys_vram, buffer, x, y, ymax, splitterval);
}

// lines 450-555: draw a sprite into the background page
void bkgsprite(char far *buffer, i16 x, i16 y, i16 maxy)
{
	u16 x2, y2, goffs, loffs;
	unsigned char width2, height2, width, height;

	width = buffer[0];
	height = buffer[2];
	x2 = x; y2 = y; loffs = 0; width2 = width; height2 = height;
	goffs = 4;

	if (width > -x && height > -y && x < 319 && maxy - 1 > y)
	{
		if (y < 0)
		{
			y2 = 0;
			goffs -= y * width;
			height2 = height + y;
		}
		else if (y + height > maxy)
			height2 = maxy - y;

		if (x < 0)
		{
			x2 = 0;
			goffs -= x;
			loffs = -x;
			width2 = width + x;
		}
		else if (x + width > 320)
		{
			width2 = 320 - x;
			loffs = width - width2;
		}

		blit(page2(), y2 * 320 + x2, (const unsigned char *)buffer + goffs, 320 - width2, loffs, width2, height2);
	}
}

// lines 559-662: restore a rectangle of the frame page from the background
void erasesprite(i16 x, i16 y, unsigned char width, unsigned char height, i16 ymax, char splitterval)
{
	u16 x2, y2;
	unsigned char width2, height2;

	x2 = x; y2 = y; width2 = width; height2 = height;

	if (width > -x && height > -y && x < 319 && ymax - 1 > y)
	{
		if (splitterval == 0)
		{
			if (y < 0)
			{
				y2 = 0;
				height2 = height + y;
			}
			else if (y + height > ymax)
				height2 = ymax - y;
		}
		else
		{
			i16 newy = y - height / 2 * splitterval;
			i16 skippedlines = 0;
			if (newy < 0)
			{
				skippedlines = -newy / (splitterval + 1) + 1;
				newy = newy + skippedlines * (splitterval + 1);
			}
			y2 = newy;
			height2 = (u16)(ymax - y2) / (u16)(splitterval + 1);
			if (height2 > height - skippedlines) height2 = height - skippedlines;
		}

		if (x < 0)
		{
			x2 = 0;
			width2 = width + x;
		}
		else if (x + width > 320)
			width2 = 320 - x;

		unsigned char *dst = page1(), *src = page2();
		u16 di = y2 * 320 + x2;
		u16 bx = (u16)((unsigned char)splitterval * 320 + 320 - width2);
		unsigned char dh = height2;
		do
		{
			u16 cx = width2;
			while (cx--) { dst[di] = src[di]; page1_mask[di] = 0; di++; }
			di += bx;
		} while (--dh != 0);
	}
}

// lines 665-737: set number colours from first, after waiting for a retrace
void setpallette(char far *buffer, i16 first, i16 number)
{
	sys_wait_retrace();
	for (i16 i = 0; i < number * 3; i++)
		sys_dac[(first * 3 + i) % 768] = buffer[first * 3 + i] & 63;

	// PORT: a screen coming up out of black ends a Skip waits press
	// (the first step of a fade-in counts; the last step of a fade-out is dark)
	static int dark = 1;
	int brightest = 0;
	for (int i = 0; i < 768; i++) if (sys_dac[i] > brightest) brightest = sys_dac[i];
	if (dark && brightest >= 2) sys_skip_screen_shown();
	dark = brightest <= 1;
}

// lines 738-747: BIOS set video mode
void setscreen(char mode)
{
	sys_videomode = (unsigned char)mode;
	if ((unsigned char)mode == 3) sys_text_clear();
	if ((unsigned char)mode == 0x13)
	{
		memset(sys_vram, 0, sizeof sys_vram);
		memset((void *)sys_dac, 0, 768);
	}
}

// lines 748-777: straight to video memory
void putpixel(i16 x, i16 y, char c)
{
	sys_vram[(u16)(y * 320 + x)] = c;
}

// lines 778-849: the player's 2x2 shot, its two frames alternating
void setpshot(i16 x, i16 y)
{
	static char count = 0;
	unsigned char *s = page1();

	if (x < 0 || x >= 318 || y < 0 || y >= 191) return;
	u16 di = y * 320 + x;
	page1_mask[di] = page1_mask[(u16)(di + 1)] = page1_mask[(u16)(di + 320)] = page1_mask[(u16)(di + 321)] = 1;  // PORT: layers
	if (count != 0)
	{
		s[di] = 0x04; s[(u16)(di + 1)] = 0x0E;
		di += 320;
		s[di] = 0x0E; s[(u16)(di + 1)] = 0x04;
		count = 0;
	}
	else
	{
		s[di] = 0x0E; s[(u16)(di + 1)] = 0x04;
		di += 320;
		s[di] = 0x04; s[(u16)(di + 1)] = 0x0E;
		count = 1;
	}
}

// lines 851-904
void erasepshot(i16 x, i16 y)
{
	unsigned char *d = page1(), *s = page2();

	if (x < 0 || x >= 318 || y < 0 || y >= 191) return;
	u16 di = y * 320 + x;
	page1_mask[di] = page1_mask[(u16)(di + 1)] = page1_mask[(u16)(di + 320)] = page1_mask[(u16)(di + 321)] = 0;  // PORT: layers
	d[di] = s[di]; d[(u16)(di + 1)] = s[(u16)(di + 1)];
	di += 320;
	d[di] = s[di]; d[(u16)(di + 1)] = s[(u16)(di + 1)];
}

// lines 905-948: draw an olddx x olddy sprite scaled to newdx x newdy
void incscale(char far *buffer, i16 startx, i16 starty, i16 newdx, i16 newdy, i16 olddx, i16 olddy)
{
	i16 count, count2, i, j;
	void far *screenaddress2;
	i16 cx, cy, dcx, dcy;
	char far *screenaddress;
	u16 count3;
	char colour;

	i = 4; j = 4;

	dcx = olddx * 100 / newdx;
	dcy = olddy * 100 / newdy;
	dcx = dcx * 10;
	dcy = dcy * 10;

	screenaddress2 = MK_FP(screen1seg, 0);
	screenaddress = (char far *)screenaddress2;

	cx = cy = 0;
	count3 = startx + starty * 320;

	for (count2 = starty; count2 < starty + newdy; count2++)
	{
		for (count = startx; count < startx + newdx; count++)
		{
			if (count >= 0 && count <= 319 && count2 >= 0 && count2 <= 199)
			{
				colour = buffer[i];
				if (colour != 0) screenaddress[count3] = colour;
			}
			count3++;
			cx = cx + dcx;
			if (cx >= 1000) { i++; cx -= 1000; }
		}
		count3 += 320 - newdx;
		cy += dcy;
		if (cy >= 1000) { j += olddx; cy -= 1000; }
		i = j;
		cx = 0;
	}
}

// lines 949-968
void fadein(char far *buffer)
{
	i16 count, count2;
	char fadepallette[768];

	for (count = 0; count < 32; count++)
	{
		for (count2 = 0; count2 < 768; count2++)
			fadepallette[count2] = buffer[count2] * count / 32;

		if (count < 31 && sys_skip_active()) continue;  // PORT: Skip waits jumps to the end
		setpallette(fadepallette, 0, 128);
		setpallette(fadepallette, 128, 128);
	}
}

// lines 969-991: note this changes buffer itself
void fade2white(char far *buffer)
{
	i16 count, count2;

	for (count = 0; count < 23; count++)
	{
		for (count2 = 0; count2 < 768; count2++)
		{
			buffer[count2] += 3;
			if (buffer[count2] > 63) buffer[count2] = 63;
		}

		if (count < 22 && sys_skip_active()) continue;  // PORT: Skip waits jumps to the end
		setpallette(buffer, 0, 128);
		setpallette(buffer, 128, 128);
	}
}

// lines 993-1017
void fadefromwhite(char far *buffer)
{
	i16 count, count2;
	char fadepallette[768];

	for (count = 0; count < 768; count++) fadepallette[count] = 63;
	for (count = 0; count < 63; count++)
	{
		for (count2 = 0; count2 < 768; count2++)
		{
			--fadepallette[count2];
			if (fadepallette[count2] < buffer[count2]) fadepallette[count2] = buffer[count2];
		}

		if (count < 62 && sys_skip_active()) continue;  // PORT: Skip waits jumps to the end
		setpallette(fadepallette, 0, 128);
		setpallette(fadepallette, 128, 128);
	}
}

// lines 1020-1037
void fadeout(char far *buffer)
{
	i16 count, count2;
	char fadepallette[768];

	for (count = 0; count < 32; count++)
	{
		for (count2 = 0; count2 < 768; count2++)
			fadepallette[count2] = buffer[count2] * (32 - count) / 32;

		if (count < 31 && sys_skip_active()) continue;  // PORT: Skip waits jumps to the end
		setpallette(fadepallette, 0, 128);
		setpallette(fadepallette, 128, 128);
	}
}

// lines 1038-1057: rotate range colours from first down by one
void colorcycle(char far *buffer, i16 first, i16 range)
{
	i16 count;
	char a, b, c;

	first = first * 3;
	range = range * 3;

	a = buffer[first];
	b = buffer[first + 1];
	c = buffer[first + 2];
	for (count = first; count < first + range - 1; count++)
		*(buffer + count) = *(buffer + count + 3);

	*(buffer + first + range - 3) = a;
	*(buffer + first + range - 2) = b;
	*(buffer + first + range - 1) = c;
}

// lines 1074-1092: 12-pixel font from spritebuffer, up to the '@' terminator
void menutext(char far *buffer, i16 x, i16 y)
{
	char letter;
	i16 count;

	letter = buffer[0];
	count = 0;

	while (letter != '@' && letter > 31 && letter < 91)
	{
		if (letter != ' ')
			if (letter > 64) setsprite(spritebuffer + (letter - 65) * 148, x, y, 199, 0);
			else setsprite(spritebuffer + (letter - 48) * 148 + 3848, x, y, 199, 0);
		x += 12;
		count++;
		letter = buffer[count];
	}
}

// lines 1094-1120: text zooming in to 12 pixels, centred on halflength letters
void zoomtext(char far *buffer, i16 halflength)
{
	i16 count2;
	char zoomletter;
	i16 zoomx;
	char lettercount;

	lettercount = 0;
	for (count2 = 30; count2 > 11; count2 -= 2)
	{
		checktimer();
		clearscreen();
		lettercount = 0;
		zoomx = 160 - halflength * 12 - halflength * (count2 - 12);
		zoomletter = buffer[0];
		while (zoomletter != '@')
		{
			if (zoomletter != ' ')
				if (zoomletter > 64)
					incscale(font12 + (zoomletter - 65) * 148, zoomx, 90 - count2 / 2, count2, count2, 12, 12);
				else
					incscale(font12 + (zoomletter - 48) * 148 + 3848, zoomx, 90 - count2 / 2, count2, count2, 12, 12);

			zoomx += count2;
			zoomletter = buffer[++lettercount];
		}
		flipscreen();
		synctimer();
	}
}

// lines 1121-1141: BIOS text output (the text-mode start-up screen)
void text2(char far *buffer, char x, char y, char c)
{
	char i, letter;

	i = 0;
	letter = buffer[0];
	while (letter != '@')
	{
		// PORT: was BIOS INT 10h (set cursor, write character)
		if ((unsigned char)y < 25 && (unsigned char)x < 80)
		{
			sys_textscreen[(unsigned char)y][(unsigned char)x] = letter;
			sys_textattr[(unsigned char)y][(unsigned char)x] = c;
			sys_text_cursor((unsigned char)x, (unsigned char)y);
		}

		if (x++ == 80) { x = 0; y++; }
		letter = buffer[++i];
	}
}
