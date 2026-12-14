/*
 * libsndfile's reading calls for WAV and Ogg Vorbis.  The whole file
 * is read into memory when opened.  WAV samples are converted as
 * asked; Vorbis is decoded by stb_vorbis from an arena of ours, so
 * it never calls alloca.
 */
#include <stdlib.h>
#include <string.h>
#include "sndfile.h"

/* stb_vorbis names alloca where it has no arena; it always has ours */
static void*
alloca(unsigned long)
{
	abort();
	return NULL;
}

#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PUSHDATA_API
#include "stb_vorbis.c"

struct SNDFILE_tag
{
	unsigned char *file;
	stb_vorbis *v;		/* Ogg Vorbis */
	void *arena;
	unsigned char *pcm;	/* WAV */
	int bits;
	sf_count_t nitems;	/* samples left in pcm */
	int channels;
};

static char *lasterr = "";

static unsigned char *
readall(SF_VIRTUAL_IO *io, void *user, long *np)
{
	unsigned char *p, *q;
	long n, max;
	sf_count_t got;

	n = 0;
	max = 64*1024;
	if((p = malloc(max)) == NULL)
		return NULL;
	for(;;){
		if(n == max){
			max *= 2;
			if((q = realloc(p, max)) == NULL){
				free(p);
				return NULL;
			}
			p = q;
		}
		got = io->read(p + n, max - n, user);
		if(got <= 0)
			break;
		n += got;
	}
	*np = n;
	return p;
}

static unsigned
le16(unsigned char *p)
{
	return p[0] | p[1]<<8;
}

static unsigned long
le32(unsigned char *p)
{
	return p[0] | p[1]<<8 | p[2]<<16 | (unsigned long)p[3]<<24;
}

/* RIFF WAVE: fmt (PCM, 8 or 16 bits) and data chunks */
static int
openwav(SNDFILE *f, unsigned char *p, long n, SF_INFO *info)
{
	unsigned char *e, *fmt;
	unsigned long len;

	e = p + n;
	fmt = NULL;
	for(p += 12; p + 8 <= e; p += 8 + len + (len & 1)){
		len = le32(p+4);
		if(len > e - (p+8))
			len = e - (p+8);
		if(memcmp(p, "fmt ", 4) == 0 && len >= 16)
			fmt = p + 8;
		else if(memcmp(p, "data", 4) == 0 && fmt != NULL){
			if(le16(fmt) != 1){
				lasterr = "WAV not PCM";
				return -1;
			}
			f->channels = le16(fmt+2);
			f->bits = le16(fmt+14);
			if(f->channels < 1 || (f->bits != 8 && f->bits != 16)){
				lasterr = "WAV not 8- or 16-bit";
				return -1;
			}
			f->pcm = p + 8;
			f->nitems = len / (f->bits/8);
			info->channels = f->channels;
			info->samplerate = le32(fmt+4);
			info->frames = f->nitems / f->channels;
			info->format = SF_FORMAT_WAV | (f->bits == 8 ? SF_FORMAT_PCM_U8 : SF_FORMAT_PCM_16);
			return 0;
		}
	}
	lasterr = "WAV without fmt and data";
	return -1;
}

static int
openogg(SNDFILE *f, unsigned char *p, long n, SF_INFO *info)
{
	stb_vorbis_info i;
	stb_vorbis_alloc a;
	int err;

	a.alloc_buffer_length_in_bytes = 128*1024;
	for(;;){
		if((a.alloc_buffer = malloc(a.alloc_buffer_length_in_bytes)) == NULL){
			lasterr = "out of memory";
			return -1;
		}
		if((f->v = stb_vorbis_open_memory(p, n, &err, &a)) != NULL)
			break;
		free(a.alloc_buffer);
		if(err != VORBIS_outofmem || a.alloc_buffer_length_in_bytes >= 16*1024*1024){
			lasterr = "not Ogg Vorbis";
			return -1;
		}
		a.alloc_buffer_length_in_bytes *= 2;
	}
	f->arena = a.alloc_buffer;
	i = stb_vorbis_get_info(f->v);
	f->channels = i.channels;
	info->channels = i.channels;
	info->samplerate = i.sample_rate;
	info->frames = stb_vorbis_stream_length_in_samples(f->v);
	info->format = SF_FORMAT_OGG | SF_FORMAT_VORBIS;
	return 0;
}

SNDFILE *
sf_open_virtual(SF_VIRTUAL_IO *io, int mode, SF_INFO *info, void *user)
{
	SNDFILE *f;
	long n;
	int r;

	if(mode != SFM_READ){
		lasterr = "only reading";
		return NULL;
	}
	if((f = calloc(1, sizeof *f)) == NULL || (f->file = readall(io, user, &n)) == NULL){
		free(f);
		lasterr = "out of memory";
		return NULL;
	}
	memset(info, 0, sizeof *info);
	info->sections = 1;
	info->seekable = 0;
	if(n >= 12 && memcmp(f->file, "RIFF", 4) == 0 && memcmp(f->file+8, "WAVE", 4) == 0)
		r = openwav(f, f->file, n, info);
	else if(n >= 4 && memcmp(f->file, "OggS", 4) == 0)
		r = openogg(f, f->file, n, info);
	else{
		lasterr = "neither WAV nor Ogg";
		r = -1;
	}
	if(r < 0){
		free(f->file);
		free(f);
		return NULL;
	}
	return f;
}

sf_count_t
sf_read_short(SNDFILE *f, short *ptr, sf_count_t items)
{
	sf_count_t i;
	int frames;

	if(f->v != NULL){
		frames = stb_vorbis_get_samples_short_interleaved(f->v, f->channels, ptr, (int)items);
		return (sf_count_t)frames * f->channels;
	}
	if(items > f->nitems)
		items = f->nitems;
	if(f->bits == 8)
		for(i = 0; i < items; i++)
			ptr[i] = (short)(((int)f->pcm[i] - 128) * 256);	/* int: 6c keeps uchar arithmetic unsigned */
	else
		for(i = 0; i < items; i++)
			ptr[i] = (short)le16(f->pcm + 2*i);
	f->pcm += items * (f->bits/8);
	f->nitems -= items;
	return items;
}

int
sf_close(SNDFILE *f)
{
	if(f == NULL)
		return 0;
	if(f->v != NULL)
		stb_vorbis_close(f->v);
	free(f->arena);
	free(f->file);
	free(f);
	return 0;
}

const char *
sf_strerror(SNDFILE *f)
{
	(void)f;
	return lasterr;
}
