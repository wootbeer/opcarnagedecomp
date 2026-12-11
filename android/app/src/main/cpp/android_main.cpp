// android_main.cpp -- the Android shell. Like the PC version, the decompiled
// game runs on its own thread, exactly as the DOS program did. A render
// thread plays the part of the PC: it shows VGA memory with the shared
// OpenGL renderer (src/sys/render.cpp) and feeds key presses, the gamepad and
// the touch controls to the keyboard interrupt. It also runs the settings
// menu (src/sys/menu.cpp). The Java side (CarnageActivity, CarnageView) passes
// in the surface, keys, touches, the gamepad and pause/resume.

#include "gl_api.h"
#include "sys.h"
#include "plat.h"
#include "settings.h"
#include "render.h"
#include "menu.h"
#include "touch.h"
#include "effects.h"
#include <jni.h>
#include <android/keycodes.h>
#include <android/log.h>
#include <android/native_window_jni.h>
#include <EGL/egl.h>
#include <pthread.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

int carnage_main(int argc, char *argv[]);
void plat_crash_reports(void);
void plat_audio_info(int rate, int frames);

static JavaVM *jvm;
static jobject activity, view;
static float density = 1;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static int started;
static volatile int app_paused;
static volatile int refresh_reapply = 1;   // a new activity: ask for the Screen rate again

// ---- state handed over from the Java threads (under lock) ------------------

static ANativeWindow *new_window;
static int window_changed;

struct keyevent { int keycode, down; };
static keyevent keyqueue[256];
static int nkeys;

struct touchevent { int action, pointer; float x, y; };
static touchevent touchqueue[256];
static int ntouches;

static sys_pad padstate;
static int pad_connected;

static int typequeue[64];   // characters from the on-screen keyboard
static int ntyped;

// ---- keyboard: Android key codes to PC set 1 (E0-prefixed keys + 0x100) ----

static int pc_scancode(int k)
{
	if (k >= AKEYCODE_A && k <= AKEYCODE_Z)
	{
		static const unsigned char letters[26] = {
			0x1E, 0x30, 0x2E, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17, 0x24, 0x25, 0x26, 0x32,
			0x31, 0x18, 0x19, 0x10, 0x13, 0x1F, 0x14, 0x16, 0x2F, 0x11, 0x2D, 0x15, 0x2C };
		return letters[k - AKEYCODE_A];
	}
	if (k >= AKEYCODE_1 && k <= AKEYCODE_9) return 0x02 + (k - AKEYCODE_1);
	if (k >= AKEYCODE_F1 && k <= AKEYCODE_F10) return 0x3B + (k - AKEYCODE_F1);
	switch (k)
	{
	case AKEYCODE_0: return 0x0B;
	case AKEYCODE_ESCAPE: return 0x01;
	case AKEYCODE_BACK: return 0x01;
	case AKEYCODE_MINUS: return 0x0C;
	case AKEYCODE_EQUALS: return 0x0D;
	case AKEYCODE_DEL: return 0x0E;            // backspace
	case AKEYCODE_TAB: return 0x0F;
	case AKEYCODE_LEFT_BRACKET: return 0x1A;
	case AKEYCODE_RIGHT_BRACKET: return 0x1B;
	case AKEYCODE_ENTER: return 0x1C;
	case AKEYCODE_CTRL_LEFT: return 0x1D;
	case AKEYCODE_SEMICOLON: return 0x27;
	case AKEYCODE_APOSTROPHE: return 0x28;
	case AKEYCODE_GRAVE: return 0x29;
	case AKEYCODE_SHIFT_LEFT: return 0x2A;
	case AKEYCODE_BACKSLASH: return 0x2B;
	case AKEYCODE_COMMA: return 0x33;
	case AKEYCODE_PERIOD: return 0x34;
	case AKEYCODE_SLASH: return 0x35;
	case AKEYCODE_SHIFT_RIGHT: return 0x36;
	case AKEYCODE_NUMPAD_MULTIPLY: return 0x37;
	case AKEYCODE_ALT_LEFT: return 0x38;
	case AKEYCODE_SPACE: return 0x39;
	case AKEYCODE_CAPS_LOCK: return 0x3A;
	case AKEYCODE_NUMPAD_7: return 0x47;
	case AKEYCODE_NUMPAD_8: return 0x48;
	case AKEYCODE_NUMPAD_9: return 0x49;
	case AKEYCODE_NUMPAD_SUBTRACT: return 0x4A;
	case AKEYCODE_NUMPAD_4: return 0x4B;
	case AKEYCODE_NUMPAD_5: return 0x4C;
	case AKEYCODE_NUMPAD_6: return 0x4D;
	case AKEYCODE_NUMPAD_ADD: return 0x4E;
	case AKEYCODE_NUMPAD_1: return 0x4F;
	case AKEYCODE_NUMPAD_2: return 0x50;
	case AKEYCODE_NUMPAD_3: return 0x51;
	case AKEYCODE_NUMPAD_0: return 0x52;
	case AKEYCODE_NUMPAD_DOT: return 0x53;
	case AKEYCODE_NUMPAD_ENTER: return 0x11C;
	case AKEYCODE_CTRL_RIGHT: return 0x11D;
	case AKEYCODE_NUMPAD_DIVIDE: return 0x135;
	case AKEYCODE_ALT_RIGHT: return 0x138;
	case AKEYCODE_MOVE_HOME: return 0x147;
	case AKEYCODE_DPAD_UP: return 0x148;
	case AKEYCODE_PAGE_UP: return 0x149;
	case AKEYCODE_DPAD_LEFT: return 0x14B;
	case AKEYCODE_DPAD_RIGHT: return 0x14D;
	case AKEYCODE_MOVE_END: return 0x14F;
	case AKEYCODE_DPAD_DOWN: return 0x150;
	case AKEYCODE_PAGE_DOWN: return 0x151;
	case AKEYCODE_INSERT: return 0x152;
	case AKEYCODE_FORWARD_DEL: return 0x153;
	default: return 0;
	}
}


