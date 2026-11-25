// input.cpp -- key presses, gamepads and the touch controls into the
// emulated keyboard.

#include "sys.h"
#include "settings.h"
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

// The gamepad is mapped onto the keys the game reads:
//
// left stick / d-pad  -> movement keys (and the arrow keys the menus use)
// right stick         -> fire directions (the Advanced control method)
// and each remappable button does one of these (Remap Gamepad in the menu):
//   Fire    fire, Enter, Y (yes in the Y/N questions)
//   Esc     Esc, N (no)
//   Bomb    Space
//   Weapon  Shift (next weapon)
//   Pause   P
// The triggers count as the L2 and R2 buttons.

static unsigned char padheld[256];

void sys_pad_update(const sys_pad *pad, unsigned touch)
{
	unsigned char want[256];
	memset(want, 0, sizeof want);
	unsigned act = touch;
	if (pad)
	{
		const float dead = 0.37f;
		unsigned b = pad->buttons;
		if (pad->lt > 0.5f) b |= PAD_BIT(PAD_L2);
		if (pad->rt > 0.5f) b |= PAD_BIT(PAD_R2);
		for (int i = 0; i < PAD_NREMAP; i++)
			if (b & PAD_BIT(i)) act |= ACT_BIT(settings.map[i]);
		if (pad->ly < -dead || (b & PAD_BIT(PAD_UP))) act |= SYS_MOVE_UP;
		if (pad->ly > dead || (b & PAD_BIT(PAD_DOWN))) act |= SYS_MOVE_DOWN;
		if (pad->lx < -dead || (b & PAD_BIT(PAD_LEFT))) act |= SYS_MOVE_LEFT;
		if (pad->lx > dead || (b & PAD_BIT(PAD_RIGHT))) act |= SYS_MOVE_RIGHT;
		if (pad->ry < -dead) want[keyfireup] = 1;
		if (pad->ry > dead) want[keyfiredown] = 1;
		if (pad->rx < -dead) want[keyfireleft] = 1;
		if (pad->rx > dead) want[keyfireright] = 1;
	}
	// the configured movement keys, plus the E0 arrow keys the menus read
	if (act & SYS_MOVE_UP) want[keyup] = want[200] = 1;
	if (act & SYS_MOVE_DOWN) want[keydown] = want[208] = 1;
	if (act & SYS_MOVE_LEFT) want[keyleft] = want[203] = 1;
	if (act & SYS_MOVE_RIGHT) want[keyright] = want[205] = 1;
	if (act & ACT_BIT(ACT_FIRE)) want[keyfire] = want[0x1C] = want[0x15] = 1;
	if (act & ACT_BIT(ACT_ESC)) want[0x01] = want[0x31] = 1;
	if (act & ACT_BIT(ACT_BOMB)) want[0x39] = 1;
	if (act & ACT_BIT(ACT_WEAPON)) want[0x2A] = 1;
	if (act & ACT_BIT(ACT_PAUSE)) want[0x19] = 1;
	want[0] = 0;
	for (int i = 1; i < 256; i++)
		if (want[i] != padheld[i]) { padheld[i] = want[i]; sys_send_key(i, want[i]); }
}
