// GLIB1.CPP -- decompiled from CARNAGE.EXE (Operation Carnage, 1996).
// Mode 13h graphics: two 64000-byte off-screen pages (screen1 = the frame
// being built, screen2 = the background), sprites, palette and text.
// Sprite data: byte 0 = width, byte 2 = height, pixels from byte 4, 0 = clear.

#include <iostream.h>
#include <dos.h>
#include "CARNAGE.H"

int error = 0;
unsigned int screen1seg = 0;
unsigned int screen2seg = 0;

// lines 69-93: allocate the two off-screen pages (8000 paragraphs) from DOS
int screensetup(void)
{
	unsigned int output;

	asm push ax
	asm push bx
	asm mov ah, 0x48
	asm mov bx, 0x1F40
	asm int 0x21
	asm mov output, bx
	asm mov screen1seg, ax
	asm pop bx
	asm pop ax

	screen2seg = screen1seg + 4000;
	if (output != 8000)
	{
		cout << "\nError in Screensetup. Return values are\n";
		cout << "BX:" << output << "  AX:" << screen1seg;
		cin >> error;
		return 1;
	}
	return 0;
}

// lines 94-111
void clearscreen(void)
{
	asm push es
	asm push di
	asm xor ax, ax
	asm mov cx, 32000
	asm mov es, screen1seg
	asm xor di, di

clearloop:
	asm mov es:[di], ax
	asm add di, 2
	asm loop clearloop
	asm pop di
	asm pop es
}

// lines 112-129
void clearbkg(void)
{
	asm push es
	asm push di
	asm xor ax, ax
	asm mov cx, 32000
	asm mov es, screen2seg
	asm xor di, di

clearloop:
	asm mov es:[di], ax
	asm add di, 2
	asm loop clearloop
	asm pop di
	asm pop es
}

// lines 130-155: background page -> frame page
void copybackground(void)
{
	asm push ax
	asm push es
	asm push ds
	asm push si
	asm push di
	asm push cx
	asm cld
	asm mov ax, screen1seg
	asm mov es, ax
	asm mov ax, screen2seg
	asm mov ds, ax
	asm xor si, si
	asm xor di, di
	asm mov cx, 32000
	asm rep movsw
	asm pop cx
	asm pop di
	asm pop si
	asm pop ds
	asm pop es
	asm pop ax
}

// lines 156-187: frame page -> video memory
void flipscreen(void)
{
	asm push di
	asm push si
	asm push ds
	asm push es
	asm cld

	asm mov ax, 0xA000
	asm mov es, ax
	asm mov ax, screen1seg
	asm mov ds, ax
	asm xor si, si
	asm xor di, di
	asm mov cx, 32000

	asm rep movsw

	asm pop es
	asm pop ds
	asm pop si
	asm pop di
}

// lines 188-315: draw a sprite into the frame page, clipped to the screen and to
// rows above ymax. splitterval > 0 draws every (splitterval+1)th row, centred
// (the splitter-explosion effect).
void setsprite(char far *buffer, int x, int y, int ymax, char splitterval)
{
	unsigned int x2, y2, goffs, loffs;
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
			int newy = y - height / 2 * splitterval;
			int skippedlines = 0;
			if (newy < 0)
			{
				skippedlines = -newy / (splitterval + 1) + 1;
				goffs += skippedlines * width;
				newy = newy + skippedlines * (splitterval + 1);
			}
			y2 = newy;
			height2 = (ymax - y2) / (splitterval + 1);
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

		unsigned int bsegment = FP_SEG(buffer);
		unsigned int boffset = FP_OFF(buffer);

		asm push es
		asm push di
		asm push ds
		asm push si
		asm cld

		asm xor di, di
		asm mov ax, screen1seg
		asm mov es, ax
		asm mov bx, x2
		asm mov dx, y2
		asm push bx
		asm mov bx, dx
		asm mov dh, dl
		asm xor dl, dl
		asm shl bx, 6
		asm add dx, bx
		asm pop bx
		asm add bx, dx
		asm mov di, bx

		asm mov ds, bsegment
		asm mov si, boffset
		asm mov ax, goffs
		asm add si, ax

		asm xor ah, ah
		asm mov al, splitterval
		asm mov bh, splitterval
		asm xor bl, bl
		asm shl ax, 6
		asm add bx, ax

		asm xor dx, dx
		asm mov dl, width2
		asm add bx, 320
		asm sub bx, dx
		asm mov dh, height2

		asm xor cx, cx
lineloop:
		asm mov cl, dl

pixelloop:
		asm lodsb
		asm or al, al
		asm je skippixel
		asm mov es:[di], al

skippixel:
		asm inc di
		asm loop pixelloop
		asm add di, bx
		asm push bx
		asm mov bx, loffs
		asm add si, bx
		asm pop bx
		asm dec dh
		asm jne lineloop

		asm pop si
		asm pop ds
		asm pop di
		asm pop es
	}
}

