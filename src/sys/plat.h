// plat.h -- the few things the emulated PC needs from the system: time,
// threads, logging and an audio stream. plat_sdl.cpp has the SDL2 version
// for PC; the Android build has its own (android/app/src/main/cpp).

#ifndef CARNAGE_PLAT_H
#define CARNAGE_PLAT_H

#include <stdarg.h>
#include <stdint.h>

void plat_delay(unsigned ms);
uint64_t plat_ticks_us(void);           // microseconds from any fixed start
void plat_thread(void (*fn)(void), const char *name);
void plat_logv(const char *fmt, va_list ap);

// Stereo signed 16-bit output at freq Hz. fill() is called from the audio
// thread with the audio lock held and must write n frames (left, right).
int plat_audio_open(int freq, void (*fill)(short *out, int n));
void plat_audio_close(void);
void plat_audio_lock(void);
void plat_audio_unlock(void);
void plat_audio_pause(int paused);

#endif
