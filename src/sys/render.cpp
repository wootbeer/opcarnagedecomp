// render.cpp -- shows the emulated VGA screen with OpenGL, the same on PC
// and Android.
//
// Each frame: the 320x200 picture (or the 640x400 text screen) goes through
// the Screen filter (Off is a sharp bilinear scale), then Bloom and Color, at
// 4:3 (Default), stretched or whole multiples (Integer).
//
// In the rooms, with any layer setting on, the picture is first put together
// at 320x200 (compose): the game's frame and which pixels are sprites
// (sys_vram_mask), a kept layer of marks on the floor and walls, shadows,
// this frame's lights, ambient occlusion and heat shimmer.
//
// Widescreen: the playfield (rows 0-191) fills the screen and the status
// line (rows 192-199) is drawn over its bottom edge in three parts.
//
// Bloom (as in snprecomp) picks bright, strongly coloured pixels with red in
// them (the walls are strong teals and blues too) and blurs them at two sizes.

#include "gl_api.h"
#include <math.h>
#include <string.h>
#include <string>
#include "render.h"
#include "draw2d.h"
#include "hud.h"
#include "sys.h"
#include "settings.h"
#include "effects.h"
#include "plat.h"
#include "CARNAGE.H"

namespace {
#include "screen_filters.inc"
}

// ---- shaders ------------------------------------------------------------------

static const char *vertex_src =
	"attribute vec2 a_pos;\n"
	"varying vec2 v_uv;\n"
	"void main() {\n"
	"	v_uv = vec2(a_pos.x * 0.5 + 0.5, 0.5 - a_pos.y * 0.5);\n"
	"	gl_Position = vec4(a_pos, 0.0, 1.0);\n"
	"}\n";

// What every picture shader starts with: the names the filters use, in GLSL 1.00
static const char *picture_header =
	"#ifdef GL_FRAGMENT_PRECISION_HIGH\n"
	"precision highp float;\n"
	"#endif\n"
	"uniform sampler2D Texture;\n"
	"uniform vec2 SourceSize;\n"
	"uniform vec4 TexRect;\n"
	"uniform vec2 OutputSize;\n"
	"varying vec2 v_uv;\n"
	"// Centre of the 1x pixel containing `pixel`, nearest.\n"
	"vec4 src_texel(vec2 pixel) {\n"
	"  vec2 p = clamp(floor(pixel), vec2(0.0), SourceSize - vec2(1.0));\n"
	"  vec2 t = (p + vec2(0.5)) / SourceSize;\n"
	"  return texture2D(Texture, mix(TexRect.xy, TexRect.zw, t));\n"
	"}\n"
	"#define FragColor gl_FragColor\n"
	"#define main filter_main\n";

// Off: sharp bilinear, nearest-looking pixels smoothed only at their edges
static const char *sharp_body =
	"uniform vec2 Prescale;\n"
	"void main() {\n"
	"	vec2 texel = v_uv * SourceSize;\n"
	"	vec2 range = 0.5 - 0.5 / Prescale;\n"
	"	vec2 d = fract(texel) - 0.5;\n"
	"	vec2 f = (d - clamp(d, -range, range)) * Prescale + 0.5;\n"
	"	FragColor = texture2D(Texture, (floor(texel) + f) / SourceSize);\n"
	"}\n";

// Scanlines (as gsrandroid): each line full brightness through its middle,
// darker toward its edges; columns stay sharp
static const char *scanline_body =
	"void main() {\n"
	"	vec2 px = v_uv * SourceSize;\n"
	"	vec3 c = src_texel(px).rgb;\n"
	"	float d = abs(fract(px.y) - 0.5) * 2.0;\n"
	"	float shade = 1.0 - 0.45 * d * d;\n"
	"	FragColor = vec4(min(c * shade * 1.08, vec3(1.0)), 1.0);\n"
	"}\n";

// After the filter: bloom, colour and brightness
static const char *picture_footer =
	"#undef main\n"
	"uniform sampler2D BloomA;\n"
	"uniform sampler2D BloomB;\n"
	"uniform float BloomStrength;\n"
	"uniform vec3 Lift;\n"
	"uniform vec3 Gain;\n"
	"uniform float Contrast;\n"
	"uniform float Saturation;\n"
	"uniform float Brightness;\n"
	"uniform float SpriteMask;\n"   // 1: the picture's alpha says which pixels are sprites
	"vec3 BloomKey(vec3 c) {\n"
	"	float hi = max(c.r, max(c.g, c.b));\n"
	"	float lo = min(c.r, min(c.g, c.b));\n"
	"	float s = (hi - lo) / max(hi, 1e-3);\n"
	"	float w = smoothstep(0.84, 0.94, s) * smoothstep(0.20, 0.50, hi);\n"
	"	w *= smoothstep(0.15, 0.35, c.r / max(hi, 1e-3));\n"   // warm and magenta light: not the teal and blue walls
	"	return (c / max(hi, 1e-3)) * w;\n"
	"}\n"
	"void main() {\n"
	"	filter_main();\n"
	"	vec3 c = clamp(gl_FragColor.rgb, 0.0, 1.0);\n"
	"	if (BloomStrength > 0.0) {\n"
	"		vec3 glow = (texture2D(BloomA, v_uv).rgb + texture2D(BloomB, v_uv).rgb) * 0.5;\n"
	"		vec3 here = BloomKey(src_texel(v_uv * SourceSize).rgb);\n"
	"		vec3 added = min(max(glow - here * 0.8, 0.0) * BloomStrength, 0.6);\n"
	"		added *= 1.0 - 0.75 * SpriteMask * step(0.25, src_texel(v_uv * SourceSize).a);\n"   // enemies over lava stay clear
	"		c = 1.0 - (1.0 - c) * (1.0 - added);\n"
	"	}\n"
	"	c = (c - 0.5) * Contrast + 0.5;\n"
	"	float luma = dot(c, vec3(0.299, 0.587, 0.114));\n"
	"	c = mix(vec3(luma), c, Saturation);\n"
	"	c = c * Gain + Lift;\n"
	"	gl_FragColor = vec4(clamp(c * Brightness, 0.0, 1.0), 1.0);\n"
	"}\n";

