/*
 * The part of OpenAL that Warzone and Colobot use, mixed in SDL's
 * audio callback: mono sources panned by direction and faded by
 * distance (inverse and linear clamped models, or none), pitch by
 * stepping through the samples faster or slower.
 */
#include <u.h>	/* edg9's C headers build on it */
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <SDL.h>
#include "AL/al.h"
#include "AL/alc.h"

enum {
	Rate = 44100,
	Frames = 2048,	/* per callback */
	Nqueue = 64,	/* buffers queued on one source */
};

typedef struct Buf Buf;
typedef struct Src Src;

struct Buf {
	int used;
	short *data;
	int nframe;
	int nchan;
	int freq;
	unsigned int step;	/* source frames per output frame, 16.16 */
};

struct Src {
	int used;
	ALenum state;
	float gain;
	float pitch;
	float refdist;
	float maxdist;
	float rolloff;
	float pos[3];
	int relative;
	int looping;
	ALuint q[Nqueue];
	int nq;
	int cur;	/* index in q being played */
	unsigned long long at;	/* frame in q[cur], 32.16 */
};

struct ALCdevice {
	int open;
};

struct ALCcontext {
	ALCdevice *dev;
};

static Buf *bufs;
static int nbufs;
static Src *srcs;
static int nsrcs;
static float lpos[3];
static float lgain = 1;
static ALenum model = AL_INVERSE_DISTANCE_CLAMPED;
static float lat[3] = {0, 0, -1};
static float lup[3] = {0, 1, 0};
static ALenum err;
static ALCdevice device;
static ALCcontext context;
static int mix[2*Frames];

static Buf *getbuf(ALuint);
static int tracing;

/* with $altrace: every 50 callbacks, the sources playing and the peak */
static void
calls(int n)
{
	static int ncall;
	int i, peak, np;

	peak = 0;
	for (i = 0; i < 2*n; i++)
	{
		if (mix[i] > peak) peak = mix[i];
		if (-mix[i] > peak) peak = -mix[i];
	}
	np = 0;
	for (i = 0; i < nsrcs; i++)
	{
		if (srcs[i].used && srcs[i].state == AL_PLAYING) np++;
	}
	if (++ncall % 50 == 0 || peak > 32767)
	{
		fprintf(stderr, "al: callback %d: %d frames, %d playing, peak %d\n", ncall, n, np, peak);
	}
}

/* $altrace=n: the first n sources played, to stderr */
static void
trace(ALuint id, Src *s)
{
	static int left = -1;
	char *e;
	Buf *b;

	if (left < 0)
	{
		e = getenv("altrace");
		left = e != NULL ? atoi(e) : 0;
		tracing = left > 0;
	}
	if (left <= 0)
	{
		return;
	}
	left--;
	b = s->nq > 0 ? getbuf(s->q[0]) : NULL;
	fprintf(stderr, "al: play %u gain %g pitch %g ref %g max %g roll %g rel %d loop %d pos %g %g %g nq %d",
		id, s->gain, s->pitch, s->refdist, s->maxdist, s->rolloff, s->relative, s->looping,
		s->pos[0], s->pos[1], s->pos[2], s->nq);
	if (b != NULL)
	{
		fprintf(stderr, " buf %d frames %d chan %d Hz step %u", b->nframe, b->nchan, b->freq, b->step);
	}
	fprintf(stderr, " listener gain %g pos %g %g %g\n", lgain, lpos[0], lpos[1], lpos[2]);
}

static void
seterr(ALenum e)
{
	if (err == AL_NO_ERROR)
	{
		err = e;
	}
}

static Buf *
getbuf(ALuint id)
{
	if (id == 0 || id > (ALuint)nbufs || !bufs[id-1].used)
	{
		return NULL;
	}
	return &bufs[id-1];
}

static Src *
getsrc(ALuint id)
{
	if (id == 0 || id > (ALuint)nsrcs || !srcs[id-1].used)
	{
		seterr(AL_INVALID_NAME);
		return NULL;
	}
	return &srcs[id-1];
}