// lines 317-446: draw a sprite into video memory, clipped to the screen and to
// rows above ymax. splitterval > 0 draws every (splitterval+1)th row, centred
// (the splitter-explosion effect).
void videosprite(char far *buffer, int x, int y, int ymax, char splitterval)
{
	unsigned int x2, y2, goffs, loffs;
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
			int newy = y - height / 2 * splitterval;
			int skippedlines = 0;
			if (newy < 0)
			{
				skippedlines = -newy / (splitterval + 1) + 1;
				goffs += skippedlines * width;
				newy = newy + skippedlines * (splitterval + 1);
			}
			y2 = newy;
			height2 = (ymax - y2) / (splitterval + 1);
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

		unsigned int bsegment = FP_SEG(buffer);
		unsigned int boffset = FP_OFF(buffer);

		asm push es
		asm push di
		asm push ds
		asm push si
		asm cld

		asm xor di, di
		asm mov ax, 0xA000
		asm mov es, ax
		asm mov bx, x2
		asm mov dx, y2
		asm push bx
		asm mov bx, dx
		asm mov dh, dl
		asm xor dl, dl
		asm shl bx, 6
		asm add dx, bx
		asm pop bx
		asm add bx, dx
		asm mov di, bx

		asm mov ds, bsegment
		asm mov si, boffset
		asm mov ax, goffs
		asm add si, ax

		asm xor ah, ah
		asm mov al, splitterval
		asm mov bh, splitterval
		asm xor bl, bl
		asm shl ax, 6
		asm add bx, ax

		asm xor dx, dx
		asm mov dl, width2
		asm add bx, 320
		asm sub bx, dx
		asm mov dh, height2

		asm xor cx, cx
lineloop:
		asm mov cl, dl

pixelloop:
		asm lodsb
		asm or al, al
		asm je skippixel
		asm mov es:[di], al

skippixel:
		asm inc di
		asm loop pixelloop
		asm add di, bx
		asm push bx
		asm mov bx, loffs
		asm add si, bx
		asm pop bx
		asm dec dh
		asm jne lineloop

		asm pop si
		asm pop ds
		asm pop di
		asm pop es
	}
}

// lines 450-555: draw a sprite into the background page
void bkgsprite(char far *buffer, int x, int y, int maxy)
{
	unsigned int x2, y2, goffs, loffs;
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

		unsigned int bsegment = FP_SEG(buffer);
		unsigned int boffset = FP_OFF(buffer);

		asm push es
		asm push di
		asm push ds
		asm push si
		asm cld

		asm xor di, di
		asm mov ax, screen2seg
		asm mov es, ax
		asm mov bx, x2
		asm mov dx, y2
		asm push bx
		asm mov bx, dx
		asm mov dh, dl
		asm xor dl, dl
		asm shl bx, 6
		asm add dx, bx
		asm pop bx
		asm add bx, dx
		asm mov di, bx

		asm mov ds, bsegment
		asm mov si, boffset
		asm mov ax, goffs
		asm add si, ax
		asm xor dx, dx
		asm mov dl, width2
		asm mov bx, 320
		asm sub bx, dx
		asm mov dh, height2

		asm xor cx, cx
lineloop:
		asm mov cl, dl

pixelloop:
		asm lodsb
		asm or al, al
		asm je skippixel
		asm mov es:[di], al

skippixel:
		asm inc di
		asm loop pixelloop
		asm add di, bx
		asm push bx
		asm mov bx, loffs
		asm add si, bx
		asm pop bx
		asm dec dh
		asm jne lineloop

		asm pop si
		asm pop ds
		asm pop di
		asm pop es
	}
}

