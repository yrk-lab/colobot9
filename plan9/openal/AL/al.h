/* The part of OpenAL 1.1 that Warzone and Colobot use, as al.c has it. */
#ifndef AL_AL_H
#define AL_AL_H

#ifdef __cplusplus
extern "C" {
#endif

typedef char ALboolean;
typedef char ALchar;
typedef int ALint;
typedef unsigned int ALuint;
typedef int ALsizei;
typedef int ALenum;
typedef float ALfloat;
typedef void ALvoid;

#define AL_INVALID	(-1)
#define AL_NONE	0
#define AL_FALSE	0
#define AL_TRUE	1

#define AL_SOURCE_RELATIVE	0x202
#define AL_PITCH	0x1003
#define AL_POSITION	0x1004
#define AL_VELOCITY	0x1006
#define AL_LOOPING	0x1007
#define AL_BUFFER	0x1009
#define AL_GAIN	0x100A
#define AL_ORIENTATION	0x100F
#define AL_SOURCE_STATE	0x1010
#define AL_INITIAL	0x1011
#define AL_PLAYING	0x1012
#define AL_PAUSED	0x1013
#define AL_STOPPED	0x1014
#define AL_BUFFERS_QUEUED	0x1015
#define AL_BUFFERS_PROCESSED	0x1016

#define AL_FORMAT_MONO8	0x1100
#define AL_FORMAT_MONO16	0x1101
#define AL_FORMAT_STEREO8	0x1102
#define AL_FORMAT_STEREO16	0x1103

#define AL_NO_ERROR	0
#define AL_INVALID_NAME	0xA001
#define AL_INVALID_ENUM	0xA002
#define AL_INVALID_VALUE	0xA003
#define AL_INVALID_OPERATION	0xA004
#define AL_OUT_OF_MEMORY	0xA005

#define AL_VENDOR	0xB001
#define AL_VERSION	0xB002
#define AL_RENDERER	0xB003
#define AL_EXTENSIONS	0xB004

#define AL_REFERENCE_DISTANCE	0x1020
#define AL_ROLLOFF_FACTOR	0x1021
#define AL_MAX_DISTANCE	0x1023
#define AL_SEC_OFFSET	0x1024

#define AL_INVERSE_DISTANCE_CLAMPED	0xD002
#define AL_LINEAR_DISTANCE_CLAMPED	0xD004

ALenum alGetError(void);
const ALchar *alGetString(ALenum);
void alDistanceModel(ALenum);

void alListenerf(ALenum, ALfloat);
void alListener3f(ALenum, ALfloat, ALfloat, ALfloat);
void alListenerfv(ALenum, const ALfloat *);
void alGetListener3f(ALenum, ALfloat *, ALfloat *, ALfloat *);

void alGenSources(ALsizei, ALuint *);
void alDeleteSources(ALsizei, const ALuint *);
ALboolean alIsSource(ALuint);
void alSourcef(ALuint, ALenum, ALfloat);
void alSource3f(ALuint, ALenum, ALfloat, ALfloat, ALfloat);
void alSourcefv(ALuint, ALenum, const ALfloat *);
void alSourcei(ALuint, ALenum, ALint);
void alSource3i(ALuint, ALenum, ALint, ALint, ALint);
void alGetSourcef(ALuint, ALenum, ALfloat *);
void alGetSourcei(ALuint, ALenum, ALint *);
void alSourcePlay(ALuint);
void alSourcePause(ALuint);
void alSourceStop(ALuint);
void alSourceQueueBuffers(ALuint, ALsizei, const ALuint *);
void alSourceUnqueueBuffers(ALuint, ALsizei, ALuint *);

void alGenBuffers(ALsizei, ALuint *);
void alDeleteBuffers(ALsizei, const ALuint *);
void alBufferData(ALuint, ALenum, const ALvoid *, ALsizei, ALsizei);

#ifdef __cplusplus
}
#endif

#endif
