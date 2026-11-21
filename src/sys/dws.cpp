// dws.cpp -- the DiamondWare Sound ToolKit calls the game makes, on SDL2
// audio: four voices of 8 kHz signed 8-bit DWD samples mixed like the STK's
// software mixer, with the game's priorities and sound numbers.

#include "sys.h"
#include "CARNAGE.H"
#include "DWS.H"
#include <SDL.h>

#define NVOICES 4

struct voice
{
	int active;
	const unsigned char *data;
	u32 length, pos;
	u16 count, priority, soundnum;
	u32 started;
};

static voice voices[NVOICES];
static SDL_AudioDeviceID device;
static u16 nextsoundnum = 1;
static u32 playcounter;
static int inhook;

void sys_audio_lock(void) { if (device) SDL_LockAudioDevice(device); }
void sys_audio_unlock(void) { if (device) SDL_UnlockAudioDevice(device); }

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

static void SDLCALL mix(void *unused, Uint8 *stream, int len)
{
	Sint16 *out = (Sint16 *)stream;
	int n = len / 2;
	for (int i = 0; i < n; i++)
	{
		int sum = 0, ended = 0;
		for (int v = 0; v < NVOICES; v++)
		{
			voice *vc = &voices[v];
			if (!vc->active) continue;
			sum += (signed char)vc->data[vc->pos];  // DWD samples are signed 8-bit
			if (++vc->pos >= vc->length)
			{
				vc->pos = 0;
				if (vc->count == 0 || --vc->count != 0) continue;  // count 0 loops
				vc->active = 0;
				ended = 1;
			}
		}
		// the Sound Blaster's 8-bit DAC clips the mix
		if (sum > 127) sum = 127;
		if (sum < -128) sum = -128;
		out[i] = (Sint16)(sum * 256);
		if (ended) voice_ended();
	}
}

void sys_audio_open(void)
{
	SDL_AudioSpec want, have;
	if (device) return;
	SDL_zero(want);
	want.freq = 8000;
	want.format = AUDIO_S16SYS;
	want.channels = 1;
	want.samples = 256;
	want.callback = mix;
	device = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
	if (!device) { sys_log("audio: %s", SDL_GetError()); return; }
	SDL_PauseAudioDevice(device, 0);
}

void sys_audio_close(void)
{
	if (device) SDL_CloseAudioDevice(device);
	device = 0;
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

	sys_audio_lock();
	num = nextsoundnum++;
	if (nextsoundnum == 0) nextsoundnum = 1;
	dplay->soundnum = num;

	if (p && memcmp(p, "DiamondWare Digitized", 21) == 0)
	{
		u32 length = p[0x26] | (p[0x27] << 8) | ((u32)p[0x28] << 16) | ((u32)p[0x29] << 24);
		u32 offset = p[0x32] | (p[0x33] << 8) | ((u32)p[0x34] << 16) | ((u32)p[0x35] << 24);
		int slot = -1;
		for (int v = 0; v < NVOICES && slot < 0; v++) if (!voices[v].active) slot = v;
		if (slot < 0)  // all busy: take the oldest of the lowest priority, if not more important
			for (int v = 0; v < NVOICES; v++)
				if (voices[v].priority <= dplay->priority &&
					(slot < 0 || voices[v].priority < voices[slot].priority ||
					 (voices[v].priority == voices[slot].priority && voices[v].started < voices[slot].started)))
					slot = v;
		if (slot >= 0 && length > 0 && offset < 1024)
		{
			voice *vc = &voices[slot];
			vc->data = p + offset;
			vc->length = length;
			vc->pos = 0;
			vc->count = dplay->count;
			vc->priority = dplay->priority;
			vc->soundnum = num;
			vc->started = playcounter++;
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
	sys_audio_unlock();
	return 1;
}

}
