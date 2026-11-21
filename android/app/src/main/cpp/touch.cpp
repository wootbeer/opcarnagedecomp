// touch.cpp -- on-screen touch controls: a d-pad on the left, Fire, Bomb and
// Weapon on the right, Esc, Pause and Menu (the settings) at the top. They
// press the same virtual gamepad buttons as a real gamepad, so menus and Y/N
// questions work too. In Auto mode they show when the screen is touched and
// hide when a gamepad or keyboard is used; Off leaves only Menu.

#include "touch.h"
#include "sys.h"
#include "textfont.h"
#include <GLES2/gl2.h>
#include <math.h>

enum { C_DPAD, C_FIRE, C_BOMB, C_WEAPON, C_ESC, C_PAUSE, C_MENU, NCONTROLS };

struct control
{
	float x, y, hw, hh, corner;   // pixels
	unsigned bit;
	const char *label;
};

static control controls[NCONTROLS];
static int pointer_on[10];          // control each pointer is holding, -1 = none
static unsigned pointer_dir[10];    // d-pad directions held by that pointer
static int visible, laid_out;
static int layout_w, layout_h;
static float textscale = 1;
static float size_setting = 1, alpha_setting = 1;
static int mode_setting;           // 0 Auto, 1 Always, 2 Off
static int menu_request;

void touch_settings(float scale, float alpha, int mode)
{
	size_setting = scale;
	alpha_setting = alpha;
	mode_setting = mode;
	laid_out = laid_out ? 2 : 0;   // lay out again at the new size
}

int touch_menu_requested(void)
{
	int r = menu_request;
	menu_request = 0;
	return r;
}

// ---- layout ----------------------------------------------------------------

void touch_layout(int w, int h, float density)
{
	if (w == layout_w && h == layout_h && laid_out == 1) return;
	layout_w = w;
	layout_h = h;
	if (!laid_out)
		for (int i = 0; i < 10; i++) pointer_on[i] = -1;
	laid_out = 1;

	float d = (density > 0 ? density : 1) * size_setting;
#define DP(v) ((v) * d)
	controls[C_DPAD] = { DP(100), h - DP(100), DP(72), DP(72), DP(72), 0, "" };
	controls[C_FIRE] = { w - DP(96), h - DP(104), DP(46), DP(46), DP(46), SYS_PAD_A, "FIRE" };
	controls[C_BOMB] = { w - DP(58), h - DP(226), DP(34), DP(34), DP(34), SYS_PAD_X, "BOMB" };
	controls[C_WEAPON] = { w - DP(148), h - DP(214), DP(34), DP(34), DP(34), SYS_PAD_Y, "WPN" };
	controls[C_ESC] = { DP(56), DP(36), DP(40), DP(20), DP(10), SYS_PAD_B, "ESC" };
	controls[C_PAUSE] = { w - DP(56), DP(36), DP(40), DP(20), DP(10), SYS_PAD_BACK, "PAUSE" };
	controls[C_MENU] = { w - DP(56), DP(88), DP(40), DP(20), DP(10), 0, "MENU" };
#undef DP

	// keep everything on screen
	for (int i = 0; i < NCONTROLS; i++)
	{
		control *c = &controls[i];
		if (c->x < c->hw) c->x = c->hw;
		if (c->y < c->hh) c->y = c->hh;
		if (c->x > w - c->hw) c->x = w - c->hw;
		if (c->y > h - c->hh) c->y = h - c->hh;
	}
	textscale = floorf(14 * d / 16 + 0.5f);
	if (textscale < 1) textscale = 1;
}

// ---- input -----------------------------------------------------------------