// lines 559-662: restore a rectangle of the frame page from the background
void erasesprite(int x, int y, unsigned char width, unsigned char height, int ymax, char splitterval)
{
	unsigned int x2, y2;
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
			int newy = y - height / 2 * splitterval;
			int skippedlines = 0;
			if (newy < 0)
			{
				skippedlines = -newy / (splitterval + 1) + 1;
				newy = newy + skippedlines * (splitterval + 1);
			}
			y2 = newy;
			height2 = (ymax - y2) / (splitterval + 1);
			if (height2 > height - skippedlines) height2 = height - skippedlines;
		}

		if (x < 0)
		{
			x2 = 0;
			width2 = width + x;
		}
		else if (x + width > 320)
			width2 = 320 - x;

		asm push es
		asm push di
		asm push ds
		asm push si
		asm cld

		asm xor di, di
		asm xor si, si
		asm mov ax, screen1seg
		asm mov es, ax
		asm mov ax, screen2seg
		asm mov ds, ax

		asm mov bx, x2
		asm mov dx, y2
		asm push bx
		asm mov bx, dx
		asm mov dh, dl
		asm xor dl, dl
		asm shl bx, 6
		asm add dx, bx
		asm pop bx
		asm add bx, dx
		asm mov di, bx
		asm mov si, bx

		asm xor ah, ah
		asm mov al, splitterval
		asm mov bh, splitterval
		asm xor bl, bl
		asm shl ax, 6
		asm add bx, ax

		asm xor dx, dx
		asm mov dl, width2
		asm add bx, 320
		asm sub bx, dx
		asm mov dh, height2
		asm xor cx, cx

lineloop:
		asm mov cl, dl
		asm rep movsb
		asm add si, bx
		asm add di, bx
		asm dec dh
		asm jne lineloop

		asm pop si
		asm pop ds
		asm pop di
		asm pop es
	}
}

// lines 665-737: set number colours from first, after waiting for a retrace
void setpallette(char far *buffer, int first, int number)
{
	unsigned int bsegment, boffset;

	bsegment = FP_SEG(buffer);
	boffset = FP_OFF(buffer);

	asm mov ah, 0x10
	asm mov al, 0x18
	asm mov bl, 0xFF
	asm int 0x10

waitretrace1:
	asm mov dx, 0x3DA
	asm in al, dx
	asm test al, 8
	asm jne waitretrace1

waitretrace2:
	asm mov dx, 0x3DA
	asm in al, dx
	asm test al, 8
	asm je waitretrace2

	asm push di
	asm push ds
	asm push si
	asm push es

	asm mov cx, number
	asm add cx, number
	asm add cx, number

	asm mov ds, bsegment
	asm mov si, boffset
	asm add si, first
	asm add si, first
	asm add si, first

	asm cld
	asm mov dx, 0x3C8
	asm mov ax, first
	asm out dx, al

	asm mov dx, 0x3C9
	asm rep outsb

	asm pop es
	asm pop si
	asm pop ds
	asm pop di
}

// lines 738-747
void setscreen(char mode)
{
	asm push ax
	asm mov ah, 0
	asm mov al, mode
	asm int 0x10
	asm pop ax
}

// lines 748-777: straight to video memory
void putpixel(int x, int y, char c)
{
	asm push es
	asm push di

	asm xor di, di
	asm mov ax, 0xA000
	asm mov es, ax
	asm mov bx, x
	asm mov dx, y
	asm push bx
	asm mov bx, dx
	asm mov dh, dl
	asm xor dl, dl
	asm shl bx, 6
	asm add dx, bx
	asm pop bx
	asm add bx, dx
	asm mov di, bx

	asm mov ah, c
	asm mov es:[di], ah
	asm pop di
	asm pop es
}

// lines 778-849: the player's 2x2 shot, its two frames alternating
void setpshot(int x, int y)
{
	static char count = 0;

	asm push es
	asm push di
	asm push ds
	asm push si

	asm cld

	asm xor di, di
	asm mov ax, screen1seg
	asm mov es, ax
	asm mov bx, x
	asm cmp bx, 0
	asm jl done
	asm cmp bx, 318
	asm jge done
	asm mov dx, y
	asm cmp dx, 0
	asm jl done
	asm cmp dx, 191
	asm jge done
	asm push bx
	asm mov bx, dx
	asm mov dh, dl
	asm xor dl, dl
	asm shl bx, 6
	asm add dx, bx
	asm pop bx
	asm add bx, dx
	asm mov di, bx

	asm mov al, count
	asm or al, al
	asm je secondframe
	asm mov ax, 0x0E04
	asm mov es:[di], ax
	asm add di, 320
	asm mov ax, 0x040E
	asm mov es:[di], ax
	asm mov count, 0
	asm jmp short done

secondframe:
	asm mov ax, 0x040E
	asm mov es:[di], ax
	asm add di, 320
	asm mov ax, 0x0E04
	asm mov es:[di], ax
	asm mov count, 1

done:
	asm pop si
	asm pop ds
	asm pop di
	asm pop es
}