// Keys in the settings menu
static int menu_key_for(int k)
{
	switch (k)
	{
	case AKEYCODE_DPAD_UP: return MENU_UP;
	case AKEYCODE_DPAD_DOWN: return MENU_DOWN;
	case AKEYCODE_DPAD_LEFT: return MENU_LEFT;
	case AKEYCODE_DPAD_RIGHT: return MENU_RIGHT;
	case AKEYCODE_ENTER: case AKEYCODE_NUMPAD_ENTER: case AKEYCODE_SPACE: case AKEYCODE_DPAD_CENTER: return MENU_OK;
	case AKEYCODE_ESCAPE: case AKEYCODE_BACK: case AKEYCODE_DEL: return MENU_BACK;
	case AKEYCODE_F10: return MENU_CLOSE;
	default: return -1;
	}
}

// ---- EGL -------------------------------------------------------------------

static EGLDisplay display = EGL_NO_DISPLAY;
static EGLContext context = EGL_NO_CONTEXT;
static EGLSurface surface = EGL_NO_SURFACE;
static ANativeWindow *window;

static void gl_teardown(void)
{
	if (display != EGL_NO_DISPLAY)
	{
		eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
		if (surface != EGL_NO_SURFACE) eglDestroySurface(display, surface);
		if (context != EGL_NO_CONTEXT) eglDestroyContext(display, context);
		eglTerminate(display);
	}
	display = EGL_NO_DISPLAY;
	context = EGL_NO_CONTEXT;
	surface = EGL_NO_SURFACE;
}