// Bloom passes, into small textures that cover the picture
static const char *bloom_extract_src =
	"uniform sampler2D Texture;\n"
	"uniform vec2 SourceSize;\n"
	"uniform vec2 Step;\n"   // the input's texel size
	"varying vec2 v_uv;\n"
	"vec3 BloomKey(vec3 c) {\n"
	"	float hi = max(c.r, max(c.g, c.b));\n"
	"	float lo = min(c.r, min(c.g, c.b));\n"
	"	float s = (hi - lo) / max(hi, 1e-3);\n"
	"	float w = smoothstep(0.84, 0.94, s) * smoothstep(0.20, 0.50, hi);\n"
	"	w *= smoothstep(0.15, 0.35, c.r / max(hi, 1e-3));\n"   // warm and magenta light: not the teal and blue walls
	"	return (c / max(hi, 1e-3)) * w;\n"
	"}\n"
	"void main() {\n"
	"	vec2 uv = vec2(v_uv.x, 1.0 - v_uv.y);\n"   // render target rows run bottom up
	"	vec3 s = BloomKey(texture2D(Texture, uv + vec2(-0.25, -0.25) * Step).rgb)\n"
	"		+ BloomKey(texture2D(Texture, uv + vec2(0.25, -0.25) * Step).rgb)\n"
	"		+ BloomKey(texture2D(Texture, uv + vec2(-0.25, 0.25) * Step).rgb)\n"
	"		+ BloomKey(texture2D(Texture, uv + vec2(0.25, 0.25) * Step).rgb);\n"
	"	gl_FragColor = vec4(s * 0.25, 1.0);\n"
	"}\n";

static const char *bloom_copy_src =
	"uniform sampler2D Texture;\n"
	"varying vec2 v_uv;\n"
	"void main() { gl_FragColor = texture2D(Texture, vec2(v_uv.x, 1.0 - v_uv.y)); }\n";

// Gaussian, sigma 3 texels, 13 taps, one direction
static const char *bloom_blur_src =
	"uniform sampler2D Texture;\n"
	"uniform vec2 Step;\n"
	"varying vec2 v_uv;\n"
	"void main() {\n"
	"	vec2 uv = vec2(v_uv.x, 1.0 - v_uv.y);\n"
	"	vec3 sum = vec3(0.0);\n"
	"	float total = 0.0;\n"
	"	for (int i = -6; i <= 6; i++) {\n"
	"		float w = exp(-float(i * i) / 18.0);\n"
	"		sum += texture2D(Texture, uv + Step * float(i)).rgb * w;\n"
	"		total += w;\n"
	"	}\n"
	"	gl_FragColor = vec4(sum / total, 1.0);\n"
	"}\n";

static GLuint compile(GLenum type, const char *src)
{
	const char *parts[2] = { GL_SHADER_PREFIX, src };
#define DUMP_TAG "render"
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
		sys_log("shader: %s", log);
		glDeleteShader(s);
		return 0;
	}
	return s;
}

static GLuint link(const char *fs)
{
	GLuint v = compile(GL_VERTEX_SHADER, vertex_src), f = v ? compile(GL_FRAGMENT_SHADER, fs) : 0;
	if (!f) { if (v) glDeleteShader(v); return 0; }
	GLuint p = glCreateProgram();
	glAttachShader(p, v);
	glAttachShader(p, f);
	glBindAttribLocation(p, 0, "a_pos");
	glLinkProgram(p);
	glDeleteShader(v);
	glDeleteShader(f);
	GLint ok = 0;
	glGetProgramiv(p, GL_LINK_STATUS, &ok);
	if (!ok)
	{
		char log[1024];
		glGetProgramInfoLog(p, sizeof log, NULL, log);
		sys_log("shader link: %s", log);
		glDeleteProgram(p);
		return 0;
	}
	return p;
}

// ---- the picture programs, one for each Screen filter --------------------------

struct picture_program
{
	GLuint id;
	int tried;
	GLint texture, source_size, tex_rect, output_size, prescale;
	GLint bloom_a, bloom_b, bloom_strength, lift, gain, contrast, saturation, brightness, sprite_mask;
};

static picture_program programs[FILTER_COUNT];

static void build(picture_program *p, int filter)
{
	p->tried = 1;
	std::string body;
	switch (filter)
	{
	case FILTER_LCD: body = kLcd3xFragment; break;
	case FILTER_CRT:
	case FILTER_CRT_CURVED:
		body = kLottesFragment;
		if (filter == FILTER_CRT)
		{
			// flat, like the other ports: Lottes' curvature at 0
			for (const char *d : { "#define warpX 0.031", "#define warpY 0.041" })
			{
				size_t at = body.find(d);
				if (at != std::string::npos) body.replace(at, strlen(d), std::string(d, strlen(d) - 5) + "0.0");
			}
		}
		break;
	case FILTER_SCANLINES: body = scanline_body; break;
	case FILTER_XBR: body = kXbrFragment; break;
	default: body = sharp_body; break;
	}
	std::string fs = std::string(picture_header) + body + picture_footer;
	p->id = link(fs.c_str());
	if (!p->id) return;
	GLuint id = p->id;
	p->texture = glGetUniformLocation(id, "Texture");
	p->source_size = glGetUniformLocation(id, "SourceSize");
	p->tex_rect = glGetUniformLocation(id, "TexRect");
	p->output_size = glGetUniformLocation(id, "OutputSize");
	p->prescale = glGetUniformLocation(id, "Prescale");
	p->bloom_a = glGetUniformLocation(id, "BloomA");
	p->bloom_b = glGetUniformLocation(id, "BloomB");
	p->bloom_strength = glGetUniformLocation(id, "BloomStrength");
	p->lift = glGetUniformLocation(id, "Lift");
	p->gain = glGetUniformLocation(id, "Gain");
	p->contrast = glGetUniformLocation(id, "Contrast");
	p->saturation = glGetUniformLocation(id, "Saturation");
	p->brightness = glGetUniformLocation(id, "Brightness");
	p->sprite_mask = glGetUniformLocation(id, "SpriteMask");
}