// lines 851-904
void erasepshot(int x, int y)
{
	asm push es
	asm push di
	asm push ds
	asm push si

	asm xor di, di
	asm mov ax, screen1seg
	asm mov es, ax
	asm mov ax, screen2seg
	asm mov ds, ax
	asm mov bx, x
	asm cmp bx, 0
	asm jl done
	asm cmp bx, 318
	asm jge done
	asm mov dx, y
	asm cmp dx, 0
	asm jl done
	asm cmp dx, 191
	asm jge done
	asm push bx
	asm mov bx, dx
	asm mov dh, dl
	asm xor dl, dl
	asm shl bx, 6
	asm add dx, bx
	asm pop bx
	asm add bx, dx
	asm mov di, bx
	asm mov si, bx

	asm movsw
	asm add di, 318
	asm add si, 318
	asm movsw

done:
	asm pop si
	asm pop ds
	asm pop di
	asm pop es
}

// lines 905-948: draw an olddx x olddy sprite scaled to newdx x newdy
// (sizes in 1/1000 steps)
void incscale(char far *buffer, int startx, int starty, int newdx, int newdy, int olddx, int olddy)
{
	int count, count2, i, j;
	void far *screenaddress2;
	int cx, cy, dcx, dcy;
	char far *screenaddress;
	int count3;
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
	int count, count2;
	char fadepallette[768];

	for (count = 0; count < 32; count++)
	{
		for (count2 = 0; count2 < 768; count2++)
			fadepallette[count2] = buffer[count2] * count / 32;

		setpallette(fadepallette, 0, 128);
		setpallette(fadepallette, 128, 128);
	}
}

// lines 969-991: note this changes buffer itself
void fade2white(char far *buffer)
{
	int count, count2;

	for (count = 0; count < 23; count++)
	{
		for (count2 = 0; count2 < 768; count2++)
		{
			buffer[count2] += 3;
			if (buffer[count2] > 63) buffer[count2] = 63;
		}

		setpallette(buffer, 0, 128);
		setpallette(buffer, 128, 128);
	}
}

// lines 993-1017
void fadefromwhite(char far *buffer)
{
	int count, count2;
	char fadepallette[768];

	for (count = 0; count < 768; count++) fadepallette[count] = 63;
	for (count = 0; count < 63; count++)
	{
		for (count2 = 0; count2 < 768; count2++)
		{
			--fadepallette[count2];
			if (fadepallette[count2] < buffer[count2]) fadepallette[count2] = buffer[count2];
		}

		setpallette(fadepallette, 0, 128);
		setpallette(fadepallette, 128, 128);
	}
}

// lines 1020-1037
void fadeout(char far *buffer)
{
	int count, count2;
	char fadepallette[768];

	for (count = 0; count < 32; count++)
	{
		for (count2 = 0; count2 < 768; count2++)
			fadepallette[count2] = buffer[count2] * (32 - count) / 32;

		setpallette(fadepallette, 0, 128);
		setpallette(fadepallette, 128, 128);
	}
}

// lines 1038-1057: rotate range colours from first down by one
void colorcycle(char far *buffer, int first, int range)
{
	int count;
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
void menutext(char far *buffer, int x, int y)
{
	char letter;
	int count;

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
void zoomtext(char far *buffer, int halflength)
{
	int count2;
	char zoomletter;
	int zoomx;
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

// lines 1121-1141: BIOS text output (text mode start-up screen)
void text2(char far *buffer, char x, char y, char c)
{
	char i, letter;

	i = 0;
	letter = buffer[0];
	while (letter != '@')
	{
		asm mov ah, 2
		asm mov bh, 0
		asm mov dh, y
		asm mov dl, x
		asm int 0x10
		asm mov ah, 9
		asm mov bh, 0
		asm mov cx, 1
		asm mov al, letter
		asm mov bl, c
		asm int 0x10

		if (x++ == 80) { x = 0; y++; }
		letter = buffer[++i];
	}
}
