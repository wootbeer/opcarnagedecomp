// plat_android.cpp -- plat.h on Android: pthreads, the monotonic clock,
// logcat and the log file (for Share log), a crash report, and an OpenSL ES
// buffer queue for the sound.

#include "plat.h"
#include <android/log.h>
#include <pthread.h>
#include <time.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <signal.h>
#include <fcntl.h>
#include <dlfcn.h>
#include <unwind.h>

extern char sys_datadir[1024];
#include <SLES/OpenSLES.h>
#include <SLES/OpenSLES_Android.h>

void plat_delay(unsigned ms)
{
	usleep(ms * 1000);
}

uint64_t plat_ticks_us(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (uint64_t)ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
}

static void *thread_start(void *fn)
{
	((void (*)(void))fn)();
	return 0;
}

void plat_thread(void (*fn)(void), const char *name)
{
	pthread_t t;
	pthread_attr_t attr;
	pthread_attr_init(&attr);
	pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
	pthread_attr_setstacksize(&attr, 8 * 1024 * 1024);  // like a desktop main thread
	pthread_create(&t, &attr, thread_start, (void *)fn);
	pthread_attr_destroy(&attr);
}

// ---- the log: logcat, and log.txt in the app's files for Share log --------------

static pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;
static FILE *logfile;
static uint64_t log_start;

void plat_logv(const char *fmt, va_list ap)
{
	va_list copy;
	va_copy(copy, ap);
	__android_log_vprint(ANDROID_LOG_INFO, "Carnage", fmt, ap);
	pthread_mutex_lock(&log_mutex);
	if (!logfile && sys_datadir[0])
	{
		char path[1100];
		snprintf(path, sizeof path, "%s/log.txt", sys_datadir);
		logfile = fopen(path, "a");
		log_start = plat_ticks_us();
	}
	if (logfile)
	{
		uint64_t t = (plat_ticks_us() - log_start) / 1000;
		fprintf(logfile, "[%4u.%03u] ", (unsigned)(t / 1000), (unsigned)(t % 1000));
		vfprintf(logfile, fmt, copy);
		fputc('\n', logfile);
		fflush(logfile);
	}
	pthread_mutex_unlock(&log_mutex);
	va_end(copy);
}

// ---- a crash: the signal, where, and the call stack into crash_log.txt ----------

static char crash_path[1100];
static struct sigaction old_actions[NSIG];

struct backtrace_state { void **at, **end; };

static _Unwind_Reason_Code unwind_one(struct _Unwind_Context *context, void *arg)
{
	backtrace_state *s = (backtrace_state *)arg;
	uintptr_t pc = _Unwind_GetIP(context);
	if (pc)
	{
		if (s->at == s->end) return _URC_END_OF_STACK;
		*s->at++ = (void *)pc;
	}
	return _URC_NO_REASON;
}