/* gain of a source at distance d, as the distance model has it */
static float
fade(Src *s, float d)
{
	float g;

	if (d < s->refdist)
	{
		d = s->refdist;
	}
	if (d > s->maxdist)
	{
		d = s->maxdist;
	}
	switch (model)
	{
	case AL_INVERSE_DISTANCE_CLAMPED:
		g = s->refdist + s->rolloff * (d - s->refdist);
		return g > 0 ? s->refdist / g : 1;
	case AL_LINEAR_DISTANCE_CLAMPED:
		if (s->maxdist <= s->refdist)
		{
			return 1;
		}
		g = 1 - s->rolloff * (d - s->refdist) / (s->maxdist - s->refdist);
		return g < 0 ? 0 : g;
	}
	return 1;
}

/* left and right gains of a source */
static void
pan(Src *s, float *l, float *r)
{
	float d[3], right[3], len, x, g;
	int i;

	for (i = 0; i < 3; i++)
	{
		d[i] = s->relative ? s->pos[i] : s->pos[i] - lpos[i];
	}
	len = sqrtf(d[0]*d[0] + d[1]*d[1] + d[2]*d[2]);
	g = s->gain * lgain * fade(s, len);
	x = 0;
	if (len > 0)
	{
		right[0] = lat[1]*lup[2] - lat[2]*lup[1];
		right[1] = lat[2]*lup[0] - lat[0]*lup[2];
		right[2] = lat[0]*lup[1] - lat[1]*lup[0];
		x = (d[0]*right[0] + d[1]*right[1] + d[2]*right[2]) / len;
		len = sqrtf(right[0]*right[0] + right[1]*right[1] + right[2]*right[2]);
		x = len > 0 ? x / len : 0;
	}
	*l = g * sqrtf(0.5f * (1 - x));
	*r = g * sqrtf(0.5f * (1 + x));
}

/* mix one source into mix[0:2n] */
static void
mixsrc(Src *s, int n)
{
	Buf *b;
	float lg, rg;
	int i, il, ir;
	unsigned int f, step;
	short *p;

	pan(s, &lg, &rg);
	if (s->nq > 0 && (b = getbuf(s->q[s->cur])) != NULL && b->nchan == 2)
	{
		lg = rg = s->gain * lgain;
	}
	il = lg * 256;
	ir = rg * 256;
	for (i = 0; i < n && s->state == AL_PLAYING; )
	{
		b = s->cur < s->nq ? getbuf(s->q[s->cur]) : NULL;
		if (b == NULL || (s->at >> 16) >= (unsigned long long)b->nframe)
		{
			s->at = 0;
			if (++s->cur < s->nq)
			{
				continue;
			}
			if (s->looping && s->nq > 0)
			{
				s->cur = 0;
				continue;
			}
			s->state = AL_STOPPED;
			break;
		}
		step = b->step * s->pitch;
		for (; i < n; i++)
		{
			f = s->at >> 16;
			if (f >= (unsigned int)b->nframe)
			{
				break;
			}
			p = b->data + f * b->nchan;
			mix[2*i] += (p[0] * il) >> 8;
			mix[2*i+1] += (p[b->nchan-1] * ir) >> 8;
			s->at += step;
		}
	}
}

static void
callback(void *u, Uint8 *out, int len)
{
	short *o;
	int i, n, v;

	(void)u;
	o = (short *)out;
	while (len > 0)
	{
		n = len / 4;
		if (n > Frames)
		{
			n = Frames;
		}
		memset(mix, 0, 2 * n * sizeof mix[0]);
		for (i = 0; i < nsrcs; i++)
		{
			if (srcs[i].used && srcs[i].state == AL_PLAYING)
			{
				mixsrc(&srcs[i], n);
			}
		}
		for (i = 0; i < 2*n; i++)
		{
			v = mix[i];
			o[i] = v > 32767 ? 32767 : v < -32768 ? -32768 : v;
		}
		if (tracing)
		{
			calls(n);
		}
		o += 2*n;
		len -= 4*n;
	}
}

ALCdevice *
alcOpenDevice(const ALCchar *name)
{
	SDL_AudioSpec want;

	(void)name;
	if (SDL_InitSubSystem(SDL_INIT_AUDIO) < 0)
	{
		return NULL;
	}
	memset(&want, 0, sizeof want);
	want.freq = Rate;
	want.format = AUDIO_S16SYS;
	want.channels = 2;
	want.samples = Frames;
	want.callback = callback;
	if (SDL_OpenAudio(&want, NULL) < 0)
	{
		return NULL;
	}
	device.open = 1;
	return &device;
}

ALCboolean
alcCloseDevice(ALCdevice *d)
{
	if (d != &device || !device.open)
	{
		return ALC_FALSE;
	}
	SDL_CloseAudio();
	device.open = 0;
	return ALC_TRUE;
}