// Pick a plain colour config: 8 bits a channel if there is one (RGB565 on
// the oldest phones), no depth, stencil or multisampling. Some drivers list
// heavy configs first, and some (older Mali, Samsung) show a black or
// wrong-coloured screen unless the window is told the config's format.
static EGLConfig choose_config(EGLDisplay d)
{
	static const EGLint attr[] = {
		EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT, EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
		EGL_RED_SIZE, 5, EGL_GREEN_SIZE, 6, EGL_BLUE_SIZE, 5, EGL_NONE };
	EGLConfig configs[64];
	EGLint n = 0;
	if (!eglChooseConfig(d, attr, configs, 64, &n) || n < 1) return NULL;
	EGLConfig best = configs[0];
	int best_score = -1000;
	for (int i = 0; i < n; i++)
	{
		EGLint r, g, b, a, depth, stencil, samples;
		eglGetConfigAttrib(d, configs[i], EGL_RED_SIZE, &r);
		eglGetConfigAttrib(d, configs[i], EGL_GREEN_SIZE, &g);
		eglGetConfigAttrib(d, configs[i], EGL_BLUE_SIZE, &b);
		eglGetConfigAttrib(d, configs[i], EGL_ALPHA_SIZE, &a);
		eglGetConfigAttrib(d, configs[i], EGL_DEPTH_SIZE, &depth);
		eglGetConfigAttrib(d, configs[i], EGL_STENCIL_SIZE, &stencil);
		eglGetConfigAttrib(d, configs[i], EGL_SAMPLES, &samples);
		int score = (r == 8 && g == 8 && b == 8 ? 100 : 0) - (a ? 1 : 0) - (depth ? 4 : 0) - (stencil ? 4 : 0) - samples * 10;
		if (score > best_score) { best_score = score; best = configs[i]; }
	}
	return best;
}

static int gl_setup(ANativeWindow *win)
{
	static const EGLint context_attr[] = { EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE };
	EGLConfig config;
	EGLint format = 0;

	display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
	if (!eglInitialize(display, NULL, NULL)) goto fail;
	config = choose_config(display);
	if (!config) goto fail;
	if (eglGetConfigAttrib(display, config, EGL_NATIVE_VISUAL_ID, &format) && format)
		ANativeWindow_setBuffersGeometry(win, 0, 0, format);
	{
		EGLint r = 0, g = 0, b = 0, a = 0, depth = 0, samples = 0;
		eglGetConfigAttrib(display, config, EGL_RED_SIZE, &r);
		eglGetConfigAttrib(display, config, EGL_GREEN_SIZE, &g);
		eglGetConfigAttrib(display, config, EGL_BLUE_SIZE, &b);
		eglGetConfigAttrib(display, config, EGL_ALPHA_SIZE, &a);
		eglGetConfigAttrib(display, config, EGL_DEPTH_SIZE, &depth);
		eglGetConfigAttrib(display, config, EGL_SAMPLES, &samples);
		sys_log("EGL: %s, config R%dG%dB%dA%d depth %d samples %d, window format %d",
			eglQueryString(display, EGL_VENDOR), r, g, b, a, depth, samples, format);
	}
	context = eglCreateContext(display, config, EGL_NO_CONTEXT, context_attr);
	if (context == EGL_NO_CONTEXT) goto fail;
	surface = eglCreateWindowSurface(display, config, win, NULL);
	if (surface == EGL_NO_SURFACE) goto fail;
	if (!eglMakeCurrent(display, surface, surface, context)) goto fail;
	eglSwapInterval(display, 1);
	{
		static int logged;   // once a run: the surface comes and goes
		if (!logged++)
		{
			const char *vendor = (const char *)glGetString(GL_VENDOR), *renderer = (const char *)glGetString(GL_RENDERER);
			const char *version = (const char *)glGetString(GL_VERSION), *glsl = (const char *)glGetString(GL_SHADING_LANGUAGE_VERSION);
			sys_log("GL: %s | %s | %s | %s", vendor ? vendor : "?", renderer ? renderer : "?", version ? version : "?", glsl ? glsl : "?");
			GLint range[2] = { 0, 0 }, precision = 0, maxtex = 0;
			glGetShaderPrecisionFormat(GL_FRAGMENT_SHADER, GL_HIGH_FLOAT, range, &precision);
			glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxtex);
			sys_log("GL: fragment highp %s (precision %d), max texture %d", precision ? "yes" : "no", precision, maxtex);
		}
	}
	render_setup();
	return 1;

fail:
	sys_log("EGL setup failed: 0x%x", eglGetError());
	gl_teardown();
	return 0;
}

// ---- the on-screen keyboard ---------------------------------------------------
//
// It sends whole characters at once, but the game looks at held keys once a
// frame, so each one is held down for a moment like a real key press.