// The status line over the picture in Widescreen: colour 0 is see-through,
// Tint darkens it for the shadow
static const char *hud_src =
	"uniform sampler2D Texture;\n"
	"uniform vec4 Tint;\n"
	"uniform vec4 Area;\n"   // the part of the status line: x, y, width, height in texture units
	"varying vec2 v_uv;\n"
	"void main() {\n"
	"	vec4 c = texture2D(Texture, Area.xy + v_uv * Area.zw);\n"
	"	gl_FragColor = vec4(c.rgb * Tint.rgb, c.a * Tint.a);\n"
	"}\n";

// Layers: put the room's picture together. Texture rows: the game's frame has
// the top at v = 0, the layers drawn with draw2d have it at v = 1.
static const char *compose_src =
	"#ifdef GL_FRAGMENT_PRECISION_HIGH\n"   // distances in game pixels overflow mediump (half floats on Mali)
	"precision highp float;\n"
	"#endif\n"
	"uniform sampler2D Game;\n"     // alpha: 0 background, 0.5 a sprite, 1 a sprite flashing (hit)
	"uniform sampler2D Decals;\n"   // premultiplied
	"uniform sampler2D Lights;\n"
	"uniform float Rows;\n"         // how much of the frame: 1, or 0.96 without the status line
	"uniform float UseDecals;\n"
	"uniform float UseShadows;\n"
	"uniform float UseLights;\n"
	"uniform float Ambient;\n"
	"uniform sampler2D Occlusion;\n"   // the walls' soft shade, top row at v = 0
	"uniform float UseAO;\n"
	"uniform float Shimmer;\n"         // 0 off, else the time in seconds
	"uniform sampler2D Glow;\n"        // Lava glow: bloom's blurred warm light, top at v = 0
	"uniform float UseGlow;\n"         // 0 off, else its strength (it flickers)
	"uniform vec3 MainLight;\n"        // Moving shadows: x, y in game pixels, strength
	"uniform float UseRelief;\n"
	"uniform float HitFlash;\n"       // how white a sprite just hit goes
	"varying vec2 v_uv;\n"
	"float hot(vec2 p) {\n"            // lava and fire: strong reds
	"	vec3 c = texture2D(Game, p).rgb;\n"
	"	return step(0.35, c.r) * step(c.g * 2.0, c.r) * step(c.b * 2.0, c.r);\n"
	"}\n"
	"float glowing(vec3 c) {\n"     // fire and explosions don't cast shadows
	"	float hi = max(c.r, max(c.g, c.b));\n"
	"	float lo = min(c.r, min(c.g, c.b));\n"
	"	return smoothstep(0.55, 0.85, hi) * smoothstep(0.4, 0.7, (hi - lo) / max(hi, 1e-3)) * step(c.b, c.r);\n"
	"}\n"
	"void main() {\n"
	"	float gy = (1.0 - v_uv.y) * Rows;\n"
	"	vec2 g = vec2(v_uv.x, gy);\n"
	"	if (Shimmer > 0.0 && gy < 0.96) {\n"   // hot air rises: look for heat below
	"		float h = (hot(g) + hot(g + vec2(0.0, 3.0 / 200.0)) + hot(g + vec2(0.0, 7.0 / 200.0)) * 0.8\n"
	"			+ hot(g + vec2(0.0, 12.0 / 200.0)) * 0.6) / 3.4;\n"
	"		float px = g.x * 320.0, py = g.y * 200.0;\n"
	"		g += h * vec2(sin(py * 0.9 + Shimmer * 7.0) * 0.6 / 320.0, cos(px * 0.5 + Shimmer * 5.0) * 0.4 / 200.0);\n"
	"	}\n"
	"	vec4 c = texture2D(Game, g);\n"
	"	if (gy < 0.96) {\n"             // the playfield, not the status line
	"		float bg = 1.0 - step(0.25, c.a);\n"   // casters below are step(0.4): sprites set into walls cast no shadow
	"		vec2 l = vec2(v_uv.x, 1.0 - gy);\n"
	"		if (UseDecals > 0.0) {\n"
	"			vec4 d = texture2D(Decals, l);\n"
	"			d *= min(1.0, 0.7 / max(d.a, 1e-3));\n"   // many on one spot: dark, never a black hole
	"			c.rgb = c.rgb * (1.0 - d.a * bg) + d.rgb * bg;\n"
	"		}\n"
	"		if (UseShadows > 0.0) {\n"   // light from the top left
	"			vec4 s = texture2D(Game, g - vec2(2.0 / 320.0, 3.0 / 200.0));\n"
	"			c.rgb *= 1.0 - 0.42 * step(0.4, s.a) * bg * (1.0 - glowing(s.rgb));\n"
	"		}\n"
	"		if (UseAO > 0.0) {\n"
	"			float o = texture2D(Occlusion, vec2(v_uv.x, gy)).r;\n"
	"			float s = 0.0;\n"   // under the sprites: a soft blot down and right, as the light comes from the top left
	"			s += step(0.4, texture2D(Game, g - vec2(1.0 / 320.0, 1.0 / 200.0)).a);\n"
	"			s += step(0.4, texture2D(Game, g - vec2(2.0 / 320.0, 2.0 / 200.0)).a);\n"
	"			s += step(0.4, texture2D(Game, g - vec2(3.0 / 320.0, 2.0 / 200.0)).a);\n"
	"			s += step(0.4, texture2D(Game, g - vec2(2.0 / 320.0, 3.0 / 200.0)).a);\n"
	"			s += step(0.4, texture2D(Game, g - vec2(1.0 / 320.0, 2.0 / 200.0)).a);\n"
	"			s += step(0.4, texture2D(Game, g - vec2(3.0 / 320.0, 4.0 / 200.0)).a);\n"
	"			s += step(0.4, texture2D(Game, g - vec2(4.0 / 320.0, 3.0 / 200.0)).a);\n"
	"			c.rgb *= 1.0 - bg * (0.4 * o + 0.3 * s / 7.0);\n"
	"		}\n"
	"		vec4 L = texture2D(Lights, l);\n"
	"		vec3 glow = UseGlow > 0.0 ? texture2D(Glow, vec2(v_uv.x, 1.0 - v_uv.y)).rgb * UseGlow * (1.0 - 0.85 * hot(g)) * (1.0 - 0.3 * step(0.25, c.a)) : vec3(0.0);\n"   // on what's around the lava, not the lava; a little less on the sprites
	"		if (MainLight.z > 0.0) {\n"   // shadows thrown away from the strongest light
	"			vec2 to = g * vec2(320.0, 200.0) - MainLight.xy;\n"
	"			float d = length(to * 0.01) * 100.0;\n"   // scaled: no overflow even in mediump
	"			float fall = MainLight.z * clamp(1.0 - d / 140.0, 0.0, 1.0);\n"
	"			if (fall > 0.0 && d > 0.5) {\n"
	"				vec2 step1 = to / d / vec2(320.0, 200.0);\n"
	"				float o = step(0.4, texture2D(Game, g - step1 * 2.0).a) + step(0.4, texture2D(Game, g - step1 * 4.0).a)\n"
	"					+ step(0.4, texture2D(Game, g - step1 * 6.0).a);\n"
	"				c.rgb *= 1.0 - 0.5 * fall * bg * min(o, 2.0) * 0.5;\n"
	"			}\n"
	"		}\n"
	"		vec3 lit = (UseLights > 0.0 ? L.rgb : vec3(0.0)) * 1.6 + glow;\n"
	"		if (UseRelief > 0.0 && dot(lit, vec3(1.0)) > 0.01) {\n"   // bumps from the picture, lit from where the light is
	"			vec2 tx = vec2(1.0 / 320.0, 0.0), ty = vec2(0.0, 1.0 / 200.0);\n"
	"			vec3 w = vec3(0.3, 0.59, 0.11);\n"
	"			float hx = dot(texture2D(Game, g + tx).rgb - texture2D(Game, g - tx).rgb, w);\n"
	"			float hy = dot(texture2D(Game, g + ty).rgb - texture2D(Game, g - ty).rgb, w);\n"
	"			vec3 n = normalize(vec3(-hx * 3.0, -hy * 3.0, 1.0));\n"
	"			float lx = dot(texture2D(Lights, l + vec2(2.0 / 320.0, 0.0)).rgb - texture2D(Lights, l - vec2(2.0 / 320.0, 0.0)).rgb, vec3(1.0));\n"
	"			float ly = -dot(texture2D(Lights, l + vec2(0.0, 2.0 / 200.0)).rgb - texture2D(Lights, l - vec2(0.0, 2.0 / 200.0)).rgb, vec3(1.0));\n"
	"			vec3 ld = normalize(vec3(lx * 6.0, ly * 6.0, 0.7));\n"
	"			lit *= 0.45 + 0.9 * max(dot(n, ld), 0.0);\n"
	"		}\n"
	"		if (UseLights > 0.0) c.rgb = c.rgb * Ambient + c.rgb * lit + L.rgb * 0.05;\n"
	"		else c.rgb += c.rgb * lit;\n"
	"		c.rgb = mix(c.rgb, vec3(1.0), HitFlash * step(0.75, c.a));\n"   // only the sprite that was hit
	"	}\n"
	"	gl_FragColor = vec4(min(c.rgb, vec3(1.0)), c.a);\n"   // the sprite mask, for bloom
	"}\n";