ALCcontext *
alcCreateContext(ALCdevice *d, const ALCint *attr)
{
	(void)attr;
	context.dev = d;
	return &context;
}

ALCboolean
alcMakeContextCurrent(ALCcontext *c)
{
	SDL_PauseAudio(c == NULL);
	return ALC_TRUE;
}

void
alcProcessContext(ALCcontext *c)
{
	(void)c;
}

void
alcDestroyContext(ALCcontext *c)
{
	(void)c;
}

ALCenum
alcGetError(ALCdevice *d)
{
	(void)d;
	return ALC_NO_ERROR;
}

const ALCchar *
alcGetString(ALCdevice *d, ALCenum e)
{
	(void)d;
	if (e == ALC_DEVICE_SPECIFIER || e == ALC_DEFAULT_DEVICE_SPECIFIER)
	{
		return "SDL audio\0";
	}
	return "";
}

ALenum
alGetError(void)
{
	ALenum e;

	e = err;
	err = AL_NO_ERROR;
	return e;
}

const ALchar *
alGetString(ALenum e)
{
	switch (e)
	{
	case AL_VENDOR:
		return "Plan 9";
	case AL_VERSION:
		return "1.1 subset";
	case AL_RENDERER:
		return "SDL audio mixer";
	case AL_EXTENSIONS:
		return "";
	case AL_NO_ERROR:
		return "no error";
	}
	return "error";
}

void
alDistanceModel(ALenum m)
{
	switch (m)
	{
	case AL_NONE:
	case AL_INVERSE_DISTANCE_CLAMPED:
	case AL_LINEAR_DISTANCE_CLAMPED:
		SDL_LockAudio();
		model = m;
		SDL_UnlockAudio();
		break;
	default:
		seterr(AL_INVALID_VALUE);
	}
}

void
alListenerf(ALenum p, ALfloat v)
{
	if (p == AL_GAIN)
	{
		lgain = v;
	}
}

void
alListener3f(ALenum p, ALfloat x, ALfloat y, ALfloat z)
{
	if (p == AL_POSITION)
	{
		SDL_LockAudio();
		lpos[0] = x;
		lpos[1] = y;
		lpos[2] = z;
		SDL_UnlockAudio();
	}
}

void
alListenerfv(ALenum p, const ALfloat *v)
{
	SDL_LockAudio();
	switch (p)
	{
	case AL_POSITION:
		memcpy(lpos, v, sizeof lpos);
		break;
	case AL_ORIENTATION:
		memcpy(lat, v, sizeof lat);
		memcpy(lup, v + 3, sizeof lup);
		break;
	}
	SDL_UnlockAudio();
}

void
alGetListener3f(ALenum p, ALfloat *x, ALfloat *y, ALfloat *z)
{
	if (p == AL_POSITION)
	{
		*x = lpos[0];
		*y = lpos[1];
		*z = lpos[2];
	}
}

void
alGenSources(ALsizei n, ALuint *id)
{
	Src *s;
	int i, j;

	SDL_LockAudio();
	for (i = 0; i < n; i++)
	{
		for (j = 0; j < nsrcs && srcs[j].used; j++)
		{
		}
		if (j == nsrcs)
		{
			s = realloc(srcs, (nsrcs + 16) * sizeof *s);
			if (s == NULL)
			{
				seterr(AL_OUT_OF_MEMORY);
				break;
			}
			memset(s + nsrcs, 0, 16 * sizeof *s);
			srcs = s;
			nsrcs += 16;
		}
		s = &srcs[j];
		memset(s, 0, sizeof *s);
		s->used = 1;
		s->state = AL_INITIAL;
		s->gain = 1;
		s->pitch = 1;
		s->refdist = 1;
		s->maxdist = 1e30f;
		s->rolloff = 1;
		id[i] = j + 1;
	}
	SDL_UnlockAudio();
}

void
alDeleteSources(ALsizei n, const ALuint *id)
{
	Src *s;
	int i;

	SDL_LockAudio();
	for (i = 0; i < n; i++)
	{
		if ((s = getsrc(id[i])) != NULL)
		{
			s->used = 0;
		}
	}
	SDL_UnlockAudio();
}

ALboolean
alIsSource(ALuint id)
{
	return id != 0 && id <= (ALuint)nsrcs && srcs[id-1].used;
}