static int char_scancode(int c)
{
	if (c >= 'a' && c <= 'z') c -= 32;
	if (c >= 'A' && c <= 'Z') return pc_scancode(AKEYCODE_A + c - 'A');
	if (c >= '1' && c <= '9') return 0x02 + c - '1';
	switch (c)
	{
	case '0': return 0x0B;
	case ' ': return 0x39;
	case '\n': return 0x1C;
	case 8: return 0x0E;
	case 27: return 0x01;
	default: return 0;
	}
}

static void typing_update(int *queue, int *n)
{
	static int held;
	static uint64_t release_at, next_at;
	uint64_t now = plat_ticks_us();
	if (held && now >= release_at)
	{
		sys_send_key(held, 0);
		held = 0;
		next_at = now + 40000;
	}
	while (!held && now >= next_at && *n > 0)
	{
		int code = char_scancode(queue[0]);
		memmove(queue, queue + 1, sizeof queue[0] * --*n);
		if (!code) continue;
		sys_send_key(code, 1);
		held = code;
		release_at = now + 70000;
	}
}


// Call a method on the view or activity
static void call_void(JNIEnv *env, jobject obj, const char *name)
{
	jclass c = env->GetObjectClass(obj);
	jmethodID m = env->GetMethodID(c, name, "()V");
	if (m) env->CallVoidMethod(obj, m);
	env->DeleteLocalRef(c);
}

// Ask the Java side to show or hide the keyboard
static void show_keyboard(JNIEnv *env, int on)
{
	jclass c = env->GetObjectClass(view);
	jmethodID m = env->GetMethodID(c, "setTextInput", "(Z)V");
	if (m) env->CallVoidMethod(view, m, (jboolean)on);
	env->DeleteLocalRef(c);
}

// Ask the activity for the Screen rate (0: let the system pick)
static void set_refresh(JNIEnv *env, int hz)
{
	jclass c = env->GetObjectClass(activity);
	jmethodID m = env->GetMethodID(c, "setRefreshRate", "(I)V");
	if (m) env->CallVoidMethod(activity, m, (jint)hz);
	if (env->ExceptionCheck()) env->ExceptionClear();
	env->DeleteLocalRef(c);
}

// Rumble the gamepad, or the phone
static void do_rumble(JNIEnv *env, float strength, int ms)
{
	jclass c = env->GetObjectClass(view);
	jmethodID m = env->GetMethodID(c, "rumble", "(FI)V");
	if (m) env->CallVoidMethod(view, m, (jfloat)strength, (jint)ms);
	env->DeleteLocalRef(c);
}

static void apply_touch_settings(void)
{
	pthread_mutex_lock(&lock);
	touch_settings(settings.touch_size / 100.0f, settings.touch_opacity / 100.0f, settings.touch_mode);
	pthread_mutex_unlock(&lock);
}

// ---- the render thread: the PC's display, keyboard and gamepad ---------------