static int hit(float x, float y)
{
	const control *p = &controls[C_DPAD];
	float dx = x - p->x, dy = y - p->y;
	if (mode_setting != 2 && dx * dx + dy * dy < p->hw * p->hw * 2.0f) return C_DPAD;
	for (int i = C_FIRE; i < NCONTROLS; i++)
	{
		if (mode_setting == 2 && i != C_MENU) continue;
		const control *c = &controls[i];
		float pad = c->hh * 0.25f;   // a little slack around each button
		dx = fabsf(x - c->x);
		dy = fabsf(y - c->y);
		if (c->corner >= c->hw)
		{
			float r = c->hw + pad;
			if (dx * dx + dy * dy < r * r) return i;
		}
		else if (dx < c->hw + pad && dy < c->hh + pad) return i;
	}
	return -1;
}

// eight directions from the d-pad's centre, nothing in the middle
static unsigned dpad_dir(float x, float y)
{
	const control *p = &controls[C_DPAD];
	float dx = x - p->x, dy = y - p->y;
	if (dx * dx + dy * dy < p->hw * p->hw * 0.06f) return 0;
	int sector = (int)floorf(atan2f(dy, dx) / (float)(M_PI / 4) + 0.5f) & 7;   // 0 = right, 2 = down
	static const unsigned dirs[8] = {
		SYS_PAD_RIGHT, SYS_PAD_RIGHT | SYS_PAD_DOWN, SYS_PAD_DOWN, SYS_PAD_DOWN | SYS_PAD_LEFT,
		SYS_PAD_LEFT, SYS_PAD_LEFT | SYS_PAD_UP, SYS_PAD_UP, SYS_PAD_UP | SYS_PAD_RIGHT };
	return dirs[sector];
}

void touch_event(int action, int pointer, float x, float y)
{
	if (!laid_out || pointer < 0 || pointer >= 10) return;
	switch (action)
	{
	case 0:   // ACTION_DOWN
	case 5:   // ACTION_POINTER_DOWN
		visible = 1;
		pointer_on[pointer] = hit(x, y);
		if (pointer_on[pointer] == C_MENU) menu_request = 1;
		pointer_dir[pointer] = pointer_on[pointer] == C_DPAD ? dpad_dir(x, y) : 0;
		break;
	case 2:   // ACTION_MOVE
		if (pointer_on[pointer] == C_DPAD) pointer_dir[pointer] = dpad_dir(x, y);
		else
		{
			// slide from one button to another
			int now = hit(x, y);
			if (now != C_DPAD && now != C_MENU && now != -1 && pointer_on[pointer] != C_MENU) pointer_on[pointer] = now;
		}
		break;
	case 1:   // ACTION_UP
	case 6:   // ACTION_POINTER_UP
		pointer_on[pointer] = -1;
		pointer_dir[pointer] = 0;
		break;
	case 3:   // ACTION_CANCEL
		for (int i = 0; i < 10; i++) { pointer_on[i] = -1; pointer_dir[i] = 0; }
		break;
	}
}

unsigned touch_buttons(void)
{
	unsigned b = 0;
	if (!laid_out) return 0;
	for (int i = 0; i < 10; i++)
	{
		if (pointer_on[i] == C_DPAD) b |= pointer_dir[i];
		else if (pointer_on[i] >= 0) b |= controls[pointer_on[i]].bit;
	}
	return b;
}

void touch_set_visible(int v)
{
	visible = v;
}

static int shown(int i)
{
	if (mode_setting == 2) return i == C_MENU;
	return mode_setting == 1 || visible;
}

