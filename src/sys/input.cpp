// input.cpp -- key presses, gamepads and the touch controls into the
// emulated keyboard.

#include "sys.h"
#include "settings.h"
#include "CARNAGE.H"
#include <math.h>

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

// ---- aiming (Controls) ------------------------------------------------------

static volatile int pad_aim = -1, pad_fire, mouse_aim = -1, mouse_fire, touch_aim = -1;
static volatile int game_paused;

void sys_game_paused(int on)
{
	game_paused = on;
}

// 0-15 from a direction (0 up, clockwise), or every other one for 8
static int aim_from(float x, float y)
{
	float a = atan2f(x, -y);
	if (a < 0) a += 6.2831853f;
	if (settings.aim16) return (int)lrintf(a / 6.2831853f * 16) & 15;
	return ((int)lrintf(a / 6.2831853f * 8) & 7) * 2;
}

void sys_mouse_aim(float dx, float dy, int fire)
{
	if (dx == 0 && dy == 0) { mouse_aim = -1; return; }
	mouse_aim = aim_from(dx, dy);
	mouse_fire = fire;
}

// Touch fire as an aim stick: the way it's pushed, or no push (dx = dy = 0)
void sys_touch_aim(float dx, float dy)
{
	touch_aim = dx == 0 && dy == 0 ? -1 : aim_from(dx, dy);
}

int sys_aim_dir(void)
{
	if (pad_aim >= 0) return pad_aim;
	if (touch_aim >= 0) return touch_aim;
	return mouse_aim;
}

int sys_aim_fires(void)
{
	if (pad_aim >= 0) return pad_fire;
	if (touch_aim >= 0) return 1;
	return mouse_fire;
}

int sys_shot_dir(int shootrotation)
{
	int d = sys_aim_dir();
	return d >= 0 ? d : shootrotation * 2;
}

// The gamepad is mapped onto the keys the game reads:
//
// left stick / d-pad  -> movement keys (and the arrow keys the menus use)
// right stick         -> aim, and fire (Controls: Right stick, Swap sticks)
// and in the rooms each remappable button does one of these (Remap Gamepad):
//   Fire    fire, Enter, Y
//   Esc     Esc
//   Bomb    Space
//   Weapon  Shift (next weapon)
//   Pause   P
// The triggers count as the L2 and R2 buttons. The game's menus, its pause
// screen and its quit question have fixed buttons (below).

static unsigned char padheld[256];
static volatile int hold_off;   // set from the game thread: held buttons go stale

void sys_pad_hold_off(void)
{
	hold_off = 1;
}

