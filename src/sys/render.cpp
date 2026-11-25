// render.cpp -- shows the emulated VGA screen with OpenGL, the same on PC
// and Android: the 320x200 picture (or the 640x400 text screen) through a
// sharp bilinear filter, at 4:3 (Default), stretched, or at whole-number
// multiples (Integer).

#include "gl_api.h"
#include "render.h"
#include "draw2d.h"
#include "sys.h"
#include "settings.h"
#include "effects.h"
#include <math.h>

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

// Sharp bilinear: nearest-looking pixels, smoothed only at their edges
static const char *fragment_src =
	"#ifdef GL_FRAGMENT_PRECISION_HIGH\n"
	"precision highp float;\n"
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
	const char *parts[2] = { GL_SHADER_PREFIX, src };
	GLuint s = glCreateShader(type);
	glShaderSource(s, 2, parts, NULL);
	glCompileShader(s);
	GLint ok = 0;
	glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
	if (!ok)
	{
		char log[512];
		glGetShaderInfoLog(s, sizeof log, NULL, log);
		sys_log("shader: %s", log);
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

void render_setup(void)
{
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
	draw2d_setup();
}

void render_rect(int w, int h, int *x, int *y, int *vw, int *vh)
{
	*vw = w;
	*vh = h;
	if (settings.display == DISPLAY_INTEGER)
	{
		// square pixels, the biggest whole multiple of 320x200 that fits
		int n = w / 320 < h / 200 ? w / 320 : h / 200;
		if (n >= 1) { *vw = 320 * n; *vh = 200 * n; }
		else if (w * 3 > h * 4) *vw = h * 4 / 3;
		else *vh = w * 3 / 4;
	}
	else if (settings.display != DISPLAY_STRETCH)
	{
		// 4:3, as on a CRT
		if (w * 3 > h * 4) *vw = h * 4 / 3;
		else *vh = w * 3 / 4;
	}
	*x = (w - *vw) / 2;
	*y = (h - *vh) / 2;
}

void render_game(int w, int h)
{
	static const GLfloat quad[] = { -1, -1, 1, -1, -1, 1, 1, 1 };
	glUseProgram(program);
	glDisable(GL_BLEND);
	glViewport(0, 0, w, h);
	glClearColor(0, 0, 0, 1);
	glClear(GL_COLOR_BUFFER_BIT);

	int x, y, vw, vh;
	render_rect(w, h, &x, &y, &vw, &vh);
	float sx, sy;
	effects_shake(&sx, &sy);
	glViewport(x + (int)lrintf(sx * vw / 320), y - (int)lrintf(sy * vh / 200), vw, vh);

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