void touch_snapshot(touch_view *out)
{
	out->visible = laid_out != 0;
	out->count = NCONTROLS;
	out->alpha = alpha_setting;
	out->textscale = textscale;
	unsigned held = touch_buttons();
	unsigned dirs = 0;
	for (int i = 0; i < 10; i++)
		if (pointer_on[i] == C_DPAD) dirs |= pointer_dir[i];
	for (int i = 0; i < NCONTROLS; i++)
	{
		const control *c = &controls[i];
		out->shape[i].x = c->x;
		out->shape[i].y = c->y;
		out->shape[i].hw = c->hw;
		out->shape[i].hh = c->hh;
		out->shape[i].corner = c->corner;
		out->shape[i].label = c->label;
		out->shape[i].show = shown(i);
		out->shape[i].pressed = i == C_DPAD ? dirs != 0 : (held & c->bit) != 0;
		out->shape[i].knob = i == C_DPAD;
		float kx = (dirs & SYS_PAD_LEFT) ? -1.0f : (dirs & SYS_PAD_RIGHT) ? 1.0f : 0.0f;
		float ky = (dirs & SYS_PAD_UP) ? -1.0f : (dirs & SYS_PAD_DOWN) ? 1.0f : 0.0f;
		if (kx != 0 && ky != 0) { kx *= 0.7071f; ky *= 0.7071f; }
		out->shape[i].knobx = c->x + kx * c->hw * 0.5f;
		out->shape[i].knoby = c->y + ky * c->hw * 0.5f;
		out->shape[i].knobr = c->hw * 0.42f;
	}
}

// ---- drawing ---------------------------------------------------------------

static GLuint shape_prog, text_prog, font_tex;
static GLint s_screen, s_color, s_half, s_corner, t_screen, t_color;

static const char *shape_vs =
	"attribute vec2 a_pos;\n"
	"attribute vec2 a_local;\n"
	"uniform vec2 u_screen;\n"
	"varying vec2 v_local;\n"
	"void main() {\n"
	"	v_local = a_local;\n"
	"	gl_Position = vec4(a_pos.x / u_screen.x * 2.0 - 1.0, 1.0 - a_pos.y / u_screen.y * 2.0, 0.0, 1.0);\n"
	"}\n";

// a rounded box (a circle when the corner radius is the half size), soft edged
static const char *shape_fs =
	"precision mediump float;\n"
	"uniform vec4 u_color;\n"
	"uniform vec2 u_half;\n"
	"uniform float u_corner;\n"
	"varying vec2 v_local;\n"
	"void main() {\n"
	"	vec2 q = abs(v_local) - u_half + u_corner;\n"
	"	float d = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - u_corner;\n"
	"	float inside = clamp(0.5 - d, 0.0, 1.0);\n"
	"	float rim = inside * clamp(d + 3.0, 0.0, 1.0);\n"
	"	gl_FragColor = vec4(u_color.rgb, inside * u_color.a + rim * 0.3);\n"
	"}\n";

static const char *text_vs =
	"attribute vec2 a_pos;\n"
	"attribute vec2 a_local;\n"
	"uniform vec2 u_screen;\n"
	"varying vec2 v_uv;\n"
	"void main() {\n"
	"	v_uv = a_local;\n"
	"	gl_Position = vec4(a_pos.x / u_screen.x * 2.0 - 1.0, 1.0 - a_pos.y / u_screen.y * 2.0, 0.0, 1.0);\n"
	"}\n";

static const char *text_fs =
	"precision mediump float;\n"
	"uniform sampler2D u_font;\n"
	"uniform vec4 u_color;\n"
	"varying vec2 v_uv;\n"
	"void main() {\n"
	"	gl_FragColor = vec4(u_color.rgb, u_color.a * texture2D(u_font, v_uv).a);\n"
	"}\n";

static GLuint compile(GLenum type, const char *src)
{
	GLuint s = glCreateShader(type);
	glShaderSource(s, 1, &src, NULL);
	glCompileShader(s);
	return s;
}

static GLuint link(const char *vs, const char *fs)
{
	GLuint p = glCreateProgram();
	glAttachShader(p, compile(GL_VERTEX_SHADER, vs));
	glAttachShader(p, compile(GL_FRAGMENT_SHADER, fs));
	glBindAttribLocation(p, 0, "a_pos");
	glBindAttribLocation(p, 1, "a_local");
	glLinkProgram(p);
	return p;
}

