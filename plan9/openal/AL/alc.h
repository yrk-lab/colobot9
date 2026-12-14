/* The part of OpenAL's ALC that Warzone and Colobot use. */
#ifndef AL_ALC_H
#define AL_ALC_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ALCdevice ALCdevice;
typedef struct ALCcontext ALCcontext;
typedef char ALCboolean;
typedef char ALCchar;
typedef int ALCint;
typedef int ALCenum;

#define ALC_FALSE	0
#define ALC_TRUE	1

#define ALC_DEFAULT_DEVICE_SPECIFIER	0x1004
#define ALC_DEVICE_SPECIFIER	0x1005

#define ALC_NO_ERROR	0
#define ALC_INVALID_DEVICE	0xA001
#define ALC_INVALID_CONTEXT	0xA002
#define ALC_INVALID_ENUM	0xA003
#define ALC_INVALID_VALUE	0xA004
#define ALC_OUT_OF_MEMORY	0xA005

ALCdevice *alcOpenDevice(const ALCchar *);
ALCboolean alcCloseDevice(ALCdevice *);
ALCcontext *alcCreateContext(ALCdevice *, const ALCint *);
ALCboolean alcMakeContextCurrent(ALCcontext *);
void alcProcessContext(ALCcontext *);
void alcDestroyContext(ALCcontext *);
ALCenum alcGetError(ALCdevice *);
const ALCchar *alcGetString(ALCdevice *, ALCenum);

#ifdef __cplusplus
}
#endif

#endif
