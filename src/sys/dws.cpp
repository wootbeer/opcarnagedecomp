// dws.cpp -- the DiamondWare Sound ToolKit calls the game makes, on the
// platform audio stream: 8 kHz signed 8-bit DWD samples mixed like the STK's
// software mixer, with the game's priorities and sound numbers.
//
// With the Sound settings at Default it sounds like the original: four
// voices, the game's channels each cut off their last sound, and the 8-bit
// mix clips. The settings add:
//   Music, Sound effects, Voices   a level for each (Voices: the announcer
//                  and the player's shouts)
//   More channels  8 voices; a new sound on channel 3 or 4 lets the last one
//                  ring out (looping sounds are still cut)
//   Stereo         each sound panned to where it happens on screen
//   Reverb         a small room reverb on the sound effects (not the music)
//   Bass boost     a low shelf on everything
//   Sound variety  each sound a touch different (like the 3D sound in the
//                  Orta port, kept simple): its pitch up to 2.5% either
//                  way, and by how far it is from the player a little
//                  quieter, duller and with more reverb
//   Heavy impacts  a kick under every shot and more body on the gun, a low
//                  boom under explosions and bombs, thuds on hits, and the
//                  music dips for a moment on big ones. Carnage: more of all

#include "sys.h"
#include "CARNAGE.H"
#include "DWS.H"
#include "plat.h"
#include "settings.h"
#include <math.h>

#define NVOICES 8
#define RATE 8000

extern dws_DPLAY dplay1a, dplay1b, dplay2, dplay3, dplay4;

struct voice
{
	int active;
	const unsigned char *data;
	u32 length, pos;
	u16 count, priority, soundnum;
	u32 started;
	int kind;           // KIND_*
	float left, right;  // pan gains
	float rate, frac;   // Sound variety: playback speed, and where between samples
	float gain, send;   //   level, and how much goes to the reverb
	float tone, lp;     //   a gentle low pass for far sounds (1: none), its state
	int fade;           // samples into the sound, for a 1 ms fade in (not on music)
};

// What a voice is playing: the Music, Sound effects and Voices levels, and
// the player's gun gets the most body from Heavy impacts
enum { KIND_FX, KIND_GUN, KIND_MUSIC, KIND_VOICE, KIND_EXPLOSION, KIND_COUNT };

static voice voices[NVOICES];
static int device;
static u16 nextsoundnum = 1;
static u32 playcounter;
static int inhook;

void sys_audio_lock(void) { if (device) plat_audio_lock(); }
void sys_audio_unlock(void) { if (device) plat_audio_unlock(); }

// The announcer's clips are copied from the voice store into a buffer before
// they're played; anything else loaded there makes it a sound effect again
static const void *voice_buffer;

void sys_sound_loaded(const void *p, int voice)
{
	if (voice) voice_buffer = p;
	else if (p == voice_buffer) voice_buffer = NULL;
}

// ---- where sounds come from (Stereo) ----------------------------------------

static int pending_x = -1;
static uint64_t pending_time;

// The next sound on channel 3 or 4 comes from x (game pixels), if it starts soon
void sys_sound_at(int x)
{
	pending_x = x;
	pending_time = plat_ticks_us();
}

void soundplay_at(int x, char channel, char page, u16 offset, i16 priority, i16 count)
{
	sys_sound_at(x);
	soundplay(channel, page, offset, priority, count);
}

// The far side gets quieter, the near side stays as loud as in mono, and
// nothing is ever in one ear only. x < 0: the middle.
static void pan_gains(int x, float *left, float *right)
{
	if (!settings.stereo || x < 0) { *left = *right = 1; return; }
	float p = x / 320.0f;
	if (p < 0) p = 0;
	if (p > 1) p = 1;
	p = 0.5f + (p - 0.5f) * 0.75f;
	*left = p > 0.5f ? 2 * (1 - p) : 1;
	*right = p < 0.5f ? 2 * p : 1;
}

// ---- Heavy impacts: booms, thuds and the music dip ---------------------------

