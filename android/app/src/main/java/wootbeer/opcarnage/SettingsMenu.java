package wootbeer.opcarnage;

import android.content.Context;
import android.graphics.Color;
import android.graphics.drawable.ColorDrawable;
import android.graphics.drawable.StateListDrawable;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.View;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

/**
 * The settings menu, shown over the game (which is paused while it's open). Works with
 * touch and gamepad: up/down to move, left/right or A to change, B to go back.
 */
class SettingsMenu extends FrameLayout {
	interface Listener {
		void settingsChanged();

		void settingsClosed();

		void quit();
	}

	private final Settings settings;
	private final Listener listener;
	private final LinearLayout list;
	private final ScrollView scroll;
	private boolean remapPage;

	SettingsMenu(Context context, Settings settings, Listener listener) {
		super(context);
		this.settings = settings;
		this.listener = listener;
		setBackgroundColor(0xE0000000);
		setClickable(true);   // touches don't go through to the game

		scroll = new ScrollView(context);
		scroll.setFillViewport(false);
		list = new LinearLayout(context);
		list.setOrientation(LinearLayout.VERTICAL);
		list.setPadding(0, dp(16), 0, dp(16));
		scroll.addView(list);
		addView(scroll, new LayoutParams(dp(420), LayoutParams.MATCH_PARENT, Gravity.CENTER_HORIZONTAL));
		setVisibility(GONE);
	}

	boolean isOpen() {
		return getVisibility() == VISIBLE;
	}

	void open() {
		setVisibility(VISIBLE);
		showMain();
	}

	void close() {
		setVisibility(GONE);
		list.removeAllViews();
		listener.settingsClosed();
	}

	// ---- pages ----

	private void showMain() {
		remapPage = false;
		list.removeAllViews();
		title("Settings");
		View first = action("Resume", new Runnable() {
			@Override
			public void run() {
				close();
			}
		});
		choice("Display", Settings.DISPLAY_NAMES, new Value() {
			public int get() { return settings.display; }
			public void set(int i) { settings.display = i; }
		});
		choice("Volume", percents(Settings.VOLUMES), new Value() {
			public int get() { return indexOf(Settings.VOLUMES, settings.volume, 10); }
			public void set(int i) { settings.volume = Settings.VOLUMES[i]; }
		});
		choice("Touch controls", Settings.TOUCH_NAMES, new Value() {
			public int get() { return settings.touchMode; }
			public void set(int i) { settings.touchMode = i; }
		});
		choice("Touch size", percents(Settings.TOUCH_SIZES), new Value() {
			public int get() { return indexOf(Settings.TOUCH_SIZES, settings.touchSize, 5); }
			public void set(int i) { settings.touchSize = Settings.TOUCH_SIZES[i]; }
		});
		choice("Touch opacity", percents(Settings.TOUCH_OPACITIES), new Value() {
			public int get() { return indexOf(Settings.TOUCH_OPACITIES, settings.touchOpacity, 3); }
			public void set(int i) { settings.touchOpacity = Settings.TOUCH_OPACITIES[i]; }
		});
		action("Remap Gamepad", new Runnable() {
			@Override
			public void run() {
				showRemap();
			}
		});
		action("Quit", new Runnable() {
			@Override
			public void run() {
				listener.quit();
			}
		});
		focus(first);
	}

	private void showRemap() {
		remapPage = true;
		list.removeAllViews();
		title("Remap Gamepad");
		View first = null;
		for (int b = 0; b < Settings.BUTTON_KEYS.length; b++) {
			final int button = b;
			View row = choice(Settings.BUTTON_NAMES[b], Settings.ACTION_NAMES, new Value() {
				public int get() { return Settings.actionIndex(settings.map[button]); }
				public void set(int i) { settings.map[button] = Settings.ACTIONS[i]; }
			});
			if (first == null) first = row;
		}
		TextView start = row("Start", "Menu");
		start.setEnabled(false);
		start.setTextColor(Color.GRAY);
		list.addView(start);
		action("Reset to Default", new Runnable() {
			@Override
			public void run() {
				System.arraycopy(Settings.DEFAULT_MAP, 0, settings.map, 0, settings.map.length);
				changed();
				showRemap();
			}
		});
		action("Back", new Runnable() {
			@Override
			public void run() {
				showMain();
			}
		});
		focus(first);
	}