// ---- textures and bloom targets ---------------------------------------------------

static GLuint tex_graphics, tex_text, tex_wide, tex_hud;
static uint32_t pix_graphics[320 * 200], pix_text[640 * 400];
static unsigned char pix_hud[320 * 8 * 4];
static GLuint hud_program;
static GLint hud_tint, hud_area;

struct target { GLuint tex, fbo; int w, h; };
static target bloom_level[2], bloom_temp[2];
static target layer_decals, layer_lights, composed[2];   // composed: 320x200, and 320x192 for Widescreen
static GLuint compose_program;
static struct compose_uniforms
{
	GLint rows, use_decals, use_shadows, use_lights, ambient, use_ao, shimmer, main_light, use_glow, use_relief, hit_flash;
} cu;
static int decals_clear;
static GLuint tex_occlusion;   // Ambient occlusion: the walls' soft shade, 320x200
static unsigned occlusion_hash = 1;
static GLuint bloom_extract, bloom_copy, bloom_blur;
static GLint be_source, be_step, bb_step;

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

static target make_target(int w, int h)
{
	target t;
	t.w = w;
	t.h = h;
	t.tex = make_texture(w, h);
	glGenFramebuffers(1, &t.fbo);
	glBindFramebuffer(GL_FRAMEBUFFER, t.fbo);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t.tex, 0);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	return t;
}

void render_setup(void)
{
	for (int i = 0; i < FILTER_COUNT; i++) programs[i] = picture_program();
	tex_graphics = make_texture(320, 200);
	tex_text = make_texture(640, 400);
	tex_wide = make_texture(320, 192);
	tex_hud = make_texture(320, 8);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	hud_program = link(hud_src);
	hud_tint = glGetUniformLocation(hud_program, "Tint");
	hud_area = glGetUniformLocation(hud_program, "Area");
	bloom_level[0] = make_target(320, 200);
	bloom_temp[0] = make_target(320, 200);
	bloom_level[1] = make_target(160, 100);
	bloom_temp[1] = make_target(160, 100);
	layer_decals = make_target(320, 200);
	layer_lights = make_target(320, 200);
	composed[0] = make_target(320, 200);
	composed[1] = make_target(320, 192);
	compose_program = link(compose_src);
	if (compose_program)
	{
		GLuint p = compose_program;
		glUseProgram(p);
		glUniform1i(glGetUniformLocation(p, "Game"), 0);
		glUniform1i(glGetUniformLocation(p, "Decals"), 1);
		glUniform1i(glGetUniformLocation(p, "Lights"), 2);
		glUniform1i(glGetUniformLocation(p, "Occlusion"), 3);
		glUniform1i(glGetUniformLocation(p, "Glow"), 4);
		cu.rows = glGetUniformLocation(p, "Rows");
		cu.use_decals = glGetUniformLocation(p, "UseDecals");
		cu.use_shadows = glGetUniformLocation(p, "UseShadows");
		cu.use_lights = glGetUniformLocation(p, "UseLights");
		cu.ambient = glGetUniformLocation(p, "Ambient");
		cu.use_ao = glGetUniformLocation(p, "UseAO");
		cu.shimmer = glGetUniformLocation(p, "Shimmer");
		cu.main_light = glGetUniformLocation(p, "MainLight");
		cu.use_glow = glGetUniformLocation(p, "UseGlow");
		cu.use_relief = glGetUniformLocation(p, "UseRelief");
		cu.hit_flash = glGetUniformLocation(p, "HitFlash");
	}
	decals_clear = 1;
	tex_occlusion = make_texture(320, 200);
	occlusion_hash = 1;   // remake it
	bloom_extract = link(bloom_extract_src);
	bloom_copy = link(bloom_copy_src);
	bloom_blur = link(bloom_blur_src);
	be_source = glGetUniformLocation(bloom_extract, "SourceSize");
	be_step = glGetUniformLocation(bloom_extract, "Step");
	bb_step = glGetUniformLocation(bloom_blur, "Step");
	GLuint samplers[] = { bloom_extract, bloom_copy, bloom_blur, hud_program };   // all read unit 0
	for (GLuint prog : samplers)
		if (prog) { glUseProgram(prog); glUniform1i(glGetUniformLocation(prog, "Texture"), 0); }
	draw2d_setup();
#ifndef __ANDROID__
	if (getenv("CARNAGE_DUMP_SHADERS"))   // checking: every filter, not just the one in use
		for (int i = 0; i < FILTER_COUNT; i++) build(&programs[i], i);
#endif
}