void
alSourcef(ALuint id, ALenum p, ALfloat v)
{
	Src *s;
	Buf *b;

	if ((s = getsrc(id)) == NULL)
	{
		return;
	}
	SDL_LockAudio();
	switch (p)
	{
	case AL_GAIN:
		s->gain = v;
		break;
	case AL_PITCH:
		s->pitch = v > 0 ? v : 1;
		break;
	case AL_REFERENCE_DISTANCE:
		s->refdist = v;
		break;
	case AL_MAX_DISTANCE:
		s->maxdist = v;
		break;
	case AL_ROLLOFF_FACTOR:
		s->rolloff = v;
		break;
	case AL_SEC_OFFSET:
		if (s->cur < s->nq && (b = getbuf(s->q[s->cur])) != NULL && v >= 0)
		{
			s->at = (unsigned long long)(v * b->freq) << 16;
		}
		break;
	default:
		seterr(AL_INVALID_ENUM);
	}
	SDL_UnlockAudio();
}

void
alSource3f(ALuint id, ALenum p, ALfloat x, ALfloat y, ALfloat z)
{
	Src *s;

	if ((s = getsrc(id)) != NULL && p == AL_POSITION)
	{
		SDL_LockAudio();
		s->pos[0] = x;
		s->pos[1] = y;
		s->pos[2] = z;
		SDL_UnlockAudio();
	}
}

void
alSourcefv(ALuint id, ALenum p, const ALfloat *v)
{
	alSource3f(id, p, v[0], v[1], v[2]);
}

void
alSource3i(ALuint id, ALenum p, ALint x, ALint y, ALint z)
{
	alSource3f(id, p, x, y, z);
}

void
alSourcei(ALuint id, ALenum p, ALint v)
{
	Src *s;

	if ((s = getsrc(id)) == NULL)
	{
		return;
	}
	SDL_LockAudio();
	switch (p)
	{
	case AL_SOURCE_RELATIVE:
		s->relative = v;
		break;
	case AL_LOOPING:
		s->looping = v;
		break;
	case AL_PITCH:
	case AL_REFERENCE_DISTANCE:
	case AL_MAX_DISTANCE:
	case AL_ROLLOFF_FACTOR:
	case AL_SEC_OFFSET:
		SDL_UnlockAudio();
		alSourcef(id, p, v);
		return;
	case AL_BUFFER:
		if (s->state == AL_PLAYING || s->state == AL_PAUSED)
		{
			seterr(AL_INVALID_OPERATION);
		}
		else if (v != 0 && getbuf(v) == NULL)
		{
			seterr(AL_INVALID_VALUE);
		}
		else
		{
			s->q[0] = v;
			s->nq = v != 0;
			s->cur = 0;
			s->at = 0;
		}
		break;
	}
	SDL_UnlockAudio();
}

void
alGetSourcef(ALuint id, ALenum p, ALfloat *v)
{
	Src *s;
	Buf *b;

	if ((s = getsrc(id)) == NULL)
	{
		return;
	}
	SDL_LockAudio();
	switch (p)
	{
	case AL_GAIN:
		*v = s->gain;
		break;
	case AL_PITCH:
		*v = s->pitch;
		break;
	case AL_SEC_OFFSET:
		*v = 0;
		if (s->cur < s->nq && (b = getbuf(s->q[s->cur])) != NULL)
		{
			*v = (float)(s->at >> 16) / b->freq;
		}
		break;
	default:
		seterr(AL_INVALID_ENUM);
	}
	SDL_UnlockAudio();
}

void
alGetSourcei(ALuint id, ALenum p, ALint *v)
{
	Src *s;

	if ((s = getsrc(id)) == NULL)
	{
		return;
	}
	SDL_LockAudio();
	switch (p)
	{
	case AL_SOURCE_STATE:
		*v = s->state;
		break;
	case AL_BUFFERS_QUEUED:
		*v = s->nq;
		break;
	case AL_BUFFERS_PROCESSED:
		*v = s->state == AL_STOPPED ? s->nq : s->looping ? 0 : s->cur;
		break;
	case AL_LOOPING:
		*v = s->looping;
		break;
	default:
		seterr(AL_INVALID_ENUM);
	}
	SDL_UnlockAudio();
}