struct boom
{
	int active;
	float phase, freq, drop;   // a sine falling in pitch
	float amp, decay;          // and in level
	float rumble, rumble_decay, lp;   // low passed noise under it
	float crack, crack_decay;  // a short bright click (hits)
	float left, right;
	int kind;                  // whose level it follows: KIND_EXPLOSION, KIND_GUN or KIND_FX
};

#define NBOOMS 12
static boom booms[NBOOMS];
static float duck = 1, duck_target = 1;
static int duck_hold;   // samples before the music starts coming back
static unsigned noise_seed = 12345;
static uint64_t last_hit, last_fire;

static float noise(void)
{
	noise_seed = noise_seed * 1103515245u + 12345u;
	return (int)(noise_seed >> 9 & 0xFFFF) / 32768.0f - 1;
}

static void start_boom(int kind, int x, float freq, float to, float seconds, float amp, float rumble, float crack)
{
	boom *b = NULL;
	for (int i = 0; i < NBOOMS && !b; i++) if (!booms[i].active) b = &booms[i];
	if (!b)   // all busy: replace the quietest
	{
		b = &booms[0];
		for (int i = 1; i < NBOOMS; i++) if (booms[i].amp < b->amp) b = &booms[i];
	}
	b->active = 1;
	b->phase = 0;
	b->freq = freq;
	b->drop = powf(to / freq, 1.0f / (seconds * RATE));
	b->amp = amp;
	b->decay = powf(0.001f, 1.0f / (seconds * RATE));   // -60 dB over its length
	b->rumble = rumble;
	b->rumble_decay = powf(0.001f, 1.0f / (seconds * 0.8f * RATE));
	b->lp = 0;
	b->crack = crack;
	b->crack_decay = powf(0.001f, 1.0f / (0.03f * RATE));
	pan_gains(x, &b->left, &b->right);
	b->kind = kind;
}

static void dip_music(float to)
{
	if (to < duck_target) duck_target = to;
}

// From the game's effects events (sys_event), on the game thread
void sound_event(int type, int x, int value)
{
	if (type != SYS_EV_FIRE && type != SYS_EV_HURT && type != SYS_EV_DEATH && type != SYS_EV_ROOM && type != SYS_EV_NUKE && type != SYS_EV_WALLHIT)
		sys_sound_at(x);
	if (!settings.impacts || !device) return;
	// Carnage: louder and longer
	float a = settings.impacts == IMPACTS_CARNAGE ? 1.45f : 1, t = settings.impacts == IMPACTS_CARNAGE ? 1.3f : 1;
	uint64_t now = plat_ticks_us();
	sys_audio_lock();
	switch (type)
	{
	case SYS_EV_EXPLODE:
	{
		if (value & 512) break;   // a scatter bomb's bomb: the game plays its own sound
		float s = (value & 255) / 32.0f;   // 10, 16 or 32 pixels
		start_boom(KIND_EXPLOSION, x, 80, 30, (0.4f + 0.5f * s) * t, (0.4f + 0.6f * s) * a, (0.3f + 0.45f * s) * a, 0.1f * s * a);
		if ((value & 255) >= 32) dip_music(0.5f);
		break;
	}
	case SYS_EV_BOMB:
		start_boom(KIND_EXPLOSION, x, 65, 22, 1.2f * t, 0.88f * a, 0.7f * a, 0.13f);
		dip_music(0.3f);
		break;
	case SYS_EV_NUKE:
		// deep and long, from everywhere: a sub drop and a rolling rumble
		start_boom(KIND_EXPLOSION, -1, 52, 18, 2.4f * t, 1.0f * a, 0.9f * a, 0.25f);
		start_boom(KIND_EXPLOSION, -1, 36, 20, 3.2f * t, 0.6f * a, 0.7f * a, 0);
		dip_music(0.12f);
		duck_hold = RATE * 3 / 2;
		break;
	case SYS_EV_DEATH:
		start_boom(KIND_FX, x, 70, 25, 1.0f * t, 0.9f * a, 0.6f * a, 0.1f);
		dip_music(0.35f);
		break;
	case SYS_EV_BLOOD:
		start_boom(KIND_FX, x, 110, 45, 0.3f * t, 0.4f * a, 0.2f * a, 0.05f);
		break;
	case SYS_EV_HURT:
		start_boom(KIND_FX, x, 120, 55, 0.22f * t, 0.5f * a, 0.15f * a, 0.25f);
		break;
	case SYS_EV_HIT:
		if (now - last_hit > 35000)   // a stream of hits: one thud each 35 ms
		{
			last_hit = now;
			if ((value & 255) == 25)   // flesh: a duller, deeper thud
				start_boom(KIND_FX, x, 120, 50, 0.12f * t, 0.34f * a, 0.12f * a, 0.08f);
			else                       // metal: a sharper clank
				start_boom(KIND_FX, x, 170, 70, 0.08f * t, 0.24f * a, 0.05f * a, 0.32f);
		}
		break;
	case SYS_EV_KILL:
		if ((value & 255) == 25) start_boom(KIND_FX, x, 95, 38, 0.4f * t, 0.6f * a, 0.4f * a, 0.1f);
		else start_boom(KIND_EXPLOSION, x, 75, 30, 0.5f * t, 0.6f * a, 0.45f * a, 0.3f);
		break;
	case SYS_EV_FIRE:
		if (now - last_fire > 45000)   // a kick under every shot
		{
			last_fire = now;
			start_boom(KIND_GUN, x, 130, 45, 0.12f * t, 0.38f * a, 0.1f * a, 0.06f);
		}
		break;
	}
	sys_audio_unlock();
}