static const GLfloat quad[] = { -1, -1, 1, -1, -1, 1, 1, 1 };

static void draw_quad(void)
{
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, quad);
	glEnableVertexAttribArray(0);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

static void pass(GLuint program, const target &to, GLuint from)
{
	glBindFramebuffer(GL_FRAMEBUFFER, to.fbo);
	glViewport(0, 0, to.w, to.h);
	glUseProgram(program);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, from);
	draw_quad();
}

// The glowing parts at 320x200 and 160x100, blurred. A render target's
// rows run bottom up, so each pass reads its input at 1 - v: every texture
// then has the top of the picture at v = 0, like the game's own.
static void make_bloom(GLuint source, int sw, int sh)
{
	glUseProgram(bloom_extract);
	glUniform2f(be_source, (GLfloat)sw, (GLfloat)sh);
	glUniform2f(be_step, 1.0f / sw, 1.0f / sh);
	pass(bloom_extract, bloom_level[0], source);
	pass(bloom_copy, bloom_level[1], bloom_level[0].tex);
	for (int l = 0; l < 2; l++)
	{
		glUseProgram(bloom_blur);
		glUniform2f(bb_step, 1.0f / bloom_level[l].w, 0);
		pass(bloom_blur, bloom_temp[l], bloom_level[l].tex);
		glUseProgram(bloom_blur);
		glUniform2f(bb_step, 0, 1.0f / bloom_level[l].h);
		pass(bloom_blur, bloom_level[l], bloom_temp[l].tex);
	}
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

// ---- colour --------------------------------------------------------------------------

struct grade { float lift[3], gain[3], contrast, saturation; };

static const grade grades[] = {
	{ { 0, 0, 0 }, { 1, 1, 1 }, 1.00f, 1.00f },                          // Default
	{ { 0, 0, 0 }, { 1, 1, 1 }, 1.08f, 1.35f },                           // Vivid
	{ { 0.01f, 0, 0 }, { 1.06f, 1.00f, 0.88f }, 1.02f, 1.05f },           // Warm
	{ { 0, 0, 0.01f }, { 0.92f, 1.00f, 1.08f }, 1.02f, 1.00f },           // Cool
	{ { 0, 0.01f, 0.03f }, { 1.06f, 1.00f, 0.92f }, 1.12f, 0.90f },       // Cinematic
	{ { 0.01f, 0.01f, 0.01f }, { 0.97f, 0.97f, 0.97f }, 0.95f, 0.70f },   // Muted
};

// By sector: a look for each sector's rooms
static const grade sector_grades[8] = {
	{ { 0, 0.01f, 0.02f }, { 0.96f, 1.02f, 1.04f }, 1.05f, 1.10f },   // 1 teal machine rooms
	{ { 0.01f, 0, 0 }, { 1.04f, 1.00f, 0.95f }, 1.06f, 1.05f },       // 2 pipes and blue tiles
	{ { 0.02f, 0, 0 }, { 1.08f, 0.98f, 0.90f }, 1.10f, 1.15f },       // 3 lava
	{ { 0, 0.01f, 0.03f }, { 0.94f, 1.00f, 1.06f }, 1.08f, 1.00f },   // 4 caves and water
	{ { 0, 0.01f, 0.01f }, { 0.98f, 1.02f, 1.00f }, 1.12f, 0.90f },   // 5 dark halls
	{ { 0, 0, 0.02f }, { 0.97f, 0.99f, 1.05f }, 1.05f, 1.15f },       // 6 blue tiles
	{ { 0.01f, 0, 0.01f }, { 1.03f, 0.98f, 1.02f }, 1.08f, 1.05f },   // 7
	{ { 0, 0.01f, 0 }, { 0.98f, 1.04f, 0.98f }, 1.06f, 1.20f },       // 8 green and water
};

static const grade *current_grade(void)
{
	if (settings.color == COLOR_SECTOR)
	{
		// in the game's rooms; the menus and title keep the Default look
		if (currentroom > 0 && dstage >= 1 && dstage <= 8) return &sector_grades[dstage - 1];
		return &grades[0];
	}
	int c = settings.color;
	return &grades[c >= 0 && c < (int)(sizeof grades / sizeof grades[0]) ? c : 0];
}

static float bloom_strength(void)
{
	static const float s[BLOOM_COUNT] = { 0.0f, 0.6f, 0.9f, 1.2f, 1.6f };
	int b = settings.bloom;
	return b >= 0 && b < BLOOM_COUNT ? s[b] : 0;
}

// ---- the frame -------------------------------------------------------------------------

// Widescreen is for the rooms only (menus and full screen pictures stay 4:3),
// and for screens wider than 4:3
static int widescreen_now(int w, int h)
{
	return settings.widescreen != WIDE_OFF && sys_videomode == 0x13 && sys_playfield_on && w * 3 > h * 4;
}

// The rooms without the status line (rows 192-199): Widescreen, or the Minimal HUD
static int playfield_only(int w, int h)
{
	return widescreen_now(w, h) || (settings.hud == HUD_MINIMAL && sys_videomode == 0x13 && sys_playfield_on);
}

void render_rect(int w, int h, int *x, int *y, int *vw, int *vh)
{
	*vw = w;
	*vh = h;
	if (!widescreen_now(w, h) && playfield_only(w, h))
	{
		// Minimal HUD at 4:3: the playfield's 192 rows as big as they fit
		*vh = h * 200 / 192;
		if (settings.display != DISPLAY_STRETCH)
		{
			*vw = *vh * 4 / 3;
			if (*vw > w) { *vw = w; *vh = w * 3 / 4; }
		}
		*x = (w - *vw) / 2;
		*y = (h - *vh * 192 / 200) / 2;
		return;
	}
	if (widescreen_now(w, h))
	{
		// the playfield's 192 rows fill the height; the status line's 8 rows
		// would be below the screen
		if (settings.widescreen == WIDE_16_9 && w * 9 > h * 16) *vw = h * 16 / 9;
		*vh = h * 200 / 192;
		*x = (w - *vw) / 2;
		*y = 0;
		return;
	}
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

// ---- Layers ------------------------------------------------------------------------

// marks kept on the floor and walls: scorch and blood, treads, wall marks, casings
static int decals_on(void)
{
	return settings.fx_decals || settings.fx_treads || settings.fx_wallmarks || settings.fx_casings;
}

static int layers_on(void)
{
	return compose_program && sys_videomode == 0x13 && sys_playfield_on
		&& (decals_on() || settings.fx_shadows || settings.fx_lighting || settings.fx_hitflash
			|| settings.shimmer || settings.ao || settings.fx_treads
			|| settings.fx_dynshadows || settings.fx_roomglow || settings.fx_relief);
}

// Ambient occlusion: the room's wall rectangles (the game's collision walls)
// as the shade they put on the floor down and to the right of them. Made again when
// the walls change (a new room, a door opening).
static void update_occlusion(void)
{
	unsigned hash = 2166136261u;
	int n = nofwalls;
	if (n > 40) n = 40;
	for (int i = 0; i < n; i++)
		for (int k = 0; k < 4; k++) hash = (hash ^ (unsigned)(unsigned short)wall[i][k]) * 16777619u;
	hash ^= (unsigned)n;
	// turrets and spawn tunnels set into the walls count as wall: no shade on
	// them. A round cannon turns, so its place is where it sits (20, 21)
	int fixture[50][4], nf = 0;
	for (int i = 1; i < nofs && i < 50; i++)
		if (sys_wall_fixture(i))
		{
			int x = sd[i][1] == 15 ? sd[i][20] : sd[i][9], y = sd[i][1] == 15 ? sd[i][21] : sd[i][10];
			int f[4] = { x, y, x + sd[i][2] - 1, y + sd[i][3] - 1 };
			for (int k = 0; k < 4; k++) { fixture[nf][k] = f[k]; hash = (hash ^ (unsigned)(unsigned short)f[k]) * 16777619u; }
			nf++;
		}
	if (hash == occlusion_hash) return;
	occlusion_hash = hash;

	static float a[200][320];
	memset(a, 0, sizeof a);
	static unsigned char solid[200][320];
	memset(solid, 0, sizeof solid);
	for (int i = 0; i < n + nf; i++)
	{
		const int *w = i < n ? (const int *)0 : fixture[i - n];
		int x1 = w ? w[0] : wall[i][0], y1 = w ? w[1] : wall[i][1], x2 = w ? w[2] : wall[i][2], y2 = w ? w[3] : wall[i][3];
		if (x1 > x2) { int t = x1; x1 = x2; x2 = t; }
		if (y1 > y2) { int t = y1; y1 = y2; y2 = t; }
		if (x1 < 0) x1 = 0;
		if (y1 < 0) y1 = 0;
		if (x2 > 319) x2 = 319;
		if (y2 > 199) y2 = 199;
		for (int y = y1; y <= y2; y++)
			for (int x = x1; x <= x2; x++) { a[y][x] = 1; solid[y][x] = 1; }
	}
	// The game's art is lit from the top left (its baked shadows fall down
	// and to the right, under the sprites too), so the walls' shade does the
	// same: a floor pixel is shaded by a wall up and to the left of it, the
	// nearer the darker, over about 10 pixels
	for (int y = 0; y < 200; y++)
		for (int x = 0; x < 320; x++)
		{
			float o = 0;
			if (!solid[y][x])
				for (int k = 1; k <= 10; k++)
				{
					int xx = x - (k * 7 + 5) / 10, yy = y - k;
					if (xx < 0 || yy < 0) break;
					if (solid[yy][xx]) { float f = 1 - k / 11.0f; o = f * f; break; }
				}
			a[y][x] = o;
		}
	static uint32_t pix[200 * 320];
	for (int y = 0; y < 200; y++)
		for (int x = 0; x < 320; x++)
		{
			float o = solid[y][x] ? 0 : a[y][x];
			unsigned v = (unsigned)(o * 255);
			pix[y * 320 + x] = 0xFF000000u | v << 16 | v << 8 | v;
		}
	glActiveTexture(GL_TEXTURE3);
	glBindTexture(GL_TEXTURE_2D, tex_occlusion);
	glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 320, 200, GL_RGBA, GL_UNSIGNED_BYTE, pix);
	glActiveTexture(GL_TEXTURE0);
}

// The room's picture with the layers, into composed[wide]; the frame is in
// tex_graphics with the sprite mask in its alpha
static int glow_ready;   // bloom's blurred warm light was made this frame (Lava glow)

static GLuint compose(int wide)
{
	// scorch, blood and dirt: kept, added to as they happen
	glBindFramebuffer(GL_FRAMEBUFFER, layer_decals.fbo);
	if (effects_room_changed() || decals_clear || !decals_on())
	{
		glViewport(0, 0, 320, 200);
		glClearColor(0, 0, 0, 0);
		glClear(GL_COLOR_BUFFER_BIT);
		decals_clear = 0;
	}
	draw2d_begin(320, 200);
	glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
	effects_draw_decals();
	draw2d_end();

	// this frame's lights
	glBindFramebuffer(GL_FRAMEBUFFER, layer_lights.fbo);
	glViewport(0, 0, 320, 200);
	glClearColor(0, 0, 0, 0);
	glClear(GL_COLOR_BUFFER_BIT);
	if (settings.fx_lighting)
	{
		glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);   // light in the colour
		draw2d_begin(320, 200);
		draw2d_additive(1);
		effects_draw_lights();
		draw2d_end();
	}
	glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

	const target &to = composed[wide ? 1 : 0];
	glBindFramebuffer(GL_FRAMEBUFFER, to.fbo);
	glViewport(0, 0, to.w, to.h);
	glDisable(GL_BLEND);
	glUseProgram(compose_program);
	const compose_uniforms &u = cu;
	glUniform1f(u.rows, wide ? 0.96f : 1.0f);
	glUniform1f(u.use_decals, decals_on() ? 1.0f : 0.0f);
	glUniform1f(u.use_shadows, settings.fx_shadows ? 1.0f : 0.0f);
	glUniform1f(u.use_lights, settings.fx_lighting ? 1.0f : 0.0f);
	glUniform1f(u.ambient, settings.fx_lighting == LIGHT_DARK ? 0.72f : 1.0f);
	glUniform1f(u.use_ao, settings.ao ? 1.0f : 0.0f);
	// the clock wrapped to one turn: mediump GPUs (Mali) lose big numbers
	glUniform1f(u.shimmer, settings.shimmer ? 0.001f + (float)fmod(effects_clock(), 6.283185307) : 0.0f);
	if (settings.ao) update_occlusion();
	float lx = 0, ly = 0, strength = settings.fx_dynshadows && !settings.reduce_flash ? effects_main_light(&lx, &ly) : 0;
	glUniform3f(u.main_light, lx, ly, strength);
	float flicker = 0.9f + 0.06f * sinf((float)effects_clock() * 7.3f) + 0.04f * sinf((float)effects_clock() * 17.1f);
	glUniform1f(u.use_glow, settings.fx_roomglow && glow_ready ? 0.9f * flicker : 0.0f);
	glUniform1f(u.use_relief, settings.fx_relief ? 1.0f : 0.0f);
	glUniform1f(u.hit_flash, settings.reduce_flash ? 0.4f : 0.85f);
	glActiveTexture(GL_TEXTURE4);
	glBindTexture(GL_TEXTURE_2D, bloom_level[1].tex);
	glActiveTexture(GL_TEXTURE3);
	glBindTexture(GL_TEXTURE_2D, tex_occlusion);
	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, layer_decals.tex);
	glActiveTexture(GL_TEXTURE2);
	glBindTexture(GL_TEXTURE_2D, layer_lights.tex);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, tex_graphics);
	draw_quad();
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	return to.tex;
}