static void crash_handler(int sig, siginfo_t *info, void *ucontext)
{
	int fd = open(crash_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (fd >= 0)
	{
		char line[512];
		int n = snprintf(line, sizeof line, "Signal %d (code %d) at address %p, %.3f s after start\n",
			sig, info ? info->si_code : 0, info ? info->si_addr : NULL, (plat_ticks_us() - log_start) / 1e6);
		write(fd, line, n);
		void *frames[48];
		backtrace_state s = { frames, frames + 48 };
		_Unwind_Backtrace(unwind_one, &s);
		for (void **f = frames; f < s.at; f++)
		{
			Dl_info dl;
			if (dladdr(*f, &dl) && dl.dli_fname)
			{
				const char *lib = strrchr(dl.dli_fname, '/');
				n = snprintf(line, sizeof line, "  #%02d %s+0x%lx %s\n", (int)(f - frames), lib ? lib + 1 : dl.dli_fname,
					(unsigned long)((char *)*f - (char *)dl.dli_fbase), dl.dli_sname ? dl.dli_sname : "");
			}
			else n = snprintf(line, sizeof line, "  #%02d %p\n", (int)(f - frames), *f);
			write(fd, line, n);
		}
		close(fd);
	}
	// then as before: Android's own crash report, and the app closes
	sigaction(sig, &old_actions[sig], NULL);
	raise(sig);
}

void plat_crash_reports(void)
{
	snprintf(crash_path, sizeof crash_path, "%s/crash_log.txt", sys_datadir);
	static const int sigs[] = { SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT };
	for (int sig : sigs)
	{
		struct sigaction sa;
		memset(&sa, 0, sizeof sa);
		sa.sa_sigaction = crash_handler;
		sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
		sigemptyset(&sa.sa_mask);
		sigaction(sig, &sa, &old_actions[sig]);
	}
}

// The phone's own audio buffer size and rate (AudioManager), from the Java side
static int native_frames, native_rate;

void plat_audio_info(int rate, int frames)
{
	native_rate = rate;
	native_frames = frames;
}

// ---- audio: OpenSL ES ----------------------------------------------------

#define NBUFFERS 3
#define MAXSAMPLES 2048
static int BUFSAMPLES = 256;   // per buffer: at least the phone's own buffer, or some phones crackle

static pthread_mutex_t audio_mutex;
static void (*audio_fill)(short *out, int n);
static short buffers[NBUFFERS][MAXSAMPLES * 2];   // stereo
static int nextbuffer;

static SLObjectItf engine_obj, mix_obj, player_obj;
static SLEngineItf engine;
static SLPlayItf play;
static SLAndroidSimpleBufferQueueItf queue;

static void queue_buffer(void)
{
	short *b = buffers[nextbuffer];
	nextbuffer = (nextbuffer + 1) % NBUFFERS;
	pthread_mutex_lock(&audio_mutex);
	audio_fill(b, BUFSAMPLES);
	pthread_mutex_unlock(&audio_mutex);
	(*queue)->Enqueue(queue, b, BUFSAMPLES * 2 * sizeof(short));
}

static void buffer_done(SLAndroidSimpleBufferQueueItf q, void *context)
{
	queue_buffer();
}

int plat_audio_open(int freq, void (*fill)(short *out, int n))
{
	if (player_obj) return 1;
	pthread_mutexattr_t ma;
	pthread_mutexattr_init(&ma);
	pthread_mutexattr_settype(&ma, PTHREAD_MUTEX_RECURSIVE);  // the mixer calls back into the game
	pthread_mutex_init(&audio_mutex, &ma);
	pthread_mutexattr_destroy(&ma);
	audio_fill = fill;
	if (native_frames > 0 && native_rate > 0)
	{
		int n = (int)((long long)native_frames * freq / native_rate);
		n = (n + 63) / 64 * 64;
		BUFSAMPLES = n < 256 ? 256 : n > MAXSAMPLES ? MAXSAMPLES : n;
	}
	{
		extern void sys_log(const char *fmt, ...);
		sys_log("audio: %d Hz, %d samples a buffer (the phone: %d at %d Hz)", freq, BUFSAMPLES, native_frames, native_rate);
	}

	if (slCreateEngine(&engine_obj, 0, NULL, 0, NULL, NULL) != SL_RESULT_SUCCESS) goto fail;
	(*engine_obj)->Realize(engine_obj, SL_BOOLEAN_FALSE);
	(*engine_obj)->GetInterface(engine_obj, SL_IID_ENGINE, &engine);
	if ((*engine)->CreateOutputMix(engine, &mix_obj, 0, NULL, NULL) != SL_RESULT_SUCCESS) goto fail;
	(*mix_obj)->Realize(mix_obj, SL_BOOLEAN_FALSE);

	{
		SLDataLocator_AndroidSimpleBufferQueue loc = { SL_DATALOCATOR_ANDROIDSIMPLEBUFFERQUEUE, NBUFFERS };
		SLDataFormat_PCM pcm = { SL_DATAFORMAT_PCM, 2, (SLuint32)freq * 1000, SL_PCMSAMPLEFORMAT_FIXED_16,
			SL_PCMSAMPLEFORMAT_FIXED_16, SL_SPEAKER_FRONT_LEFT | SL_SPEAKER_FRONT_RIGHT, SL_BYTEORDER_LITTLEENDIAN };
		SLDataSource src = { &loc, &pcm };
		SLDataLocator_OutputMix outloc = { SL_DATALOCATOR_OUTPUTMIX, mix_obj };
		SLDataSink sink = { &outloc, NULL };
		const SLInterfaceID ids[1] = { SL_IID_ANDROIDSIMPLEBUFFERQUEUE };
		const SLboolean req[1] = { SL_BOOLEAN_TRUE };
		if ((*engine)->CreateAudioPlayer(engine, &player_obj, &src, &sink, 1, ids, req) != SL_RESULT_SUCCESS) goto fail;
	}
	(*player_obj)->Realize(player_obj, SL_BOOLEAN_FALSE);
	(*player_obj)->GetInterface(player_obj, SL_IID_PLAY, &play);
	(*player_obj)->GetInterface(player_obj, SL_IID_ANDROIDSIMPLEBUFFERQUEUE, &queue);
	(*queue)->RegisterCallback(queue, buffer_done, NULL);
	for (int i = 0; i < NBUFFERS; i++) queue_buffer();
	(*play)->SetPlayState(play, SL_PLAYSTATE_PLAYING);
	return 1;

fail:
	{
		extern void sys_log(const char *fmt, ...);
		sys_log("audio: OpenSL ES setup failed");
	}
	plat_audio_close();
	return 0;
}

void plat_audio_close(void)
{
	if (player_obj) (*player_obj)->Destroy(player_obj);
	if (mix_obj) (*mix_obj)->Destroy(mix_obj);
	if (engine_obj) (*engine_obj)->Destroy(engine_obj);
	player_obj = mix_obj = engine_obj = NULL;
	play = NULL;
	queue = NULL;
}

void plat_audio_lock(void)
{
	pthread_mutex_lock(&audio_mutex);
}

void plat_audio_unlock(void)
{
	pthread_mutex_unlock(&audio_mutex);
}

void plat_audio_pause(int paused)
{
	if (play) (*play)->SetPlayState(play, paused ? SL_PLAYSTATE_PAUSED : SL_PLAYSTATE_PLAYING);
}