// ---- Reverb: Freeverb's design, sized for 8 kHz ------------------------------

struct comb { float buf[260]; int size, pos; float store; };
struct allpass { float buf[110]; int size, pos; };

static comb combs[2][4];
static allpass allpasses[2][2];

static void reverb_setup(void)
{
	static const int comb_sizes[4] = { 202, 216, 232, 246 }, ap_sizes[2] = { 101, 80 };
	for (int c = 0; c < 2; c++)
	{
		for (int i = 0; i < 4; i++)
		{
			memset(&combs[c][i], 0, sizeof combs[c][i]);
			combs[c][i].size = comb_sizes[i] + c * 5;   // the right side a little longer: width
		}
		for (int i = 0; i < 2; i++)
		{
			memset(&allpasses[c][i], 0, sizeof allpasses[c][i]);
			allpasses[c][i].size = ap_sizes[i] + c * 5;
		}
	}
}

static float reverb_side(int c, float in, float feedback, float damp)
{
	float out = 0;
	for (int i = 0; i < 4; i++)
	{
		comb *k = &combs[c][i];
		float y = k->buf[k->pos];
		k->store = y * (1 - damp) + k->store * damp;
		k->buf[k->pos] = in + k->store * feedback;
		if (++k->pos >= k->size) k->pos = 0;
		out += y;
	}
	for (int i = 0; i < 2; i++)
	{
		allpass *a = &allpasses[c][i];
		float b = a->buf[a->pos];
		a->buf[a->pos] = out + b * 0.5f;
		if (++a->pos >= a->size) a->pos = 0;
		out = b - out;
	}
	return out;
}

// ---- Bass boost: a low shelf, +9 dB below about 150 Hz -----------------------

static float sb0, sb1, sb2, sa1, sa2;
static float sx1[2], sx2[2], sy1[2], sy2[2], dc[2];

static void shelf_setup(float freq, float db)
{
	float A = powf(10, db / 40), w = 2 * 3.14159265f * freq / RATE;
	float cw = cosf(w), sw = sinf(w), alpha = sw / 2 * sqrtf(2);   // slope 1
	float sa = 2 * sqrtf(A) * alpha;
	float a0 = (A + 1) + (A - 1) * cw + sa;
	sb0 = A * ((A + 1) - (A - 1) * cw + sa) / a0;
	sb1 = 2 * A * ((A - 1) - (A + 1) * cw) / a0;
	sb2 = A * ((A + 1) - (A - 1) * cw - sa) / a0;
	sa1 = -2 * ((A - 1) + (A + 1) * cw) / a0;
	sa2 = ((A + 1) + (A - 1) * cw - sa) / a0;
	for (int c = 0; c < 2; c++) sx1[c] = sx2[c] = sy1[c] = sy2[c] = dc[c] = 0;
}

