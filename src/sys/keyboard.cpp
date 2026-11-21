// keyboard.cpp -- KEYBOARD.CPP for the port. The keyboard "interrupt" is fed
// PC scan codes by the SDL2 shell; its logic is the decompiled handler.
// keybstatus[] is indexed by scan code (+128 for E0-prefixed keys);
// 248-255 hold the joystick directions and buttons.

#include "sys.h"
#include "CARNAGE.H"

volatile char keybstatus[256] = {0};
unsigned char extscancode = 0;
u16 jxleft = 0;
u16 jxright = 0;
u16 jyup = 0;
u16 jydown = 0;
u16 joyx = 0;
u16 joyy = 0;
u16 joyb1 = 0;
u16 joyb2 = 0;
u16 joyb3 = 0;
u16 joyb4 = 0;
u16 jresistancex = 0;
u16 jresistancey = 0;
i16 mousex = 0;
i16 mousey = 0;
i16 mousebutton1 = 0;
i16 mousebutton2 = 0;
i16 mousebutton3 = 0;

volatile unsigned char sys_joyport = 0xFF;
static volatile int handler_installed = 0;

// lines 35-81: one byte from the keyboard controller (port 60h)
void newkeybhandler(unsigned char scancode)
{
	if (!handler_installed) return;

	if (scancode == 0xE0) extscancode = 1;
	else
	{
		if (scancode == 0x2A && extscancode == 1) ;
		else
		if (scancode >= 128) keybstatus[scancode + (extscancode << 7) - 128] = 0;
		else keybstatus[scancode + (extscancode << 7)] = 1;
		extscancode = 0;
	}
}

// lines 82-85
void installnewhandler(void)
{
	handler_installed = 1;
}

// lines 86-88
void installoldhandler(void)
{
	handler_installed = 0;
}

// lines 89-127: text-mode calibration, not used by the game
void joystickcalibrate(void)
{
}

// lines 128-179: time both joystick axes; returns 1 if no joystick answers.
// PORT: the analogue PC joystick isn't emulated; gamepads are mapped to keys
// by the shell instead.
char joystickgetresistance(void)
{
	return 1;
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

	joyx = 1;
	joyy = 1;
}

// lines 206-214: no mouse driver
i16 initmouse(void)
{
	return 0;
}

// lines 215-228
void getmouse(void)
{
}

// lines 229-237
void putmouse(u16 x, u16 y)
{
}
