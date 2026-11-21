// KEYBOARD.CPP -- decompiled from CARNAGE.EXE (Operation Carnage, 1996).
// Keyboard interrupt handler, joystick and mouse.
// keybstatus[] is indexed by scan code (+128 for E0-prefixed keys);
// 248-255 hold the joystick directions and buttons.

#include <iostream.h>
#include <dos.h>
#include "CARNAGE.H"

void interrupt (far *oldkeybhandler)(...) = 0;
char keybstatus[256] = {0};
unsigned char extscancode = 0;
unsigned int jxleft = 0;
unsigned int jxright = 0;
unsigned int jyup = 0;
unsigned int jydown = 0;
unsigned int joyx = 0;
unsigned int joyy = 0;
unsigned int joyb1 = 0;
unsigned int joyb2 = 0;
unsigned int joyb3 = 0;
unsigned int joyb4 = 0;
unsigned int jresistancex = 0;
unsigned int jresistancey = 0;
int mousex = 0;
int mousey = 0;
int mousebutton1 = 0;
int mousebutton2 = 0;
int mousebutton3 = 0;

// lines 35-81
void interrupt newkeybhandler(...)
{
	unsigned char scancode;

	scancode = inportb(0x60);

	if (scancode == 0xE0) extscancode = 1;
	else
	{
		if (scancode == 0x2A && extscancode == 1) ;
		else
		if (scancode >= 128) keybstatus[scancode + (extscancode << 7) - 128] = 0;
		else keybstatus[scancode + (extscancode << 7)] = 1;
		extscancode = 0;
	}

	(*oldkeybhandler)();

	// empty the BIOS keyboard buffer (head = tail)

	asm cli
	asm push es
	asm push di
	asm push ds
	asm push si
	asm push ax
	asm mov ax, 0x40
	asm mov es, ax
	asm mov ds, ax
	asm mov ax, 0x1A
	asm mov di, ax
	asm mov ax, 0x1C
	asm mov si, ax
	asm movsw
	asm pop ax
	asm pop si
	asm pop ds
	asm pop di
	asm pop es
	asm sti
}

// lines 82-85
void installnewhandler(void)
{
	oldkeybhandler = getvect(9);
	setvect(9, newkeybhandler);
}

// lines 86-88
void installoldhandler(void)
{
	setvect(9, oldkeybhandler);
}

// lines 89-127: text-mode calibration, not used by the game
void joystickcalibrate(void)
{
	unsigned int x1, x2, x3, y1, y2, y3;

	cout << "\nJoystick Calibration:";

	cout << "\n\nMove Joystick to Upper left corner and press Button1.";
	do ; while (inportb(0x201) & 0x10);
	joystickgetresistance();
	x1 = jresistancex;
	y1 = jresistancey;
	do ; while ((inportb(0x201) & 0x10) == 0);

	cout << "\n\nCentre Joystick and press Button1.";
	do ; while (inportb(0x201) & 0x10);
	joystickgetresistance();
	x2 = jresistancex;
	y2 = jresistancey;
	do ; while ((inportb(0x201) & 0x10) == 0);

	cout << "\n\nMove Joystick to Lower right corner and press Button1.";
	do ; while (inportb(0x201) & 0x10);
	joystickgetresistance();
	x3 = jresistancex;
	y3 = jresistancey;
	do ; while ((inportb(0x201) & 0x10) == 0);

	cout << "\n" << x1 << " " << x2 << " " << x3;
	jxleft = x1 + (x2 - x1) / 2;
	jxright = x2 + (x3 - x2) / 2;
	jyup = y1 + (y2 - y1) / 2;
	jydown = y2 + (y3 - y2) / 2;

	cout << "\n\nCalibration gave: xl:" << jxleft << " xr:" << jxright << " yu:" << jyup << " yd:" << jydown;
	delay(2000);
}

// lines 128-179: time both joystick axes; returns 1 if no joystick answers
char joystickgetresistance(void)
{
	unsigned int count;
	char value;

	value = 0;

	asm xor ax, ax
	asm mov count, ax
	asm cli

	asm mov dx, 0x201
	asm out dx, al

readloop:
	asm inc count
	asm cmp count, 0
	asm je timeout
	asm in al, dx
	asm push ax
	asm and al, 1
	asm je xdone
	asm mov bx, count
xdone:
	asm pop ax
	asm push ax
	asm and al, 2
	asm je ydone
	asm mov cx, count
ydone:
	asm pop ax
	asm and al, 3
	asm jne readloop

	asm sti
	asm mov jresistancex, bx
	asm mov jresistancey, cx
	value = 0;
	asm jmp short done

timeout:
	asm sti
	value = 1;

done:
	return value;
}

// lines 180-204: read the joystick into keybstatus[248-255], joyx/joyy (0-2) and joyb1-4
void joystickposition(void)
{
	unsigned char status;

	status = inportb(0x201);
	if ((status & 0x10) == 0) keybstatus[255] = 1;
	else keybstatus[255] = 0;
	if ((status & 0x20) == 0) keybstatus[254] = 1;
	else keybstatus[254] = 0;
	if ((status & 0x40) == 0) keybstatus[253] = 1;
	else keybstatus[253] = 0;
	if ((status & 0x80) == 0) keybstatus[252] = 1;
	else keybstatus[252] = 0;
	joyb1 = keybstatus[255];
	joyb2 = keybstatus[254];
	joyb3 = keybstatus[253];
	joyb4 = keybstatus[252];

	joystickgetresistance();
	if (jresistancex < jxleft) { keybstatus[251] = 1; keybstatus[250] = 0; joyx = 0; }
	else if (jresistancex > jxright) { keybstatus[250] = 1; keybstatus[251] = 0; joyx = 2; }
	else { keybstatus[250] = 0; keybstatus[251] = 0; joyx = 1; }
	if (jresistancey < jyup) { keybstatus[249] = 1; keybstatus[248] = 0; joyy = 0; }
	else if (jresistancey > jydown) { keybstatus[248] = 1; keybstatus[249] = 0; joyy = 2; }
	else { keybstatus[248] = 0; keybstatus[249] = 0; joyy = 1; }
}

// lines 206-214
int initmouse(void)
{
	int count;

	asm xor ax, ax
	asm int 0x33
	asm mov count, ax

	return count;
}

// lines 215-228
void getmouse(void)
{
	unsigned int mousebut;

	asm mov ax, 3
	asm int 0x33
	asm mov mousebut, bx
	asm shr cx, 1
	asm mov mousex, cx
	asm mov mousey, dx

	mousebutton1 = mousebut & 1;
	mousebutton2 = (mousebut & 2) >> 1;
	mousebutton3 = (mousebut & 4) >> 2;
}

// lines 229-237
void putmouse(unsigned int x, unsigned int y)
{
	asm mov ax, 4
	asm mov cx, x
	asm shl cx, 1
	asm mov dx, y
	asm int 0x33
}