static float shelf_run(int c, float x)
{
	float y = sb0 * x + sb1 * sx1[c] + sb2 * sx2[c] - sa1 * sy1[c] - sa2 * sy2[c];
	sx2[c] = sx1[c]; sx1[c] = x;
	sy2[c] = sy1[c]; sy1[c] = y;
	dc[c] += (y - dc[c]) * 0.016f;   // and a gentle high pass at about 20 Hz
	return y - dc[c];
}

// Loud mixes bend instead of clipping hard
static float limit(float x)
{
	float a = fabsf(x);
	if (a <= 0.6f) return x;
	float y = 0.6f + 0.4f * tanhf((a - 0.6f) / 0.4f);
	return x < 0 ? -y : y;
}

// ---- the mixer ------------------------------------------------------------------

// A voice just finished. On the DOS original the 291 Hz timer interrupt
// notices within 3 ms and queues the next music chunk; doing it here, at the
// exact sample, keeps the streamed music seamless.
static void voice_ended(void)
{
	if (inhook) return;
	inhook = 1;
	musicupdate();
	inhook = 0;
}

// The next sample of a voice, -128..127; returns 1 if the voice ended
static int step(voice *vc, int *sample)
{
	*sample = (signed char)vc->data[vc->pos];  // DWD samples are signed 8-bit
	if (++vc->pos >= vc->length)
	{
		vc->pos = 0;
		if (vc->count == 0 || --vc->count != 0) return 0;  // count 0 loops
		vc->active = 0;
		return 1;
	}
	return 0;
}

// Sound variety: the next sample at the voice's own speed, between samples
// linearly; returns 1 if the voice ended
static int step_var(voice *vc, float *sample)
{
	int a = (signed char)vc->data[vc->pos];
	u32 next = vc->pos + 1 < vc->length ? vc->pos + 1 : vc->pos;
	int b = (signed char)vc->data[next];
	*sample = a + (b - a) * vc->frac;
	vc->frac += vc->rate;
	while (vc->frac >= 1)
	{
		vc->frac -= 1;
		if (++vc->pos >= vc->length)
		{
			vc->pos = 0;
			if (vc->count == 0 || --vc->count != 0) continue;  // count 0 loops
			vc->active = 0;
			return 1;
		}
	}
	return 0;
}

// The Music, Sound effects, Gunfire, Explosions and Voices levels, percent
static int kind_volume(int kind)
{
	switch (kind)
	{
	case KIND_MUSIC: return settings.music_volume;
	case KIND_VOICE: return settings.voice_volume;
	case KIND_GUN: return settings.gun_volume;
	case KIND_EXPLOSION: return settings.explosion_volume;
	default: return settings.fx_volume;
	}
}

// Default: as the original, the 8-bit sum clipped like the Sound Blaster's DAC
static void mix_default(short *out, int n, int volume)
{
	int level[KIND_COUNT];
	for (int k = 0; k < KIND_COUNT; k++) level[k] = kind_volume(k);
	for (int i = 0; i < n; i++)
	{
		int sum = 0, ended = 0;
		for (int v = 0; v < NVOICES; v++)
		{
			if (!voices[v].active) continue;
			int s, l = level[voices[v].kind];
			ended |= step(&voices[v], &s);
			sum += l == 100 ? s : s * l / 100;
		}
		if (sum > 127) sum = 127;
		if (sum < -128) sum = -128;
		out[i * 2] = out[i * 2 + 1] = (short)(sum * volume);
		if (ended) voice_ended();
	}
}

static int last_reverb = -1, last_bass = -1;

