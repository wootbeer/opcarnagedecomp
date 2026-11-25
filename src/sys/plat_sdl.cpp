// plat_sdl.cpp -- plat.h on SDL2 (PC builds).

#include "plat.h"
#include <SDL.h>

void plat_delay(unsigned ms)
{
	SDL_Delay(ms);
}

uint64_t plat_ticks_us(void)
{
	static Uint64 freq = SDL_GetPerformanceFrequency();
	Uint64 t = SDL_GetPerformanceCounter();
	return (uint64_t)(t / freq * 1000000 + t % freq * 1000000 / freq);
}

static int SDLCALL thread_start(void *fn)
{
	((void (*)(void))fn)();
	return 0;
}

void plat_thread(void (*fn)(void), const char *name)
{
	SDL_Thread *t = SDL_CreateThread(thread_start, name, (void *)fn);
	if (t) SDL_DetachThread(t);
}

void plat_logv(const char *fmt, va_list ap)
{
	SDL_LogMessageV(SDL_LOG_CATEGORY_APPLICATION, SDL_LOG_PRIORITY_INFO, fmt, ap);
}

// ---- audio ---------------------------------------------------------------

static SDL_AudioDeviceID device;
static void (*audio_fill)(short *out, int n);

static void SDLCALL audio_callback(void *unused, Uint8 *stream, int len)
{
	audio_fill((short *)stream, len / 2);
}

int plat_audio_open(int freq, void (*fill)(short *out, int n))
{
	SDL_AudioSpec want, have;
	if (device) return 1;
	audio_fill = fill;
	SDL_zero(want);
	want.freq = freq;
	want.format = AUDIO_S16SYS;
	want.channels = 1;
	want.samples = 256;
	want.callback = audio_callback;
	device = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
	if (!device)
	{
		SDL_Log("audio: %s", SDL_GetError());
		return 0;
	}
	SDL_PauseAudioDevice(device, 0);
	return 1;
}

void plat_audio_close(void)
{
	if (device) SDL_CloseAudioDevice(device);
	device = 0;
}

void plat_audio_lock(void)
{
	if (device) SDL_LockAudioDevice(device);
}

void plat_audio_unlock(void)
{
	if (device) SDL_UnlockAudioDevice(device);
}

void plat_audio_pause(int paused)
{
	if (device) SDL_PauseAudioDevice(device, paused);
}