void
alSourcePlay(ALuint id)
{
	Src *s;

	if ((s = getsrc(id)) == NULL)
	{
		return;
	}
	SDL_LockAudio();
	if (s->state != AL_PAUSED)
	{
		s->cur = 0;
		s->at = 0;
	}
	s->state = AL_PLAYING;
	trace(id, s);
	SDL_UnlockAudio();
}

void
alSourcePause(ALuint id)
{
	Src *s;

	if ((s = getsrc(id)) != NULL)
	{
		SDL_LockAudio();
		if (s->state == AL_PLAYING)
		{
			s->state = AL_PAUSED;
		}
		SDL_UnlockAudio();
	}
}

void
alSourceStop(ALuint id)
{
	Src *s;

	if ((s = getsrc(id)) != NULL)
	{
		SDL_LockAudio();
		if (s->state != AL_INITIAL)
		{
			s->state = AL_STOPPED;
		}
		SDL_UnlockAudio();
	}
}

void
alSourceQueueBuffers(ALuint id, ALsizei n, const ALuint *b)
{
	Src *s;
	int i;

	if ((s = getsrc(id)) == NULL)
	{
		return;
	}
	SDL_LockAudio();
	if (s->nq + n > Nqueue)
	{
		seterr(AL_INVALID_OPERATION);
	}
	else
	{
		for (i = 0; i < n; i++)
		{
			s->q[s->nq++] = b[i];
		}
	}
	SDL_UnlockAudio();
}

void
alSourceUnqueueBuffers(ALuint id, ALsizei n, ALuint *b)
{
	Src *s;
	int i, done;

	if ((s = getsrc(id)) == NULL)
	{
		return;
	}
	SDL_LockAudio();
	done = s->state == AL_STOPPED ? s->nq : s->looping ? 0 : s->cur;
	if (n > done)
	{
		seterr(AL_INVALID_VALUE);
	}
	else
	{
		for (i = 0; i < n; i++)
		{
			b[i] = s->q[i];
		}
		memmove(s->q, s->q + n, (s->nq - n) * sizeof s->q[0]);
		s->nq -= n;
		s->cur = s->cur > n ? s->cur - n : 0;
	}
	SDL_UnlockAudio();
}

void
alGenBuffers(ALsizei n, ALuint *id)
{
	Buf *b;
	int i, j;

	SDL_LockAudio();
	for (i = 0; i < n; i++)
	{
		for (j = 0; j < nbufs && bufs[j].used; j++)
		{
		}
		if (j == nbufs)
		{
			b = realloc(bufs, (nbufs + 64) * sizeof *b);
			if (b == NULL)
			{
				seterr(AL_OUT_OF_MEMORY);
				break;
			}
			memset(b + nbufs, 0, 64 * sizeof *b);
			bufs = b;
			nbufs += 64;
		}
		memset(&bufs[j], 0, sizeof bufs[j]);
		bufs[j].used = 1;
		id[i] = j + 1;
	}
	SDL_UnlockAudio();
}

void
alDeleteBuffers(ALsizei n, const ALuint *id)
{
	Buf *b;
	int i;

	SDL_LockAudio();
	for (i = 0; i < n; i++)
	{
		if ((b = getbuf(id[i])) != NULL)
		{
			free(b->data);
			b->data = NULL;
			b->used = 0;
		}
	}
	SDL_UnlockAudio();
}

void
alBufferData(ALuint id, ALenum fmt, const ALvoid *data, ALsizei size, ALsizei freq)
{
	Buf *b;
	short *p;
	int nchan;

	if (fmt != AL_FORMAT_MONO16 && fmt != AL_FORMAT_STEREO16)
	{
		seterr(AL_INVALID_ENUM);
		return;
	}
	if (freq <= 0 || size < 0)
	{
		seterr(AL_INVALID_VALUE);
		return;
	}
	nchan = fmt == AL_FORMAT_MONO16 ? 1 : 2;
	if ((p = malloc(size + 1)) == NULL)
	{
		seterr(AL_OUT_OF_MEMORY);
		return;
	}
	memcpy(p, data, size);
	SDL_LockAudio();
	if ((b = getbuf(id)) == NULL)
	{
		seterr(AL_INVALID_NAME);
		free(p);
	}
	else
	{
		free(b->data);
		b->data = p;
		b->nchan = nchan;
		b->nframe = size / (2 * nchan);
		b->freq = freq;
		b->step = ((unsigned long long)freq << 16) / Rate;
	}
	SDL_UnlockAudio();
}
