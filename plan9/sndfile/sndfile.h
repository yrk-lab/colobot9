/*
 * libsndfile, the part Colobot uses: reading WAV (8- and 16-bit
 * PCM) and Ogg Vorbis through virtual I/O as 16-bit samples
 * (sndfile.c, over stb_vorbis).  C and C++.
 */
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

typedef long long sf_count_t;

typedef struct SF_INFO SF_INFO;
struct SF_INFO
{
	sf_count_t frames;
	int samplerate;
	int channels;
	int format;
	int sections;
	int seekable;
};

typedef struct SNDFILE_tag SNDFILE;

typedef sf_count_t (*sf_vio_get_filelen)(void *user);
typedef sf_count_t (*sf_vio_seek)(sf_count_t offset, int whence, void *user);
typedef sf_count_t (*sf_vio_read)(void *ptr, sf_count_t count, void *user);
typedef sf_count_t (*sf_vio_write)(const void *ptr, sf_count_t count, void *user);
typedef sf_count_t (*sf_vio_tell)(void *user);

typedef struct SF_VIRTUAL_IO SF_VIRTUAL_IO;
struct SF_VIRTUAL_IO
{
	sf_vio_get_filelen get_filelen;
	sf_vio_seek seek;
	sf_vio_read read;
	sf_vio_write write;
	sf_vio_tell tell;
};

enum
{
	SFM_READ = 0x10,
	SFM_WRITE = 0x20,
	SFM_RDWR = 0x30,

	SF_FORMAT_WAV = 0x010000,
	SF_FORMAT_OGG = 0x200000,
	SF_FORMAT_PCM_16 = 0x0002,
	SF_FORMAT_PCM_U8 = 0x0005,
	SF_FORMAT_VORBIS = 0x0060,
};

SNDFILE *sf_open_virtual(SF_VIRTUAL_IO *io, int mode, SF_INFO *info, void *user);
sf_count_t sf_read_short(SNDFILE *f, short *ptr, sf_count_t items);
int sf_close(SNDFILE *f);
const char *sf_strerror(SNDFILE *f);

#ifdef __cplusplus
}
#endif