void touch_gl_setup(void)
{
	shape_prog = link(shape_vs, shape_fs);
	s_screen = glGetUniformLocation(shape_prog, "u_screen");
	s_color = glGetUniformLocation(shape_prog, "u_color");
	s_half = glGetUniformLocation(shape_prog, "u_half");
	s_corner = glGetUniformLocation(shape_prog, "u_corner");

	text_prog = link(text_vs, text_fs);
	t_screen = glGetUniformLocation(text_prog, "u_screen");
	t_color = glGetUniformLocation(text_prog, "u_color");
	glUseProgram(text_prog);
	glUniform1i(glGetUniformLocation(text_prog, "u_font"), 0);

	// the 8x16 font as one row of glyphs
	static unsigned char atlas[16][95 * 8];
	for (int g = 0; g < 95; g++)
		for (int y = 0; y < 16; y++)
			for (int x = 0; x < 8; x++)
				atlas[y][g * 8 + x] = textfont[g][y] & (0x80 >> x) ? 255 : 0;
	glGenTextures(1, &font_tex);
	glBindTexture(GL_TEXTURE_2D, font_tex);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, 95 * 8, 16, 0, GL_ALPHA, GL_UNSIGNED_BYTE, atlas);
}

static void quad(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1)
{
	const GLfloat pos[] = { x0, y0, x1, y0, x0, y1, x1, y1 };
	const GLfloat loc[] = { u0, v0, u1, v0, u0, v1, u1, v1 };
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, pos);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 0, loc);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

static void shape(float x, float y, float hw, float hh, float corner, float alpha)
{
	glUniform4f(s_color, 1, 1, 1, alpha);
	glUniform2f(s_half, hw, hh);
	glUniform1f(s_corner, corner);
	quad(x - hw - 1, y - hh - 1, x + hw + 1, y + hh + 1, -hw - 1, -hh - 1, hw + 1, hh + 1);
}

static void text(const char *s, float cx, float cy, float scale, float alpha)
{
	int n = 0;
	while (s[n]) n++;
	float gw = 8 * scale, gh = 16 * scale;
	float x = floorf(cx - n * gw / 2), y = floorf(cy - gh / 2);
	glUniform4f(t_color, 1, 1, 1, alpha);
	for (int i = 0; i < n; i++, x += gw)
	{
		int g = (unsigned char)s[i] - 32;
		if (g < 0 || g >= 95) continue;
		quad(x, y, x + gw, y + gh, g / 95.0f, 0, (g + 1) / 95.0f, 1);
	}
}

void touch_draw(const touch_view *v, int w, int h)
{
	if (!v->visible) return;
	glViewport(0, 0, w, h);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glEnableVertexAttribArray(0);
	glEnableVertexAttribArray(1);

	glUseProgram(shape_prog);
	glUniform2f(s_screen, (GLfloat)w, (GLfloat)h);
	float a = v->alpha;
	for (int i = 0; i < v->count; i++)
	{
		const auto &s = v->shape[i];
		if (!s.show) continue;
		if (s.knob)
		{
			shape(s.x, s.y, s.hw, s.hh, s.corner, 0.10f * a);
			shape(s.knobx, s.knoby, s.knobr, s.knobr, s.knobr, (s.pressed ? 0.35f : 0.22f) * a);
		}
		else shape(s.x, s.y, s.hw, s.hh, s.corner, (s.pressed ? 0.35f : 0.15f) * a);
	}

	glUseProgram(text_prog);
	glUniform2f(t_screen, (GLfloat)w, (GLfloat)h);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, font_tex);
	for (int i = 0; i < v->count; i++)
		if (v->shape[i].show && v->shape[i].label[0])
			text(v->shape[i].label, v->shape[i].x, v->shape[i].y, v->textscale, fminf(0.6f * a, 1.0f));

	glDisableVertexAttribArray(1);
	glDisable(GL_BLEND);
}
