// draw2d.cpp -- see draw2d.h.

#include "gl_api.h"
#include "draw2d.h"
#include "textfont.h"
#include <math.h>
#include <string.h>

static GLuint box_prog, text_prog, font_tex;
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
	GLuint s = glCreateShader(type);
	glShaderSource(s, 2, parts, NULL);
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

void draw2d_setup(void)
{
	box_prog = link(vs_src, box_fs);
	b_screen = glGetUniformLocation(box_prog, "u_screen");
	b_color = glGetUniformLocation(box_prog, "u_color");
	b_half = glGetUniformLocation(box_prog, "u_half");
	b_corner = glGetUniformLocation(box_prog, "u_corner");
	b_ring = glGetUniformLocation(box_prog, "u_ring");
	b_style = glGetUniformLocation(box_prog, "u_style");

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

static int screen_w, screen_h, current;   // current program: 1 box, 2 text

void draw2d_begin(int w, int h)
{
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
	use_box();
	glUniform1f(b_style, 3.0f);
	glUniform4f(b_color, r, g, b, a);
	glUniform1f(b_ring, 0);
	quad(x0, y0, x1, y1, 0, 0, 0, 0);
	glUniform1f(b_style, 0);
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
	glBlendFunc(GL_SRC_ALPHA, on ? GL_ONE : GL_ONE_MINUS_SRC_ALPHA);
}

float draw2d_text_width(const char *s, float scale)
{
	return strlen(s) * 8 * scale;
}

void draw2d_text(const char *s, float x, float y, float scale, int align, float r, float g, float b, float a)
{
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