static void mix_enhanced(short *out, int n, int volume)
{
	static const float feedback[REVERB_COUNT] = { 0, 0.69f, 0.76f, 0.81f };
	static const float wet[REVERB_COUNT] = { 0, 0.29f, 0.38f, 0.47f };
	int rv = settings.reverb;
	if (rv < 0 || rv >= REVERB_COUNT) rv = 0;
	if (rv != last_reverb) { reverb_setup(); last_reverb = rv; }
	if (settings.bass != last_bass) { shelf_setup(150, 9); last_bass = settings.bass; }
	float gain = volume / 256.0f;
	float level[KIND_COUNT];
	for (int k = 0; k < KIND_COUNT; k++) level[k] = kind_volume(k) / 100.0f;
	// Heavy impacts: the low end of the gun and the other effects, added again
	float gun_body = settings.impacts == IMPACTS_CARNAGE ? 1.8f : settings.impacts ? 1.1f : 0;
	float fx_body = settings.impacts == IMPACTS_CARNAGE ? 0.9f : settings.impacts ? 0.5f : 0;
	static float body_lp[2][2][2];   // [gun, others][left, right][two poles]
	// with the impacts' extra low end, a little lower before the limiter so
	// the hits keep their punch instead of being squashed
	float trim = gain * (settings.impacts == IMPACTS_CARNAGE ? 0.72f : settings.impacts ? 0.82f : 1);

	for (int i = 0; i < n; i++)
	{
		float l = 0, r = 0, gl = 0, gr = 0, music = 0, send = 0;
		int ended = 0;
		for (int v = 0; v < NVOICES; v++)
		{
			voice *vc = &voices[v];
			if (!vc->active) continue;
			float f;
			if (vc->rate != 1)
			{
				ended |= step_var(vc, &f);
				f /= 128.0f;
			}
			else
			{
				int s;
				ended |= step(vc, &s);
				f = s / 128.0f;
			}
			if (vc->tone < 1) { vc->lp += (f - vc->lp) * vc->tone; f = vc->lp; }
			if (vc->fade < 8) f *= ++vc->fade / 8.0f;   // no click as it starts
			f *= level[vc->kind] * vc->gain;
			if (vc->kind != KIND_MUSIC) send += f * (vc->left + vc->right) * 0.5f * vc->send;
			if (vc->kind == KIND_MUSIC) music += f;
			else if (vc->kind == KIND_GUN) { gl += f * vc->left; gr += f * vc->right; }
			else { l += f * vc->left; r += f * vc->right; }
		}
		if (gun_body > 0)
		{
			// about 200 Hz, two poles
			float in[2][2] = { { gl, gr }, { l, r } }, body[2] = { 0, 0 };
			for (int b = 0; b < 2; b++)
				for (int c = 0; c < 2; c++)
				{
					float *p = body_lp[b][c];
					p[0] += (in[b][c] - p[0]) * 0.145f;
					p[1] += (p[0] - p[1]) * 0.145f;
					body[c] += p[1] * (b == 0 ? gun_body : fx_body);
				}
			l += body[0];
			r += body[1];
		}
		l += gl;
		r += gr;

		float bl = 0, br = 0;
		for (int k = 0; k < NBOOMS; k++)
		{
			boom *b = &booms[k];
			if (!b->active) continue;
			b->phase += b->freq / RATE;
			if (b->phase >= 1) b->phase -= 1;
			b->freq *= b->drop;
			b->lp += (noise() - b->lp) * 0.08f;   // about 110 Hz
			float s = sinf(b->phase * 6.2831853f) * b->amp + b->lp * b->rumble * 2.5f + noise() * b->crack;
			b->amp *= b->decay;
			b->rumble *= b->rumble_decay;
			b->crack *= b->crack_decay;
			if (b->amp < 0.001f && b->rumble < 0.001f) b->active = 0;
			bl += s * b->left * level[b->kind];
			br += s * b->right * level[b->kind];
		}
		duck += (duck_target - duck) * (duck_target < duck ? 0.01f : 0.0004f);   // quick down, slow back
		if (duck_hold > 0) duck_hold--;
		else duck_target += (1 - duck_target) * 0.0006f;

		music *= duck;
		float left = l + bl + music, right = r + br + music;
		if (settings.bass)
		{
			left = shelf_run(0, left) * 0.65f;   // room for the boost
			right = shelf_run(1, right) * 0.65f;
		}
		if (rv)
		{
			// the reverb gets no lows or sub: a 12 dB/octave high pass at about
			// 300 Hz on what goes in, so booms stay tight and the tail stays clean.
			// Added after the bass boost, so that doesn't fill the tail up either.
			static float hx[2], hy[2];
			float in = (send + (bl + br) * 0.25f) * 0.12f;
			for (int k = 0; k < 2; k++)
			{
				float y = 0.81f * (hy[k] + in - hx[k]);
				hx[k] = in;
				hy[k] = y;
				in = y;
			}
			left += reverb_side(0, in, feedback[rv], 0.3f) * wet[rv];
			right += reverb_side(1, in, feedback[rv], 0.3f) * wet[rv];
		}
		out[i * 2] = (short)(limit(left * trim) * 32767);
		out[i * 2 + 1] = (short)(limit(right * trim) * 32767);
		if (ended) voice_ended();
	}
}

