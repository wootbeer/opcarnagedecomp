// plat_android.cpp -- plat.h on Android: pthreads, the monotonic clock,
// logcat and an OpenSL ES buffer queue for the sound.

#include "plat.h"
#include "plat_android.h"
#include <android/log.h>
#include <pthread.h>
#include <time.h>
#include <unistd.h>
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

void plat_logv(const char *fmt, va_list ap)
{
	__android_log_vprint(ANDROID_LOG_INFO, "Carnage", fmt, ap);
}

// ---- audio: OpenSL ES ----------------------------------------------------

#define NBUFFERS 3
#define BUFSAMPLES 256

static pthread_mutex_t audio_mutex;
static void (*audio_fill)(short *out, int n);
static short buffers[NBUFFERS][BUFSAMPLES];
static int nextbuffer;
static volatile float volume = 1.0f;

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
	float v = volume;
	if (v < 1.0f)
		for (int i = 0; i < BUFSAMPLES; i++) b[i] = (short)(b[i] * v);
	(*queue)->Enqueue(queue, b, sizeof buffers[0]);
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

	if (slCreateEngine(&engine_obj, 0, NULL, 0, NULL, NULL) != SL_RESULT_SUCCESS) goto fail;
	(*engine_obj)->Realize(engine_obj, SL_BOOLEAN_FALSE);
	(*engine_obj)->GetInterface(engine_obj, SL_IID_ENGINE, &engine);
	if ((*engine)->CreateOutputMix(engine, &mix_obj, 0, NULL, NULL) != SL_RESULT_SUCCESS) goto fail;
	(*mix_obj)->Realize(mix_obj, SL_BOOLEAN_FALSE);

	{
		SLDataLocator_AndroidSimpleBufferQueue loc = { SL_DATALOCATOR_ANDROIDSIMPLEBUFFERQUEUE, NBUFFERS };
		SLDataFormat_PCM pcm = { SL_DATAFORMAT_PCM, 1, (SLuint32)freq * 1000, SL_PCMSAMPLEFORMAT_FIXED_16,
			SL_PCMSAMPLEFORMAT_FIXED_16, SL_SPEAKER_FRONT_CENTER, SL_BYTEORDER_LITTLEENDIAN };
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
	__android_log_print(ANDROID_LOG_ERROR, "Carnage", "audio: OpenSL ES setup failed");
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

void plat_audio_volume(float v)
{
	volume = v < 0 ? 0 : v > 1 ? 1 : v;
}