static void renderthread(void)
{
	JNIEnv *env = NULL;
	jvm->AttachCurrentThread(&env, NULL);
	int keyboard_shown = 0, held = -1;
	unsigned last_buttons = 0;
	static int typed[64];
	int ntyped_here = 0;
	apply_touch_settings();

	for (;;)
	{
		pthread_mutex_lock(&lock);
		int changed = window_changed;
		ANativeWindow *win = new_window;
		window_changed = 0;
		pthread_mutex_unlock(&lock);

		if (changed)
		{
			gl_teardown();
			if (window) ANativeWindow_release(window);
			window = win;   // the reference taken in nativeSurface
			if (window && !gl_setup(window))
			{
				ANativeWindow_release(window);
				window = NULL;
			}
		}

		EGLint w = 0, h = 0;
		if (surface != EGL_NO_SURFACE)
		{
			eglQuerySurface(display, surface, EGL_WIDTH, &w);
			eglQuerySurface(display, surface, EGL_HEIGHT, &h);
		}

		// everything the Java side handed over since the last frame
		pthread_mutex_lock(&lock);
		static keyevent keys[256];
		int nk = nkeys;
		memcpy(keys, keyqueue, sizeof keyqueue[0] * nk);
		nkeys = 0;
		static touchevent touches[256];
		int nt = ntouches;
		memcpy(touches, touchqueue, sizeof touchqueue[0] * nt);
		ntouches = 0;
		while (ntyped > 0 && ntyped_here < 64)
		{
			typed[ntyped_here++] = typequeue[0];
			memmove(typequeue, typequeue + 1, sizeof typequeue[0] * --ntyped);
		}
		if (w && h) touch_layout(w, h, density);
		static int menu_was_open;
		if (menu_is_open() && !menu_was_open) touch_event(3, 0, 0, 0);   // let go of held touch buttons
		menu_was_open = menu_is_open();
		if (!menu_is_open())
			for (int i = 0; i < nt; i++) touch_event(touches[i].action, touches[i].pointer, touches[i].x, touches[i].y);
		if (touch_menu_requested()) menu_open();
		sys_pad pad = padstate;
		int havepad = pad_connected;
		unsigned touched = sys_textinput || menu_is_open() ? 0 : touch_buttons();
		if (sys_textinput || menu_is_open()) sys_touch_aim(0, 0);
		else touch_aim_update();
		touch_view tv;
		touch_snapshot(&tv);
		if (sys_textinput) tv.visible = 0;
		pthread_mutex_unlock(&lock);

		// keys: to the menu while it's open (releases still reach the game)
		for (int i = 0; i < nk; i++)
		{
			int k = keys[i].keycode, down = keys[i].down;
			if (down && k == AKEYCODE_F10 && !menu_is_open()) { menu_open(); continue; }
			if (menu_is_open() && down)
			{
				int mk = menu_key_for(k);
				if (mk >= 0) menu_key(mk);
				continue;
			}
			int code = pc_scancode(k);
			if (code && down) sys_skip_press();
			if (code) sys_send_key(code >= 0x100 ? code - 0x100 + 128 : code, down);
		}
		if (menu_is_open())
			for (int i = 0; i < nt; i++)
				if (touches[i].pointer == 0 && touches[i].action <= 2)
					menu_touch(touches[i].action, touches[i].x, touches[i].y);
		typing_update(typed, &ntyped_here);

		// the gamepad: Select opens the menu, which then takes the gamepad
		if (!havepad) memset(&pad, 0, sizeof pad);
		if (menu_is_open())
		{
			menu_pad(pad.buttons, pad.lx, pad.ly);
			sys_pad_update(NULL, 0);
		}
		else
		{
			menu_pad(0, 0, 0);   // before opening: the menu then ignores the Select still held
			if ((pad.buttons & ~last_buttons) & PAD_BIT(PAD_SELECT)) menu_open();
			else if (pad.buttons & ~last_buttons) sys_skip_press();
			for (int i = 0; i < nt; i++)
				if (touches[i].action == 0 || touches[i].action == 5) sys_skip_press();
			sys_pad_update(havepad || touched ? &pad : NULL, touched);
		}
		last_buttons = pad.buttons;
		if (menu_changed()) apply_touch_settings();
		{
			static int asked = -1;
			if (env && (refresh_reapply || asked != settings.refresh_hz))
			{
				refresh_reapply = 0;
				asked = settings.refresh_hz;
				set_refresh(env, asked);
			}
		}
		if (menu_quit() && env) call_void(env, activity, "gameFinished");
		if (menu_share_log() && env) call_void(env, activity, "shareLog");

		// the game waits while the menu is open or the app is in the background
		int hold = app_paused || menu_is_open();
		if (hold != held)
		{
			held = hold;
			sys_hold = hold;
			plat_audio_pause(hold);
		}

		static uint64_t last_frame = plat_ticks_us();
		uint64_t now_frame = plat_ticks_us();
		effects_update((now_frame - last_frame) / 1000000.0f);
		last_frame = now_frame;
		int rumble_ms;
		float rumble = effects_rumble(&rumble_ms);
		if (rumble > 0 && env) do_rumble(env, rumble, rumble_ms);

		if (sys_textinput != keyboard_shown && env)
		{
			keyboard_shown = sys_textinput;
			show_keyboard(env, keyboard_shown);
		}

		if (surface == EGL_NO_SURFACE)
		{
			plat_delay(10);
			continue;
		}
		{
			// how fast it runs, every 30 seconds, for reports from slow phones
			static uint64_t since = plat_ticks_us(), last = since, slowest;
			static unsigned frames, game_frames = sys_frames_shown;
			uint64_t t = plat_ticks_us();
			if (t - last > slowest) slowest = t - last;
			last = t;
			frames++;
			if (t - since >= 30000000)
			{
				float s = (t - since) / 1e6f;
				sys_log("speed: %.1f frames a second drawn, %.1f from the game, slowest %.1f ms, %dx%d",
					frames / s, (sys_frames_shown - game_frames) / s, slowest / 1000.0f, w, h);
				since = t;
				frames = 0;
				slowest = 0;
				game_frames = sys_frames_shown;
			}
		}
		touch_hud_avoid(menu_is_open() ? 0 : &tv, h);
		render_game(w, h);   // the picture, effects and the Widescreen status line
		if (!menu_is_open()) touch_draw(&tv, w, h);
		menu_draw(w, h);
		if (!eglSwapBuffers(display, surface))
		{
			// lost the context (some devices after a pause): start over on the next window
			sys_log("eglSwapBuffers failed: 0x%x, starting the screen over", eglGetError());
			gl_teardown();
			pthread_mutex_lock(&lock);
			if (!window_changed && window)
			{
				ANativeWindow_acquire(window);
				new_window = window;
				window_changed = 1;
			}
			pthread_mutex_unlock(&lock);
		}
	}
}