static void mix(short *out, int n)
{
	int volume = settings.volume * 256 / 100;   // the Volume setting
	if (settings.stereo || settings.reverb || settings.bass || settings.impacts || settings.variety) mix_enhanced(out, n, volume);
	else mix_default(out, n, volume);
}

void sys_audio_open(void)
{
	if (!device) device = plat_audio_open(RATE, mix);
}

void sys_audio_close(void)
{
	if (device) plat_audio_close();
	device = 0;
}

// Channel 3 or 4 is replacing its sound (SOUND.CPP's soundplay): cut it off
// as in the original, or with More voices let it ring out unless it loops
void sys_sound_replaced(u16 soundnum)
{
	if (settings.more_voices)
	{
		int loops = 0;
		sys_audio_lock();
		for (int v = 0; v < NVOICES; v++)
			if (voices[v].active && voices[v].soundnum == soundnum && voices[v].count == 0) loops = 1;
		sys_audio_unlock();
		if (!loops) return;
	}
	dws_DDiscard(soundnum);
}

extern "C" {

i16 dws_DetectHardWare(dws_DETECTOVERRIDES far *dov, dws_DETECTRESULTS far *dres)
{
	memset(dres, 0, sizeof *dres);
	dres->baseport = 0x220;
	dres->capability = 3;     // FM music and digitised sound
	dres->dignbits = 8;
	dres->dignchan = 1;
	dres->digdma = 1;
	dres->digirq = 7;
	dres->mixtyp = 2;         // hardware mixer
	return 1;
}

i16 dws_Init(dws_DETECTRESULTS far *dres, dws_IDEAL far *ideal)
{
	sys_audio_open();
	return device != 0;
}

i16 dws_Kill(void)
{
	sys_audio_close();
	return 1;
}

i16 dws_ErrNo(void) { return 0; }
i16 dws_XMaster(u16 volume) { return 1; }
i16 dws_DSetRate(u16 frequency) { return 1; }
void dws_Update(void) {}

// Play the DWD file image at dplay->snd: header, then 8-bit signed PCM
i16 dws_DPlay(dws_DPLAY far *dplay)
{
	const unsigned char *p = (const unsigned char *)dplay->snd;
	u16 num;

	// where it comes from: the player's gun, the place the game named, or the middle
	int x = -1;
	int fx = dplay == &dplay3 || dplay == &dplay4;
	if (dplay == &dplay2) x = sd[0][9] + (sd[0][2] >> 1);
	else if (fx && pending_x >= 0 && plat_ticks_us() - pending_time < 30000) x = pending_x;
	if (fx) pending_x = -1;

	sys_audio_lock();
	num = nextsoundnum++;
	if (nextsoundnum == 0) nextsoundnum = 1;
	dplay->soundnum = num;

	if (p && memcmp(p, "DiamondWare Digitized", 21) == 0)
	{
		u32 length = p[0x26] | (p[0x27] << 8) | ((u32)p[0x28] << 16) | ((u32)p[0x29] << 24);
		u32 offset = p[0x32] | (p[0x33] << 8) | ((u32)p[0x34] << 16) | ((u32)p[0x35] << 24);
		int nvoices = settings.more_voices ? NVOICES : 4;   // four like the STK
		int slot = -1;
		for (int v = 0; v < nvoices && slot < 0; v++) if (!voices[v].active) slot = v;
		if (slot < 0)  // all busy: take the oldest of the lowest priority, if not more important
			for (int v = 0; v < nvoices; v++)
				if (voices[v].priority <= dplay->priority &&
					(slot < 0 || voices[v].priority < voices[slot].priority ||
					 (voices[v].priority == voices[slot].priority && voices[v].started < voices[slot].started)))
					slot = v;
		if (slot >= 0 && length > 0 && offset < 1024)
		{
			voice *vc = &voices[slot];
			vc->data = p + offset;
			vc->length = length;
			// every DWD here starts with 10 bytes of 0x69 (header filler, not
			// sound): a loud 1 ms click at the start of every sound. Skip it
			u32 pad = 0;
			while (pad < 16 && pad < length && vc->data[pad] == 0x69) pad++;
			if (pad >= 8 && pad < length) { vc->data += pad; vc->length -= pad; }
			vc->pos = 0;
			vc->count = dplay->count;
			vc->priority = dplay->priority;
			vc->soundnum = num;
			vc->started = playcounter++;
			if (dplay == &dplay1a || dplay == &dplay1b) vc->kind = KIND_MUSIC;
			else if ((voice_buffer && dplay->snd == voice_buffer) || dplay->snd == soundbuffer + sound_ouhoffset
				|| dplay->snd == soundbuffer + sound_yehaoffset) vc->kind = KIND_VOICE;
			else if (dplay == &dplay2) vc->kind = KIND_GUN;
			else if (dplay->snd == soundbuffer + sound_explo1offset || dplay->snd == soundbuffer + sound_explo2offset
				|| dplay->snd == soundbuffer + sound_splitteroffset) vc->kind = KIND_EXPLOSION;
			else vc->kind = KIND_FX;
			pan_gains(vc->kind == KIND_MUSIC ? -1 : x, &vc->left, &vc->right);
			vc->rate = 1; vc->frac = 0; vc->gain = 1; vc->send = 1; vc->tone = 1; vc->lp = 0;
			vc->fade = vc->kind == KIND_MUSIC ? 8 : 0;   // music chunks follow on seamlessly
			if (settings.variety && vc->kind != KIND_MUSIC && vc->kind != KIND_VOICE)
			{
				// a touch higher or lower each time, so a sound heard again and
				// again isn't quite the same
				noise_seed = noise_seed * 1103515245u + 12345u;
				vc->rate = 1 + ((int)(noise_seed >> 16 & 1023) - 512) / 512.0f * 0.025f;
				// further from the player: a little quieter, duller, more room
				if (x >= 0)
				{
					float d = (float)(x - (sd[0][9] + (sd[0][2] >> 1)));
					d = (d < 0 ? -d : d) / 240;
					if (d > 1) d = 1;
					vc->gain *= 1 - 0.12f * d;
					vc->send = 1 + 0.7f * d;
					vc->tone = 1 - 0.45f * d * d;
				}
			}
			vc->active = 1;
		}
	}
	sys_audio_unlock();
	return 1;
}

i16 dws_DDiscard(u16 soundnum)
{
	sys_audio_lock();
	for (int v = 0; v < NVOICES; v++)
		if (voices[v].active && voices[v].soundnum == soundnum) voices[v].active = 0;
	sys_audio_unlock();
	return 1;
}

// result: 1 while the sound is playing, 0 when it's done
i16 dws_DSoundStatus(u16 soundnum, u16 far *result)
{
	u16 r = 0;
	sys_audio_lock();
	for (int v = 0; v < NVOICES; v++)
		if (voices[v].active && voices[v].soundnum == soundnum) r = 1;
	sys_audio_unlock();
	*result = r;
	return 1;
}

i16 dws_DClear(void)
{
	sys_audio_lock();
	for (int v = 0; v < NVOICES; v++) voices[v].active = 0;
	for (int b = 0; b < NBOOMS; b++) booms[b].active = 0;
	sys_audio_unlock();
	return 1;
}

}
