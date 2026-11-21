// android_main.cpp -- the Android shell. Like the PC version, the decompiled
// game runs on its own thread, exactly as the DOS program did. A render
// thread plays the part of the PC: it shows VGA memory through the palette
// with OpenGL ES 2 and feeds key presses and the gamepad to the keyboard
// interrupt. The Java side (CarnageActivity, CarnageView) passes in the
// surface, keys, gamepad and pause/resume.

#include "sys.h"
#include "plat.h"
#include "plat_android.h"
#include <jni.h>
#include <android/keycodes.h>
#include <android/log.h>
#include <android/native_window_jni.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <pthread.h>
#include <unistd.h>
#include <stdio.h>

int carnage_main(int argc, char *argv[]);

static JavaVM *jvm;
static jobject activity;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static int started;

// ---- state handed over from the Java threads (under lock) ------------------

static ANativeWindow *new_window;
static int window_changed;

static struct { int index, down; } keyqueue[256];
static int nkeys;

static sys_pad padstate;
static int pad_connected;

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

// ---- drawing: OpenGL ES 2 --------------------------------------------------

static EGLDisplay display = EGL_NO_DISPLAY;
static EGLContext context = EGL_NO_CONTEXT;
static EGLSurface surface = EGL_NO_SURFACE;
static ANativeWindow *window;
static GLuint program, tex_graphics, tex_text;
static GLint u_texsize, u_prescale;
static uint32_t pix_graphics[320 * 200], pix_text[640 * 400];

static const char *vertex_src =
	"attribute vec2 a_pos;\n"
	"varying vec2 v_uv;\n"
	"void main() {\n"
	"	v_uv = vec2(a_pos.x * 0.5 + 0.5, 0.5 - a_pos.y * 0.5);\n"
	"	gl_Position = vec4(a_pos, 0.0, 1.0);\n"
	"}\n";

// Sharp bilinear: nearest-looking pixels, smoothed only at the edges, like the
// PC version's 4x nearest prescale followed by a filtered scale to the window
static const char *fragment_src =
	"#ifdef GL_FRAGMENT_PRECISION_HIGH\n"
	"precision highp float;\n"
	"#else\n"
	"precision mediump float;\n"
	"#endif\n"
	"uniform sampler2D u_tex;\n"
	"uniform vec2 u_texsize;\n"
	"uniform vec2 u_prescale;\n"
	"varying vec2 v_uv;\n"
	"void main() {\n"
	"	vec2 texel = v_uv * u_texsize;\n"
	"	vec2 range = 0.5 - 0.5 / u_prescale;\n"
	"	vec2 d = fract(texel) - 0.5;\n"
	"	vec2 f = (d - clamp(d, -range, range)) * u_prescale + 0.5;\n"
	"	gl_FragColor = texture2D(u_tex, (floor(texel) + f) / u_texsize);\n"
	"}\n";

static GLuint compile(GLenum type, const char *src)
{
	GLuint s = glCreateShader(type);
	glShaderSource(s, 1, &src, NULL);
	glCompileShader(s);
	GLint ok = 0;
	glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
	if (!ok)
	{
		char log[512];
		glGetShaderInfoLog(s, sizeof log, NULL, log);
		__android_log_print(ANDROID_LOG_ERROR, "Carnage", "shader: %s", log);
	}
	return s;
}

static GLuint make_texture(int w, int h)
{
	GLuint t;
	glGenTextures(1, &t);
	glBindTexture(GL_TEXTURE_2D, t);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
	return t;
}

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

static int gl_setup(ANativeWindow *win)
{
	static const EGLint config_attr[] = {
		EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT, EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
		EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_NONE };
	static const EGLint context_attr[] = { EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE };
	EGLConfig config;
	EGLint n = 0;

	display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
	eglInitialize(display, NULL, NULL);
	if (!eglChooseConfig(display, config_attr, &config, 1, &n) || n < 1) goto fail;
	context = eglCreateContext(display, config, EGL_NO_CONTEXT, context_attr);
	if (context == EGL_NO_CONTEXT) goto fail;
	surface = eglCreateWindowSurface(display, config, win, NULL);
	if (surface == EGL_NO_SURFACE) goto fail;
	if (!eglMakeCurrent(display, surface, surface, context)) goto fail;
	eglSwapInterval(display, 1);

	program = glCreateProgram();
	glAttachShader(program, compile(GL_VERTEX_SHADER, vertex_src));
	glAttachShader(program, compile(GL_FRAGMENT_SHADER, fragment_src));
	glBindAttribLocation(program, 0, "a_pos");
	glLinkProgram(program);
	glUseProgram(program);
	glUniform1i(glGetUniformLocation(program, "u_tex"), 0);
	u_texsize = glGetUniformLocation(program, "u_texsize");
	u_prescale = glGetUniformLocation(program, "u_prescale");
	tex_graphics = make_texture(320, 200);
	tex_text = make_texture(640, 400);
	return 1;

fail:
	__android_log_print(ANDROID_LOG_ERROR, "Carnage", "EGL setup failed: 0x%x", eglGetError());
	gl_teardown();
	return 0;
}

