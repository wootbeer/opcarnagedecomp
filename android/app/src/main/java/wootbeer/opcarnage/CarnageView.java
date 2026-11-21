package wootbeer.opcarnage;

import android.content.Context;
import android.hardware.input.InputManager;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.text.InputType;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.inputmethod.BaseInputConnection;
import android.view.inputmethod.EditorInfo;
import android.view.inputmethod.InputConnection;
import android.view.inputmethod.InputMethodManager;

/**
 * The game's screen. Drawing happens on a native render thread (android_main.cpp); this
 * view hands it the surface and passes on keys, touches, the gamepad and pause/resume, and
 * shows the on-screen keyboard when the game asks for letters.
 */
public class CarnageView extends SurfaceView implements SurfaceHolder.Callback,
		InputManager.InputDeviceListener {
	// Gamepad buttons, as sys_pad in src/sys/sys.h
	private static final int PAD_A = 1, PAD_B = 2, PAD_X = 4, PAD_Y = 8, PAD_L1 = 16, PAD_R1 = 32,
			PAD_START = 64, PAD_BACK = 128, PAD_UP = 256, PAD_DOWN = 512, PAD_LEFT = 1024,
			PAD_RIGHT = 2048;

	private final CarnageActivity activity;
	private final Handler mainHandler = new Handler(Looper.getMainLooper());
	private final InputManager inputManager;
	private final InputMethodManager imm;
	private boolean textInput;
	private int padButtons, padHat;
	private boolean padL2, padR2;
	private float lx, ly, rx, ry, lt, rt;
	private boolean padConnected;

	public CarnageView(CarnageActivity activity) {
		super(activity);
		this.activity = activity;
		getHolder().addCallback(this);
		setFocusable(true);
		setFocusableInTouchMode(true);
		if (Build.VERSION.SDK_INT >= 26) {
			setDefaultFocusHighlightEnabled(false);
		}
		imm = (InputMethodManager) activity.getSystemService(Context.INPUT_METHOD_SERVICE);
		inputManager = (InputManager) activity.getSystemService(Context.INPUT_SERVICE);
		if (inputManager != null) {
			inputManager.registerInputDeviceListener(this, mainHandler);
		}
		scanForGamepads();
		nativeStart(activity, this, activity.getFilesDir().getAbsolutePath(),
				getResources().getDisplayMetrics().density);
	}

	public void pause() {
		nativePause(true);
	}

	public void resume() {
		nativePause(false);
	}

	// ---- surface ----

	@Override
	public void surfaceCreated(SurfaceHolder holder) {
		nativeSurface(holder.getSurface());
	}

	@Override
	public void surfaceChanged(SurfaceHolder holder, int format, int width, int height) {
		// the render thread reads the size every frame
	}

	@Override
	public void surfaceDestroyed(SurfaceHolder holder) {
		nativeSurface(null);
	}

	// ---- gamepads ----

	private static boolean isGamepad(InputDevice device) {
		if (device == null || device.isVirtual()) {
			return false;
		}
		int sources = device.getSources();
		return (sources & InputDevice.SOURCE_GAMEPAD) == InputDevice.SOURCE_GAMEPAD
				|| (sources & InputDevice.SOURCE_JOYSTICK) == InputDevice.SOURCE_JOYSTICK;
	}

	private void scanForGamepads() {
		boolean found = false;
		for (int id : InputDevice.getDeviceIds()) {
			found |= isGamepad(InputDevice.getDevice(id));
		}
		padConnected = found;
		sendPad();
	}

	@Override
	public void onInputDeviceAdded(int deviceId) {
		scanForGamepads();
	}

	@Override
	public void onInputDeviceRemoved(int deviceId) {
		scanForGamepads();
	}

	@Override
	public void onInputDeviceChanged(int deviceId) {
		scanForGamepads();
	}

	private static boolean fromGamepad(int source) {
		return (source & InputDevice.SOURCE_GAMEPAD) == InputDevice.SOURCE_GAMEPAD
				|| (source & InputDevice.SOURCE_JOYSTICK) == InputDevice.SOURCE_JOYSTICK;
	}

	private void sendPad() {
		nativePad(padConnected, padButtons | padHat, lx, ly, rx, ry,
				padL2 ? 1f : lt, padR2 ? 1f : rt);
	}

	/** A gamepad button, or 0 if this key isn't one. */
	private static int padButton(int keyCode) {
		switch (keyCode) {
			case KeyEvent.KEYCODE_BUTTON_A: return PAD_A;
			case KeyEvent.KEYCODE_BUTTON_B: return PAD_B;
			case KeyEvent.KEYCODE_BACK: return PAD_B;
			case KeyEvent.KEYCODE_BUTTON_X: return PAD_X;
			case KeyEvent.KEYCODE_BUTTON_Y: return PAD_Y;
			case KeyEvent.KEYCODE_BUTTON_L1: return PAD_L1;
			case KeyEvent.KEYCODE_BUTTON_R1: return PAD_R1;
			case KeyEvent.KEYCODE_BUTTON_START: return PAD_START;
			case KeyEvent.KEYCODE_BUTTON_SELECT: return PAD_BACK;
			case KeyEvent.KEYCODE_DPAD_UP: return PAD_UP;
			case KeyEvent.KEYCODE_DPAD_DOWN: return PAD_DOWN;
			case KeyEvent.KEYCODE_DPAD_LEFT: return PAD_LEFT;
			case KeyEvent.KEYCODE_DPAD_RIGHT: return PAD_RIGHT;
			default: return 0;
		}
	}

	private boolean handleKey(int keyCode, KeyEvent event, boolean down) {
		if (fromGamepad(event.getSource())) {
			if (keyCode == KeyEvent.KEYCODE_BUTTON_L2 || keyCode == KeyEvent.KEYCODE_BUTTON_R2) {
				if (keyCode == KeyEvent.KEYCODE_BUTTON_L2) padL2 = down;
				else padR2 = down;
				sendPad();
				return true;
			}
			int bit = padButton(keyCode);
			if (bit != 0) {
				if (down) padButtons |= bit;
				else padButtons &= ~bit;
				sendPad();
				return true;
			}
		}
		if (down && event.getRepeatCount() > 0) {
			// the PC keyboard repeats too, but the game only looks at held keys
			return nativeKey(keyCode, true);
		}
		return nativeKey(keyCode, down);
	}

	@Override
	public boolean onKeyDown(int keyCode, KeyEvent event) {
		return handleKey(keyCode, event, true) || super.onKeyDown(keyCode, event);
	}

	@Override
	public boolean onKeyUp(int keyCode, KeyEvent event) {
		return handleKey(keyCode, event, false) || super.onKeyUp(keyCode, event);
	}

	// ---- touch ----

	@Override
	public boolean onTouchEvent(MotionEvent event) {
		int action = event.getActionMasked();
		switch (action) {
			case MotionEvent.ACTION_DOWN:
			case MotionEvent.ACTION_POINTER_DOWN:
			case MotionEvent.ACTION_UP:
			case MotionEvent.ACTION_POINTER_UP: {
				int i = event.getActionIndex();
				nativeTouch(action, event.getPointerId(i), event.getX(i), event.getY(i));
				break;
			}
			case MotionEvent.ACTION_MOVE:
				for (int i = 0; i < event.getPointerCount(); i++) {
					nativeTouch(action, event.getPointerId(i), event.getX(i), event.getY(i));
				}
				break;
			case MotionEvent.ACTION_CANCEL:
				nativeTouch(action, 0, 0, 0);
				break;
		}
		// tap to bring the keyboard back if it was closed while typing
		if (textInput && action == MotionEvent.ACTION_UP) {
			showKeyboard();
		}
		return true;
	}

	// ---- on-screen keyboard ----

	/** Called from the render thread when the game starts or stops asking for letters. */
	@SuppressWarnings("unused")
	public void setTextInput(final boolean on) {
		mainHandler.post(new Runnable() {
			@Override
			public void run() {
				textInput = on;
				if (imm == null) {
					return;
				}
				if (on) {
					showKeyboard();
				} else {
					imm.hideSoftInputFromWindow(getWindowToken(), 0);
					activity.setImmersive();
				}
			}
		});
	}

	private void showKeyboard() {
		requestFocus();
		imm.restartInput(this);
		imm.showSoftInput(this, InputMethodManager.SHOW_FORCED);
	}

	@Override
	public boolean onCheckIsTextEditor() {
		return textInput;
	}

	@Override
	public InputConnection onCreateInputConnection(EditorInfo outAttrs) {
		outAttrs.inputType = InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_VISIBLE_PASSWORD
				| InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS;
		outAttrs.imeOptions = EditorInfo.IME_FLAG_NO_EXTRACT_UI | EditorInfo.IME_FLAG_NO_FULLSCREEN
				| EditorInfo.IME_ACTION_DONE;
		return new BaseInputConnection(this, false) {
			// letters still being composed by the keyboard, already sent to the game
			private int composing;

			private void type(CharSequence text) {
				for (int i = 0; i < text.length(); i++) {
					nativeType(text.charAt(i));
				}
			}

			private void unsend() {
				for (; composing > 0; composing--) {
					nativeType(8);
				}
			}

			@Override
			public boolean commitText(CharSequence text, int newCursorPosition) {
				unsend();
				type(text);
				return true;
			}

			@Override
			public boolean setComposingText(CharSequence text, int newCursorPosition) {
				unsend();
				type(text);
				composing = text.length();
				return true;
			}

			@Override
			public boolean finishComposingText() {
				composing = 0;
				return true;
			}

			@Override
			public boolean deleteSurroundingText(int beforeLength, int afterLength) {
				for (int i = 0; i < beforeLength; i++) {
					nativeType(8);
				}
				return true;
			}

			@Override
			public boolean sendKeyEvent(KeyEvent event) {
				if (event.getAction() == KeyEvent.ACTION_DOWN) {
					if (event.getKeyCode() == KeyEvent.KEYCODE_ENTER) {
						nativeType('\n');
					} else if (event.getKeyCode() == KeyEvent.KEYCODE_DEL) {
						nativeType(8);
					} else if (event.getUnicodeChar() != 0) {
						nativeType(event.getUnicodeChar());
					}
				}
				return true;
			}

			@Override
			public boolean performEditorAction(int actionCode) {
				nativeType('\n');
				return true;
			}
		};
	}

	// ---- gamepad sticks ----

	@Override
	public boolean onGenericMotionEvent(MotionEvent event) {
		if (fromGamepad(event.getSource()) && event.getAction() == MotionEvent.ACTION_MOVE) {
			lx = event.getAxisValue(MotionEvent.AXIS_X);
			ly = event.getAxisValue(MotionEvent.AXIS_Y);
			rx = event.getAxisValue(MotionEvent.AXIS_Z);
			ry = event.getAxisValue(MotionEvent.AXIS_RZ);
			lt = event.getAxisValue(MotionEvent.AXIS_LTRIGGER);
			rt = event.getAxisValue(MotionEvent.AXIS_RTRIGGER);
			if (lt == 0f && rt == 0f) {
				// some gamepads report the triggers as brake and gas
				lt = event.getAxisValue(MotionEvent.AXIS_BRAKE);
				rt = event.getAxisValue(MotionEvent.AXIS_GAS);
			}
			// some gamepads send the d-pad as a hat instead of key presses
			float hx = event.getAxisValue(MotionEvent.AXIS_HAT_X);
			float hy = event.getAxisValue(MotionEvent.AXIS_HAT_Y);
			padHat = (hx < -0.5f ? PAD_LEFT : 0) | (hx > 0.5f ? PAD_RIGHT : 0)
					| (hy < -0.5f ? PAD_UP : 0) | (hy > 0.5f ? PAD_DOWN : 0);
			sendPad();
			return true;
		}
		return super.onGenericMotionEvent(event);
	}

	private static native void nativeStart(CarnageActivity activity, CarnageView view, String dataDir,
										   float density);

	private static native void nativeTouch(int action, int pointer, float x, float y);

	private static native void nativeType(int ch);

	private static native void nativeSurface(Object surface);

	private static native void nativePause(boolean paused);

	private static native boolean nativeKey(int keyCode, boolean down);

	private static native void nativePad(boolean connected, int buttons, float lx, float ly,
										 float rx, float ry, float lt, float rt);

	static {
		System.loadLibrary("opcarnage");
	}
}
