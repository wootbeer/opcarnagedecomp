package wootbeer.opcarnage;

import android.content.Context;
import android.hardware.input.InputManager;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.SurfaceHolder;
import android.view.SurfaceView;

/**
 * The game's screen. Drawing happens on a native render thread (android_main.cpp); this
 * view hands it the surface and passes on keys, the gamepad and pause/resume.
 */
public class CarnageView extends SurfaceView implements SurfaceHolder.Callback,
		InputManager.InputDeviceListener {
	// Gamepad buttons, as sys_pad in src/sys/sys.h
	private static final int PAD_A = 1, PAD_B = 2, PAD_X = 4, PAD_Y = 8, PAD_L1 = 16, PAD_R1 = 32,
			PAD_START = 64, PAD_BACK = 128, PAD_UP = 256, PAD_DOWN = 512, PAD_LEFT = 1024,
			PAD_RIGHT = 2048;

	private final InputManager inputManager;
	private int padButtons, padHat;
	private boolean padL2, padR2;
	private float lx, ly, rx, ry, lt, rt;
	private boolean padConnected;

	public CarnageView(CarnageActivity activity) {
		super(activity);
		getHolder().addCallback(this);
		setFocusable(true);
		setFocusableInTouchMode(true);
		if (Build.VERSION.SDK_INT >= 26) {
			setDefaultFocusHighlightEnabled(false);
		}
		inputManager = (InputManager) activity.getSystemService(Context.INPUT_SERVICE);
		if (inputManager != null) {
			inputManager.registerInputDeviceListener(this, new Handler(Looper.getMainLooper()));
		}
		scanForGamepads();
		nativeStart(activity, activity.getFilesDir().getAbsolutePath());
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

	private static native void nativeStart(CarnageActivity activity, String dataDir);

	private static native void nativeSurface(Object surface);

	private static native void nativePause(boolean paused);

	private static native boolean nativeKey(int keyCode, boolean down);

	private static native void nativePad(boolean connected, int buttons, float lx, float ly,
										 float rx, float ry, float lt, float rt);

	static {
		System.loadLibrary("opcarnage");
	}
}