	private void back() {
		if (remapPage) {
			showMain();
		} else {
			close();
		}
	}

	// ---- keys: A picks, B goes back, Start closes ----

	@Override
	public boolean dispatchKeyEvent(KeyEvent event) {
		int key = event.getKeyCode();
		boolean down = event.getAction() == KeyEvent.ACTION_DOWN;
		switch (key) {
			case KeyEvent.KEYCODE_BUTTON_A:
				if (down && event.getRepeatCount() == 0) {
					View f = findFocus();
					if (f != null) {
						f.performClick();
					}
				}
				return true;
			case KeyEvent.KEYCODE_BUTTON_B:
			case KeyEvent.KEYCODE_BACK:
			case KeyEvent.KEYCODE_ESCAPE:
				if (down && event.getRepeatCount() == 0) {
					back();
				}
				return true;
			case KeyEvent.KEYCODE_BUTTON_START:
				if (down && event.getRepeatCount() == 0) {
					close();
				}
				return true;
		}
		return super.dispatchKeyEvent(event);
	}

	// ---- rows ----

	private interface Value {
		int get();

		void set(int i);
	}

	private void title(String text) {
		TextView t = new TextView(getContext());
		t.setText(text);
		t.setTextColor(Color.WHITE);
		t.setTextSize(24);
		t.setGravity(Gravity.CENTER);
		t.setPadding(0, dp(8), 0, dp(16));
		list.addView(t);
	}

	private TextView row(String label, String value) {
		TextView t = new TextView(getContext());
		t.setText(value == null ? label : label + "   " + value);
		t.setTextColor(Color.WHITE);
		t.setTextSize(18);
		t.setGravity(Gravity.CENTER);
		t.setPadding(dp(16), dp(12), dp(16), dp(12));
		t.setFocusable(true);
		t.setFocusableInTouchMode(false);
		t.setClickable(true);
		StateListDrawable bg = new StateListDrawable();
		bg.addState(new int[]{android.R.attr.state_pressed}, new ColorDrawable(0x55FFFFFF));
		bg.addState(new int[]{android.R.attr.state_focused}, new ColorDrawable(0x33FFFFFF));
		bg.addState(new int[]{}, new ColorDrawable(Color.TRANSPARENT));
		t.setBackground(bg);
		return t;
	}

	private View action(String label, final Runnable run) {
		TextView t = row(label, null);
		t.setOnClickListener(new OnClickListener() {
			@Override
			public void onClick(View v) {
				run.run();
			}
		});
		list.addView(t);
		return t;
	}

	private View choice(final String label, final String[] names, final Value value) {
		final TextView t = row(label, "< " + names[value.get()] + " >");
		t.setOnClickListener(new OnClickListener() {
			@Override
			public void onClick(View v) {
				step(t, label, names, value, 1);
			}
		});
		t.setOnKeyListener(new OnKeyListener() {
			@Override
			public boolean onKey(View v, int keyCode, KeyEvent event) {
				if (event.getAction() != KeyEvent.ACTION_DOWN) {
					return false;
				}
				if (keyCode == KeyEvent.KEYCODE_DPAD_LEFT) {
					step(t, label, names, value, -1);
					return true;
				}
				if (keyCode == KeyEvent.KEYCODE_DPAD_RIGHT) {
					step(t, label, names, value, 1);
					return true;
				}
				return false;
			}
		});
		list.addView(t);
		return t;
	}

	private void step(TextView t, String label, String[] names, Value value, int by) {
		int i = (value.get() + by + names.length) % names.length;
		value.set(i);
		t.setText(label + "   < " + names[i] + " >");
		changed();
	}

	private void changed() {
		settings.save();
		listener.settingsChanged();
	}

	private void focus(View v) {
		if (v != null) {
			v.requestFocus();
		}
		scroll.scrollTo(0, 0);
	}

	// ---- helpers ----

	private static String[] percents(int[] values) {
		String[] s = new String[values.length];
		for (int i = 0; i < values.length; i++) {
			s[i] = values[i] + "%";
		}
		return s;
	}

	private static int indexOf(int[] values, int v, int fallback) {
		for (int i = 0; i < values.length; i++) {
			if (values[i] == v) {
				return i;
			}
		}
		return fallback;
	}

	private int dp(float v) {
		return (int) TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, v,
				getResources().getDisplayMetrics());
	}
}