// ---- the game thread ---------------------------------------------------------

static void gamethread(void)
{
	static char name[] = "CARNAGE.EXE";
	char *argv[] = { name, 0 };
	carnage_main(1, argv);

	// Exit to DOS: close the app
	JNIEnv *env;
	if (jvm->AttachCurrentThread(&env, NULL) == JNI_OK)
	{
		call_void(env, activity, "gameFinished");
		jvm->DetachCurrentThread();
	}
}

// ---- JNI -----------------------------------------------------------------------

extern "C" {

JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM *vm, void *reserved)
{
	jvm = vm;
	return JNI_VERSION_1_6;
}

JNIEXPORT void JNICALL Java_wootbeer_opcarnage_CarnageView_nativeStart(JNIEnv *env, jclass c,
	jobject act, jobject v, jstring datadir, jfloat dens)
{
	// the activity and view can be made again while the game keeps running
	pthread_mutex_lock(&lock);
	jobject old = activity, oldview = view;
	activity = env->NewGlobalRef(act);
	view = env->NewGlobalRef(v);
	density = dens;
	touch_set_visible(!pad_connected);
	refresh_reapply = 1;
	pthread_mutex_unlock(&lock);
	if (old) env->DeleteGlobalRef(old);
	if (oldview) env->DeleteGlobalRef(oldview);
	if (started) return;
	started = 1;
	const char *dir = env->GetStringUTFChars(datadir, NULL);
	snprintf(sys_datadir, sizeof sys_datadir, "%s", dir);
	env->ReleaseStringUTFChars(datadir, dir);

	plat_crash_reports();
	sys_log("Operation Carnage starting");
	settings_load();
	{
		// the settings, for reports
		char path[1100], line[128], all[4096] = "";
		snprintf(path, sizeof path, "%s/opcarnage.ini", sys_datadir);
		if (FILE *f = fopen(path, "r"))
		{
			while (fgets(line, sizeof line, f) && strlen(all) < sizeof all - 140)
			{
				line[strcspn(line, "\r\n")] = 0;
				strcat(all, line);
				strcat(all, " ");
			}
			fclose(f);
		}
		sys_log("settings: %s", all[0] ? all : "Default");
	}
	sys_text_install();
	sys_timer_start();
	plat_thread(renderthread, "display");
	plat_thread(gamethread, "carnage");
}

JNIEXPORT void JNICALL Java_wootbeer_opcarnage_CarnageView_nativeAudioInfo(JNIEnv *env, jclass c, jint rate, jint frames)
{
	plat_audio_info(rate, frames);
}