static void draw(void)
{
	static const GLfloat quad[] = { -1, -1, 1, -1, -1, 1, 1, 1 };
	EGLint w = 0, h = 0;
	eglQuerySurface(display, surface, EGL_WIDTH, &w);
	eglQuerySurface(display, surface, EGL_HEIGHT, &h);

	glViewport(0, 0, w, h);
	glClearColor(0, 0, 0, 1);
	glClear(GL_COLOR_BUFFER_BIT);

	// the picture is 4:3, centred
	int vw = w, vh = h;
	if (w * 3 > h * 4) vw = h * 4 / 3;
	else vh = w * 3 / 4;
	glViewport((w - vw) / 2, (h - vh) / 2, vw, vh);

	int tw, th;
	glActiveTexture(GL_TEXTURE0);
	if (sys_videomode == 0x13)
	{
		sys_draw_graphics(pix_graphics, 320, SYS_RGBA);
		glBindTexture(GL_TEXTURE_2D, tex_graphics);
		glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 320, 200, GL_RGBA, GL_UNSIGNED_BYTE, pix_graphics);
		tw = 320; th = 200;
	}
	else
	{
		sys_draw_text(pix_text, 640, SYS_RGBA);
		glBindTexture(GL_TEXTURE_2D, tex_text);
		glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 640, 400, GL_RGBA, GL_UNSIGNED_BYTE, pix_text);
		tw = 640; th = 400;
	}
	glUniform2f(u_texsize, (GLfloat)tw, (GLfloat)th);
	int px = vw / tw, py = vh / th;
	glUniform2f(u_prescale, (GLfloat)(px > 1 ? px : 1), (GLfloat)(py > 1 ? py : 1));
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, quad);
	glEnableVertexAttribArray(0);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

// ---- the render thread: the PC's display, keyboard and gamepad ---------------

static void renderthread(void)
{
	for (;;)
	{
		pthread_mutex_lock(&lock);
		int changed = window_changed;
		ANativeWindow *win = new_window;
		window_changed = 0;
		struct { int index, down; } keys[256];
		int n = nkeys;
		memcpy(keys, keyqueue, sizeof keyqueue[0] * n);
		nkeys = 0;
		sys_pad pad = padstate;
		int havepad = pad_connected;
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

		for (int i = 0; i < n; i++) sys_send_key(keys[i].index, keys[i].down);
		sys_pad_update(havepad ? &pad : NULL);

		if (surface == EGL_NO_SURFACE)
		{
			plat_delay(10);
			continue;
		}
		draw();
		if (!eglSwapBuffers(display, surface))
		{
			// lost the context (some devices after a pause): start over on the next window
			__android_log_print(ANDROID_LOG_WARN, "Carnage", "eglSwapBuffers: 0x%x", eglGetError());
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
		jclass c = env->GetObjectClass(activity);
		jmethodID m = env->GetMethodID(c, "gameFinished", "()V");
		if (m) env->CallVoidMethod(activity, m);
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
	jobject act, jstring datadir)
{
	// the activity can be made again while the game keeps running
	jobject old = activity;
	activity = env->NewGlobalRef(act);
	if (old) env->DeleteGlobalRef(old);
	if (started) return;
	started = 1;
	const char *dir = env->GetStringUTFChars(datadir, NULL);
	snprintf(sys_datadir, sizeof sys_datadir, "%s", dir);
	env->ReleaseStringUTFChars(datadir, dir);

	sys_text_install();
	sys_timer_start();
	plat_thread(renderthread, "display");
	plat_thread(gamethread, "carnage");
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
	sys_hold = paused ? 1 : 0;
	plat_audio_pause(paused);
}

JNIEXPORT jboolean JNICALL Java_wootbeer_opcarnage_CarnageView_nativeKey(JNIEnv *env, jclass c,
	jint keycode, jboolean down)
{
	int code = pc_scancode(keycode);
	if (!code) return JNI_FALSE;
	pthread_mutex_lock(&lock);
	if (nkeys < 256)
	{
		keyqueue[nkeys].index = code >= 0x100 ? code - 0x100 + 128 : code;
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
	pad_connected = connected;
	padstate.buttons = (unsigned)buttons;
	padstate.lx = lx; padstate.ly = ly;
	padstate.rx = rx; padstate.ry = ry;
	padstate.lt = lt; padstate.rt = rt;
	pthread_mutex_unlock(&lock);
}

}
