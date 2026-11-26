// draw2d.cpp -- see draw2d.h.

#include "gl_api.h"
#include "draw2d.h"
#include "textfont.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

void sys_log(const char *fmt, ...);

static GLuint box_prog, text_prog, rect_prog, font_tex;
static GLint r_screen;
static GLint b_screen, b_color, b_half, b_corner, b_ring, b_style, t_screen, t_color;

static const char *vs_src =
	"attribute vec2 a_pos;\n"
	"attribute vec2 a_local;\n"
	"uniform vec2 u_screen;\n"
	"varying vec2 v_local;\n"
	"void main() {\n"
	"	v_local = a_local;\n"
	"	gl_Position = vec4(a_pos.x / u_screen.x * 2.0 - 1.0, 1.0 - a_pos.y / u_screen.y * 2.0, 0.0, 1.0);\n"
	"}\n";

// a rounded box (a circle when the corner radius is the half size), soft edged
static const char *box_fs =
	"uniform vec4 u_color;\n"
	"uniform vec2 u_half;\n"
	"uniform float u_corner;\n"
	"uniform float u_ring;\n"
	"uniform float u_style;\n"
	"varying vec2 v_local;\n"
	"void main() {\n"
	"	vec2 q = abs(v_local) - u_half + u_corner;\n"
	"	float d = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - u_corner;\n"
	"	float rim = 0.0;\n"
	"	if (u_ring > 0.0) d = abs(d + u_ring * 0.5) - u_ring * 0.5;\n"
	"	float inside = clamp(0.5 - d, 0.0, 1.0);\n"
	"	if (u_ring <= 0.0 && u_style == 0.0) rim = inside * clamp(d + 3.0, 0.0, 1.0);\n"
	"	if (u_style == 1.0) { float f = clamp(1.0 - length(v_local) / u_half.x, 0.0, 1.0); inside = f * f; }\n"
	"	if (u_style == 3.0) { inside = 1.0; rim = 0.0; }\n"   // a hard edged rectangle
	"	gl_FragColor = vec4(u_color.rgb, inside * u_color.a + rim * 0.3 * clamp(u_color.a * 4.0, 0.0, 1.0));\n"
	"}\n";

// Plain rectangles (the effects' pixels) go out in batches: one draw for many,
// not one each. Weak phones (Mali, older Samsungs) choke on thousands of draws.
static const char *rect_vs =
	"attribute vec2 a_pos;\n"
	"attribute vec4 a_color;\n"
	"uniform vec2 u_screen;\n"
	"varying vec4 v_color;\n"
	"void main() {\n"
	"	v_color = a_color;\n"
	"	gl_Position = vec4(a_pos.x / u_screen.x * 2.0 - 1.0, 1.0 - a_pos.y / u_screen.y * 2.0, 0.0, 1.0);\n"
	"}\n";

static const char *rect_fs =
	"varying vec4 v_color;\n"
	"void main() {\n"
	"	gl_FragColor = v_color;\n"
	"}\n";

#define MAXRECTS 2048
static GLfloat rect_pos[MAXRECTS * 6 * 2], rect_col[MAXRECTS * 6 * 4];
static int nrects;

static const char *text_fs =
	"uniform sampler2D u_font;\n"
	"uniform vec4 u_color;\n"
	"varying vec2 v_local;\n"
	"void main() {\n"
	"	gl_FragColor = vec4(u_color.rgb, u_color.a * texture2D(u_font, v_local).a);\n"
	"}\n";

static GLuint compile(GLenum type, const char *src)
{
	const char *parts[2] = { GL_SHADER_PREFIX, src };
#define DUMP_TAG "draw2d"
#ifndef __ANDROID__
	// checking: CARNAGE_DUMP_SHADERS=dir writes each shader as GLSL ES would see it
	if (const char *dir = getenv("CARNAGE_DUMP_SHADERS"))
	{
		static int n;
		char name[512];
		snprintf(name, sizeof name, "%s/%s%03d.%s", dir, DUMP_TAG, n++, type == GL_VERTEX_SHADER ? "vert" : "frag");
		if (FILE *f = fopen(name, "w")) { fprintf(f, "#version 100\nprecision mediump float;\n%s", src); fclose(f); }
	}
#endif
#undef DUMP_TAG
	GLuint s = glCreateShader(type);
	glShaderSource(s, 2, parts, NULL);
	glCompileShader(s);
	GLint ok = 0;
	glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
	if (!ok)
	{
		char log[1024];
		glGetShaderInfoLog(s, sizeof log, NULL, log);
		sys_log("draw2d shader: %s", log);
	}
	return s;
}

static GLuint link(const char *vs, const char *fs, const char *second = "a_local")
{
	GLuint p = glCreateProgram();
	GLuint v = compile(GL_VERTEX_SHADER, vs), f = compile(GL_FRAGMENT_SHADER, fs);
	glAttachShader(p, v);
	glAttachShader(p, f);
	glBindAttribLocation(p, 0, "a_pos");
	glBindAttribLocation(p, 1, second);
	glLinkProgram(p);
	glDeleteShader(v);
	glDeleteShader(f);
	GLint ok = 0;
	glGetProgramiv(p, GL_LINK_STATUS, &ok);
	if (!ok)
	{
		char log[1024];
		glGetProgramInfoLog(p, sizeof log, NULL, log);
		sys_log("draw2d link: %s", log);
	}
	return p;
}