void sys_pad_update(const sys_pad *pad, unsigned touch)
{
	unsigned char want[256];
	memset(want, 0, sizeof want);
	unsigned act = touch;
	// a button held when the game changes state (pause, the abort question)
	// or when the settings close does nothing more until it's let go, so the
	// A that picked Resume doesn't also answer the game
	static int last_state = -1;
	static unsigned stale;
	if (!pad || hold_off) { last_state = -1; hold_off = 0; }   // the settings are open (or no gamepad), or a skip
	if (pad)
	{
		const float dead = settings.dead_zone / 100.0f;
		unsigned b = pad->buttons;
		float ls = settings.left_sens / 100.0f, rs = settings.right_sens / 100.0f;
		float mx = pad->lx * ls, my = pad->ly * ls, ax = pad->rx * rs, ay = pad->ry * rs;
		if (settings.swap_sticks)   // the sliders follow the sticks, not what they do
		{
			mx = pad->rx * rs; my = pad->ry * rs;
			ax = pad->lx * ls; ay = pad->ly * ls;
		}
		if (pad->lt > 0.5f) b |= PAD_BIT(PAD_L2);
		if (pad->rt > 0.5f) b |= PAD_BIT(PAD_R2);
		int state = game_paused ? game_paused : sys_playfield_on ? 3 : 4;
		if (state != last_state) { stale = b; last_state = state; }
		stale &= b;
		b &= ~stale;
		if (game_paused == 1)
		{
			// the pause screen: A, B, Start and Pause resume (P); Esc there
			// would go on to quit the game
			if (b & (PAD_BIT(PAD_A) | PAD_BIT(PAD_B) | PAD_BIT(PAD_START))) want[0x19] = 1;
			for (int i = 0; i < PAD_NREMAP; i++)
				if ((b & PAD_BIT(i)) && settings.map[i] == ACT_PAUSE) want[0x19] = 1;
		}
		else if (game_paused == 2)
		{
			// "abort game, are you sure?": A yes, B and Start no
			if (b & PAD_BIT(PAD_A)) want[0x15] = 1;
			if (b & (PAD_BIT(PAD_B) | PAD_BIT(PAD_START))) want[0x31] = 1;
		}
		else if (sys_playfield_on)
		{
			// in the rooms: the buttons as remapped
			for (int i = 0; i < PAD_NREMAP; i++)
				if (b & PAD_BIT(i)) act |= ACT_BIT(settings.map[i]);
		}
		else
		{
			// the game's menus and screens, the modern way: A and Start
			// confirm (Enter, and Y for the yes/no questions), B goes back (Esc, N)
			if (b & (PAD_BIT(PAD_A) | PAD_BIT(PAD_START))) want[0x1C] = want[0x15] = 1;
			if (b & PAD_BIT(PAD_B)) want[0x01] = want[0x31] = 1;
		}
		if (my < -dead || (b & PAD_BIT(PAD_UP))) act |= SYS_MOVE_UP;
		if (my > dead || (b & PAD_BIT(PAD_DOWN))) act |= SYS_MOVE_DOWN;
		if (mx < -dead || (b & PAD_BIT(PAD_LEFT))) act |= SYS_MOVE_LEFT;
		if (mx > dead || (b & PAD_BIT(PAD_RIGHT))) act |= SYS_MOVE_RIGHT;
		// the aim stick: the direction while it's pushed past the dead zone
		if (settings.aim_stick != AIM_OFF && ax * ax + ay * ay > dead * dead)
		{
			pad_aim = aim_from(ax, ay);
			pad_fire = settings.aim_stick == AIM_FIRE;
		}
		else pad_aim = -1;
	}
	else pad_aim = -1;
	// the touch controls on the pause screen and the abort question
	if (game_paused == 1 && (act & (ACT_BIT(ACT_FIRE) | ACT_BIT(ACT_ESC))))
	{
		want[0x19] = 1;
		act &= ~(ACT_BIT(ACT_FIRE) | ACT_BIT(ACT_ESC));
	}
	if (game_paused == 2)
	{
		if (act & ACT_BIT(ACT_FIRE)) want[0x15] = 1;
		if (act & ACT_BIT(ACT_ESC)) want[0x31] = 1;
		act &= ~(ACT_BIT(ACT_FIRE) | ACT_BIT(ACT_ESC));
	}
	// the configured movement keys, plus the E0 arrow keys the menus read
	if (act & SYS_MOVE_UP) want[keyup] = want[200] = 1;
	if (act & SYS_MOVE_DOWN) want[keydown] = want[208] = 1;
	if (act & SYS_MOVE_LEFT) want[keyleft] = want[203] = 1;
	if (act & SYS_MOVE_RIGHT) want[keyright] = want[205] = 1;
	if (act & ACT_BIT(ACT_FIRE)) want[keyfire] = want[0x1C] = want[0x15] = 1;
	if (act & ACT_BIT(ACT_ESC)) want[0x01] = 1;
	if (act & ACT_BIT(ACT_BOMB)) want[0x39] = 1;
	if (act & ACT_BIT(ACT_WEAPON)) want[0x2A] = 1;
	if (act & ACT_BIT(ACT_PAUSE)) want[0x19] = 1;
	want[0] = 0;
	for (int i = 1; i < 256; i++)
		if (want[i] != padheld[i]) { padheld[i] = want[i]; sys_send_key(i, want[i]); }
}