// The status line in Widescreen, over the bottom of the playfield
static void draw_hud(int w, int h, int x, int vw)
{
	if (!hud_program) return;
	unsigned char row[320 * 8];
	memcpy(row, sys_vram + 192 * 320, sizeof row);
	for (int i = 0; i < 320 * 8; i++)
	{
		unsigned char c = row[i], *o = pix_hud + i * 4;
		o[0] = (unsigned char)((sys_dac[c * 3] & 63) * 255 / 63);
		o[1] = (unsigned char)((sys_dac[c * 3 + 1] & 63) * 255 / 63);
		o[2] = (unsigned char)((sys_dac[c * 3 + 2] & 63) * 255 / 63);
		o[3] = c ? 255 : 0;
	}
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, tex_hud);
	glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 320, 8, GL_RGBA, GL_UNSIGNED_BYTE, pix_hud);

	// a game pixel's size, as on the original 4:3 screen (taller than wide)
	float ph = h / 192.0f, pw = ph * 5 / 6;
	// the shadow one game pixel down and right, like the score's at the top
	int sx = (int)(pw + 0.5f) > 1 ? (int)(pw + 0.5f) : 1, sy = (int)(ph + 0.5f) > 1 ? (int)(ph + 0.5f) : 1;
	int margin = (int)(pw * 4), top = (int)(h - ph * 9);
	static const struct { int from, to, place; } parts[] = {
		{ 0, 96, -1 },     // weapon and ammo
		{ 96, 210, 0 },    // heart and health bar
		{ 250, 320, 1 },   // power-up
	};
	glUseProgram(hud_program);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	for (int pass = 0; pass < 2; pass++)
		for (const auto &part : parts)
		{
			int width = (int)((part.to - part.from) * pw + 0.5f), height = (int)(ph * 8 + 0.5f);
			int left = part.place < 0 ? x + margin : part.place > 0 ? x + vw - margin - width : x + (vw - width) / 2;
			int ox = pass == 0 ? sx : 0, oy = pass == 0 ? sy : 0;
			glViewport(left + ox, h - top - height - oy, width, height);
			if (pass == 0) glUniform4f(hud_tint, 0, 0, 0, 0.85f);
			else glUniform4f(hud_tint, 1, 1, 1, 1);
			glUniform4f(hud_area, part.from / 320.0f, 0, (part.to - part.from) / 320.0f, 1);
			draw_quad();
		}
	glDisable(GL_BLEND);
	glViewport(0, 0, w, h);
	if (settings.fx_crackle)
	{
		// the health bar's crackle, where the middle part went
		int width = (int)((210 - 96) * pw + 0.5f), left = x + (vw - width) / 2;
		draw2d_begin(w, h);
		draw2d_additive(1);
		effects_draw_crackle(left - 96 * pw, top - 192 * ph, pw, ph, 0, 1);
		draw2d_additive(0);
		draw2d_end();
	}
}

