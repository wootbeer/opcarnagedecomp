// input.cpp -- key presses and gamepads into the emulated keyboard.

#include "sys.h"
#include "CARNAGE.H"

// Send a make or break code through the keyboard interrupt handler.
// index is the keybstatus index (scan code, +128 for E0 keys).
void sys_send_key(int index, int down)
{
	if (index <= 0 || index > 255) return;
	if (index >= 128)
	{
		newkeybhandler(0xE0);
		newkeybhandler((unsigned char)((index - 128) | (down ? 0 : 0x80)));
	}
	else newkeybhandler((unsigned char)(index | (down ? 0 : 0x80)));
}

// Gamepads are mapped onto the keys the game reads:
//
// left stick / d-pad  -> movement keys (and the arrow keys the menus use)
// right stick         -> fire directions (the Advanced control method)
// A / right trigger   -> fire, Enter, Y (yes in the Y/N questions)
// B                   -> Esc, N (no)      X -> Space       Back -> P (pause)
// Y, shoulders        -> weapon cycle (Shift)              Start -> Enter

static unsigned char padheld[256];

void sys_pad_update(const sys_pad *pad)
{
	unsigned char want[256];
	memset(want, 0, sizeof want);
	if (pad)
	{
		const float dead = 0.37f;
		int up = pad->ly < -dead || (pad->buttons & SYS_PAD_UP);
		int down = pad->ly > dead || (pad->buttons & SYS_PAD_DOWN);
		int left = pad->lx < -dead || (pad->buttons & SYS_PAD_LEFT);
		int right = pad->lx > dead || (pad->buttons & SYS_PAD_RIGHT);
		// the configured movement keys, plus the E0 arrow keys the menus read
		if (up) want[keyup] = want[200] = 1;
		if (down) want[keydown] = want[208] = 1;
		if (left) want[keyleft] = want[203] = 1;
		if (right) want[keyright] = want[205] = 1;
		if (pad->ry < -dead) want[keyfireup] = 1;
		if (pad->ry > dead) want[keyfiredown] = 1;
		if (pad->rx < -dead) want[keyfireleft] = 1;
		if (pad->rx > dead) want[keyfireright] = 1;
		if ((pad->buttons & SYS_PAD_A) || pad->rt > 0.5f) want[keyfire] = 1;
		if (pad->buttons & SYS_PAD_A) want[0x1C] = want[0x15] = 1;
		if (pad->buttons & SYS_PAD_START) want[0x1C] = 1;
		if (pad->buttons & SYS_PAD_B) want[0x01] = want[0x31] = 1;
		if (pad->buttons & SYS_PAD_BACK) want[0x19] = 1;
		if (pad->buttons & SYS_PAD_X) want[0x39] = 1;
		if (pad->buttons & (SYS_PAD_Y | SYS_PAD_L1 | SYS_PAD_R1)) want[0x2A] = 1;
	}
	want[0] = 0;
	for (int i = 1; i < 256; i++)
		if (want[i] != padheld[i]) { padheld[i] = want[i]; sys_send_key(i, want[i]); }
}