JNIEXPORT void JNICALL Java_wootbeer_opcarnage_CarnageView_nativeRates(JNIEnv *env, jclass c, jintArray hz)
{
	if (started) return;   // the menu has them already
	jint n = env->GetArrayLength(hz);
	int rates[8];
	if (n > 8) n = 8;
	env->GetIntArrayRegion(hz, 0, n, (jint *)rates);
	menu_set_refresh_rates(rates, n);
}

JNIEXPORT void JNICALL Java_wootbeer_opcarnage_CarnageView_nativeSurface(JNIEnv *env, jclass c,
	jobject surf)
{
	ANativeWindow *win = surf ? ANativeWindow_fromSurface(env, surf) : NULL;
	pthread_mutex_lock(&lock);
	if (window_changed && new_window) ANativeWindow_release(new_window);
	new_window = win;
	window_changed = 1;
	pthread_mutex_unlock(&lock);
	if (!win)
	{
		// the surface is going away: wait until the render thread has let go of it
		for (int i = 0; i < 200; i++)
		{
			pthread_mutex_lock(&lock);
			int pending = window_changed;
			pthread_mutex_unlock(&lock);
			if (!pending && surface == EGL_NO_SURFACE) break;
			usleep(5000);
		}
	}
}

JNIEXPORT void JNICALL Java_wootbeer_opcarnage_CarnageView_nativePause(JNIEnv *env, jclass c,
	jboolean paused)
{
	app_paused = paused;
	if (paused)
	{
		// stop at once; the render thread keeps it in step with the menu after that
		sys_hold = 1;
		plat_audio_pause(1);
	}
}

JNIEXPORT jboolean JNICALL Java_wootbeer_opcarnage_CarnageView_nativeKey(JNIEnv *env, jclass c,
	jint keycode, jboolean down)
{
	if (!pc_scancode(keycode) && menu_key_for(keycode) < 0) return JNI_FALSE;
	pthread_mutex_lock(&lock);
	if (keycode != AKEYCODE_BACK) touch_set_visible(0);   // a keyboard is in use
	if (nkeys < 256)
	{
		keyqueue[nkeys].keycode = keycode;
		keyqueue[nkeys].down = down;
		nkeys++;
	}
	pthread_mutex_unlock(&lock);
	return JNI_TRUE;
}

JNIEXPORT void JNICALL Java_wootbeer_opcarnage_CarnageView_nativePad(JNIEnv *env, jclass c,
	jboolean connected, jint buttons, jfloat lx, jfloat ly, jfloat rx, jfloat ry, jfloat lt, jfloat rt)
{
	pthread_mutex_lock(&lock);
	// the gamepad is in use: hide the touch controls
	if (buttons || fabsf(lx) > 0.5f || fabsf(ly) > 0.5f || fabsf(rx) > 0.5f || fabsf(ry) > 0.5f || rt > 0.5f || lt > 0.5f)
		touch_set_visible(0);
	pad_connected = connected;
	padstate.buttons = (unsigned)buttons;
	padstate.lx = lx; padstate.ly = ly;
	padstate.rx = rx; padstate.ry = ry;
	padstate.lt = lt; padstate.rt = rt;
	pthread_mutex_unlock(&lock);
}

JNIEXPORT void JNICALL Java_wootbeer_opcarnage_CarnageView_nativeTouch(JNIEnv *env, jclass c,
	jint action, jint pointer, jfloat x, jfloat y)
{
	pthread_mutex_lock(&lock);
	if (ntouches < 256)
	{
		touchqueue[ntouches].action = action;
		touchqueue[ntouches].pointer = pointer;
		touchqueue[ntouches].x = x;
		touchqueue[ntouches].y = y;
		ntouches++;
	}
	pthread_mutex_unlock(&lock);
}

JNIEXPORT void JNICALL Java_wootbeer_opcarnage_CarnageView_nativeType(JNIEnv *env, jclass c, jint ch)
{
	pthread_mutex_lock(&lock);
	if (ntyped < 64) typequeue[ntyped++] = ch;
	pthread_mutex_unlock(&lock);
}

}
