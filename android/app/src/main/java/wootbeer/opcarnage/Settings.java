package wootbeer.opcarnage;

import android.content.Context;
import android.content.SharedPreferences;
import android.view.KeyEvent;

/** The app's own settings (the game keeps its own in CONFIG.DAT). */
class Settings {
	// Gamepad actions, as the sys_pad buttons in src/sys/sys.h
	static final int ACTION_NONE = 0, ACTION_FIRE = 1, ACTION_ESC = 2, ACTION_BOMB = 4,
			ACTION_WEAPON = 8, ACTION_PAUSE = 128;
	static final int[] ACTIONS = {ACTION_NONE, ACTION_FIRE, ACTION_ESC, ACTION_BOMB, ACTION_WEAPON,
			ACTION_PAUSE};
	static final String[] ACTION_NAMES = {"None", "Fire", "Esc", "Bomb", "Weapon", "Pause"};

	// The remappable gamepad buttons (Start always opens the menu)
	static final int[] BUTTON_KEYS = {
			KeyEvent.KEYCODE_BUTTON_A, KeyEvent.KEYCODE_BUTTON_B, KeyEvent.KEYCODE_BUTTON_X,
			KeyEvent.KEYCODE_BUTTON_Y, KeyEvent.KEYCODE_BUTTON_L1, KeyEvent.KEYCODE_BUTTON_R1,
			KeyEvent.KEYCODE_BUTTON_L2, KeyEvent.KEYCODE_BUTTON_R2, KeyEvent.KEYCODE_BUTTON_THUMBL,
			KeyEvent.KEYCODE_BUTTON_THUMBR, KeyEvent.KEYCODE_BUTTON_SELECT};
	static final String[] BUTTON_NAMES = {"A", "B", "X", "Y", "L1", "R1", "L2", "R2", "L3", "R3",
			"Select"};
	static final int[] DEFAULT_MAP = {ACTION_FIRE, ACTION_ESC, ACTION_BOMB, ACTION_WEAPON,
			ACTION_WEAPON, ACTION_WEAPON, ACTION_NONE, ACTION_FIRE, ACTION_NONE, ACTION_NONE,
			ACTION_PAUSE};

	static final String[] DISPLAY_NAMES = {"Default", "Stretch"};
	static final String[] TOUCH_NAMES = {"Auto", "Always", "Off"};
	static final int[] VOLUMES = {0, 10, 20, 30, 40, 50, 60, 70, 80, 90, 100};
	static final int[] TOUCH_SIZES = {50, 60, 70, 80, 90, 100, 110, 120, 130, 140, 150, 175, 200};
	static final int[] TOUCH_OPACITIES = {25, 50, 75, 100, 125, 150, 175, 200};

	int display;              // index into DISPLAY_NAMES
	int volume = 100;         // percent
	int touchMode;            // index into TOUCH_NAMES
	int touchSize = 100;      // percent
	int touchOpacity = 100;   // percent
	final int[] map = DEFAULT_MAP.clone();

	private final SharedPreferences prefs;

	Settings(Context context) {
		prefs = context.getSharedPreferences("settings", Context.MODE_PRIVATE);
		display = prefs.getInt("display", 0);
		volume = prefs.getInt("volume", 100);
		touchMode = prefs.getInt("touch_mode", 0);
		touchSize = prefs.getInt("touch_size", 100);
		touchOpacity = prefs.getInt("touch_opacity", 100);
		for (int i = 0; i < map.length; i++) {
			map[i] = prefs.getInt("map_" + BUTTON_NAMES[i], DEFAULT_MAP[i]);
		}
	}

	void save() {
		SharedPreferences.Editor e = prefs.edit();
		e.putInt("display", display);
		e.putInt("volume", volume);
		e.putInt("touch_mode", touchMode);
		e.putInt("touch_size", touchSize);
		e.putInt("touch_opacity", touchOpacity);
		for (int i = 0; i < map.length; i++) {
			e.putInt("map_" + BUTTON_NAMES[i], map[i]);
		}
		e.apply();
	}

	/** Index of a remappable button, or -1. */
	static int buttonIndex(int keyCode) {
		for (int i = 0; i < BUTTON_KEYS.length; i++) {
			if (BUTTON_KEYS[i] == keyCode) {
				return i;
			}
		}
		return -1;
	}

	static int actionIndex(int action) {
		for (int i = 0; i < ACTIONS.length; i++) {
			if (ACTIONS[i] == action) {
				return i;
			}
		}
		return 0;
	}
}