void draw2d_setup(void)
{
	box_prog = link(vs_src, box_fs);
	b_screen = glGetUniformLocation(box_prog, "u_screen");
	b_color = glGetUniformLocation(box_prog, "u_color");
	b_half = glGetUniformLocation(box_prog, "u_half");
	b_corner = glGetUniformLocation(box_prog, "u_corner");
	b_ring = glGetUniformLocation(box_prog, "u_ring");
	b_style = glGetUniformLocation(box_prog, "u_style");

	rect_prog = link(rect_vs, rect_fs, "a_color");
	r_screen = glGetUniformLocation(rect_prog, "u_screen");

	text_prog = link(vs_src, text_fs);
	t_screen = glGetUniformLocation(text_prog, "u_screen");
	t_color = glGetUniformLocation(text_prog, "u_color");
	glUseProgram(text_prog);
	glUniform1i(glGetUniformLocation(text_prog, "u_font"), 0);

	// the 8x16 font as one row of glyphs, white with alpha
	static unsigned char atlas[16][95 * 8][4];
	for (int g = 0; g < 95; g++)
		for (int y = 0; y < 16; y++)
			for (int x = 0; x < 8; x++)
			{
				unsigned char *p = atlas[y][g * 8 + x];
				p[0] = p[1] = p[2] = 255;
				p[3] = textfont[g][y] & (0x80 >> x) ? 255 : 0;
			}
	glGenTextures(1, &font_tex);
	glBindTexture(GL_TEXTURE_2D, font_tex);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 95 * 8, 16, 0, GL_RGBA, GL_UNSIGNED_BYTE, atlas);
}

static int screen_w, screen_h, current;   // current program: 1 box, 2 text, 3 rects

// draw the rectangles waiting in the batch
static void flush(void)
{
	if (nrects == 0) return;
	glUseProgram(rect_prog);
	glUniform2f(r_screen, (GLfloat)screen_w, (GLfloat)screen_h);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, rect_pos);
	glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 0, rect_col);
	glDrawArrays(GL_TRIANGLES, 0, nrects * 6);
	nrects = 0;
	current = 3;
}

void draw2d_begin(int w, int h)
{
	flush();
	screen_w = w;
	screen_h = h;
	current = 0;
	glViewport(0, 0, w, h);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glEnableVertexAttribArray(0);
	glEnableVertexAttribArray(1);
	glUseProgram(box_prog);
	glUniform1f(b_style, 0);
	glUniform1f(b_ring, 0);
}

void draw2d_end(void)
{
	flush();
	glDisableVertexAttribArray(1);
	glDisable(GL_BLEND);
}

static void quad(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1)
{
	const GLfloat pos[] = { x0, y0, x1, y0, x0, y1, x1, y1 };
	const GLfloat loc[] = { u0, v0, u1, v0, u0, v1, u1, v1 };
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, pos);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 0, loc);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

static void use_box(void)
{
	flush();
	if (current != 1)
	{
		glUseProgram(box_prog);
		glUniform2f(b_screen, (GLfloat)screen_w, (GLfloat)screen_h);
		current = 1;
	}
}

void draw2d_box(float x, float y, float hw, float hh, float corner, float r, float g, float b, float a)
{
	use_box();
	glUniform4f(b_color, r, g, b, a);
	glUniform2f(b_half, hw, hh);
	glUniform1f(b_corner, corner);
	glUniform1f(b_ring, 0);
	quad(x - hw - 1, y - hh - 1, x + hw + 1, y + hh + 1, -hw - 1, -hh - 1, hw + 1, hh + 1);
}

void draw2d_rect(float x0, float y0, float x1, float y1, float r, float g, float b, float a)
{
	if (nrects == MAXRECTS) flush();
	GLfloat *v = rect_pos + nrects * 12, *c = rect_col + nrects * 24;
	const GLfloat xy[12] = { x0, y0, x1, y0, x0, y1, x1, y0, x1, y1, x0, y1 };
	memcpy(v, xy, sizeof xy);
	for (int i = 0; i < 6; i++) { c[i * 4] = r; c[i * 4 + 1] = g; c[i * 4 + 2] = b; c[i * 4 + 3] = a; }
	nrects++;
}

void draw2d_dot(float x, float y, float radius, int soft, float r, float g, float b, float a)
{
	use_box();
	glUniform1f(b_style, soft ? 1.0f : 2.0f);
	draw2d_box(x, y, radius, radius, radius, r, g, b, a);
	glUniform1f(b_style, 0);
}

void draw2d_ring(float x, float y, float radius, float thickness, float r, float g, float b, float a)
{
	use_box();
	glUniform4f(b_color, r, g, b, a);
	glUniform2f(b_half, radius, radius);
	glUniform1f(b_corner, radius);
	glUniform1f(b_ring, thickness);
	float e = radius + 1;
	quad(x - e, y - e, x + e, y + e, -e, -e, e, e);
	glUniform1f(b_ring, 0);
}

void draw2d_additive(int on)
{
	flush();
	glBlendFunc(GL_SRC_ALPHA, on ? GL_ONE : GL_ONE_MINUS_SRC_ALPHA);
}

float draw2d_text_width(const char *s, float scale)
{
	return strlen(s) * 8 * scale;
}

void draw2d_text(const char *s, float x, float y, float scale, int align, float r, float g, float b, float a)
{
	flush();
	if (current != 2)
	{
		glUseProgram(text_prog);
		glUniform2f(t_screen, (GLfloat)screen_w, (GLfloat)screen_h);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, font_tex);
		current = 2;
	}
	float gw = 8 * scale, gh = 16 * scale;
	float width = draw2d_text_width(s, scale);
	if (align == 0) x -= width / 2;
	else if (align > 0) x -= width;
	x = floorf(x);
	float top = floorf(y - gh / 2);
	glUniform4f(t_color, r, g, b, a);
	for (; *s; s++, x += gw)
	{
		int c = (unsigned char)*s - 32;
		if (c < 0 || c >= 95) continue;
		quad(x, top, x + gw, top + gh, c / 95.0f, 0, (c + 1) / 95.0f, 1);
	}
}