void render_game(int w, int h)
{
	glDisable(GL_BLEND);

	// the picture into its texture
	int tw, th;
	GLuint source, glow_source = 0;
	glActiveTexture(GL_TEXTURE0);
	int wide = playfield_only(w, h);   // the 192 playfield rows only
	if (!sys_playfield_on) decals_clear = 1;   // scorch and blood stay in their room
	if (layers_on())
	{
		sys_draw_graphics(pix_graphics, 320, SYS_RGBA);
		// background 0, a sprite 0.5, one just hit 1, one set into a wall
		// 0.31 (a sprite, but it casts no shadow)
		static const uint32_t mask_alpha[4] = { 0, 0x80000000u, 0xFF000000u, 0x50000000u };
		for (int i = 0; i < 64000; i++)
			pix_graphics[i] = (pix_graphics[i] & 0x00FFFFFF) | mask_alpha[sys_vram_mask[i] & 3];   // alpha: the sprites
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, tex_graphics);
		glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 320, 200, GL_RGBA, GL_UNSIGNED_BYTE, pix_graphics);
		// bloom comes from the game's own frame: blood and scorch on the floor don't glow
		glow_source = tex_graphics;
		if (wide)
		{
			glBindTexture(GL_TEXTURE_2D, tex_wide);
			glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 320, 192, GL_RGBA, GL_UNSIGNED_BYTE, pix_graphics);
			glow_source = tex_wide;
		}
		glow_ready = 0;
		if (settings.fx_roomglow && bloom_extract && bloom_blur)
		{
			make_bloom(glow_source, 320, wide ? 192 : 200);
			glow_ready = 1;
		}
		source = compose(wide);
		tw = 320; th = wide ? 192 : 200;
	}
	else if (sys_videomode == 0x13)
	{
		sys_draw_graphics(pix_graphics, 320, SYS_RGBA);
		if (sys_playfield_on)   // the sprite mask in the alpha, for bloom
			for (int i = 0; i < 64000; i++)
				pix_graphics[i] = (pix_graphics[i] & 0x00FFFFFF) | (sys_vram_mask[i] ? 0xFF000000u : 0);
		if (wide)
		{
			// the playfield alone; the status line is drawn after
			glBindTexture(GL_TEXTURE_2D, tex_wide);
			glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 320, 192, GL_RGBA, GL_UNSIGNED_BYTE, pix_graphics);
			source = tex_wide;
			tw = 320; th = 192;
		}
		else
		{
			glBindTexture(GL_TEXTURE_2D, tex_graphics);
			glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 320, 200, GL_RGBA, GL_UNSIGNED_BYTE, pix_graphics);
			source = tex_graphics;
			tw = 320; th = 200;
		}
	}
	else
	{
		sys_draw_text(pix_text, 640, SYS_RGBA);
		glBindTexture(GL_TEXTURE_2D, tex_text);
		glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 640, 400, GL_RGBA, GL_UNSIGNED_BYTE, pix_text);
		source = tex_text;
		tw = 640; th = 400;
	}

	float strength = bloom_strength();
	if (strength > 0 && bloom_extract && bloom_blur)
	{
		if (!(glow_source && glow_ready)) make_bloom(glow_source ? glow_source : source, tw, th);   // made already for Lava glow
	}
	else strength = 0;

	glViewport(0, 0, w, h);
	glClearColor(0, 0, 0, 1);
	glClear(GL_COLOR_BUFFER_BIT);

	int x, y, vw, vh;
	render_rect(w, h, &x, &y, &vw, &vh);
	int ph = wide ? vh * 192 / 200 : vh, py = y;   // where the picture itself goes
	float sx, sy;
	effects_shake(&sx, &sy);
	glViewport(x + (int)lrintf(sx * vw / 320), h - py - ph - (int)lrintf(sy * vh / 200), vw, ph);

	int filter = settings.screen_filter;
	if (filter < 0 || filter >= FILTER_COUNT) filter = FILTER_OFF;
	picture_program *p = &programs[filter];
	if (!p->tried) build(p, filter);
	if (!p->id)
	{
		// this filter's shader doesn't work on this device: plain picture
		p = &programs[FILTER_OFF];
		if (!p->tried) build(p, FILTER_OFF);
		if (!p->id) return;
	}
	glUseProgram(p->id);
	glUniform1i(p->texture, 0);
	glUniform2f(p->source_size, (GLfloat)tw, (GLfloat)th);
	glUniform4f(p->tex_rect, 0, 0, 1, 1);
	glUniform2f(p->output_size, (GLfloat)vw, (GLfloat)ph);
	if (p->prescale >= 0)
	{
		int nx = vw / tw, ny = ph / th;
		glUniform2f(p->prescale, (GLfloat)(nx > 1 ? nx : 1), (GLfloat)(ny > 1 ? ny : 1));
	}
	glUniform1i(p->bloom_a, 1);
	glUniform1i(p->bloom_b, 2);
	glUniform1f(p->bloom_strength, strength);
	const grade *g = current_grade();
	glUniform3f(p->lift, g->lift[0], g->lift[1], g->lift[2]);
	glUniform3f(p->gain, g->gain[0], g->gain[1], g->gain[2]);
	glUniform1f(p->contrast, g->contrast);
	glUniform1f(p->saturation, g->saturation);
	glUniform1f(p->brightness, settings.brightness / 100.0f);
	glUniform1f(p->sprite_mask, sys_videomode == 0x13 && sys_playfield_on ? 1.0f : 0.0f);
	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, bloom_level[0].tex);
	glActiveTexture(GL_TEXTURE2);
	glBindTexture(GL_TEXTURE_2D, bloom_level[1].tex);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, source);
	draw_quad();

	glViewport(0, 0, w, h);
	effects_draw(x, y, vw, vh, w, h);
	if (settings.fx_crackle && sys_videomode == 0x13 && sys_playfield_on)
	{
		float shx, shy;
		effects_shake(&shx, &shy);
		draw2d_begin(w, h);
		draw2d_additive(1);
		effects_draw_crackle(x + shx * vw / 320, y + shy * vh / 200, vw / 320.0f, vh / 200.0f, 1, !wide);
		draw2d_additive(0);
		draw2d_end();
	}
	if (wide && settings.hud == HUD_MINIMAL) hud_draw_minimal(x, y, vw, vh, w, h);
	else if (wide) draw_hud(w, h, x, vw);
}
