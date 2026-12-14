/*
 * PhysicsFS 3 subset over plain directories: a search path of
 * directories, each at a mount point, for reading; one write
 * directory; no archives.
 */
#include <u.h>	/* edg9's C headers build on it */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>
#include "physfs.h"

enum { Npath = 64 };

typedef struct Mount Mount;
struct Mount
{
	char	*dir;	/* as given */
	char	*dirs;	/* with a / at the end */
	char	*mp;	/* mount point: "" or a path with a / at the end */
};

static Mount	search[Npath];
static int	nsearch;
static char	*writedir;
static char	*basedir;
static int	inited;
static PHYSFS_ErrorCode	lasterr;

static char *errs[] = {
	[PHYSFS_ERR_OK] = "no error",
	[PHYSFS_ERR_OTHER_ERROR] = "unknown error",
	[PHYSFS_ERR_OUT_OF_MEMORY] = "out of memory",
	[PHYSFS_ERR_NOT_INITIALIZED] = "not initialized",
	[PHYSFS_ERR_IS_INITIALIZED] = "already initialized",
	[PHYSFS_ERR_ARGV0_IS_NULL] = "argv[0] is NULL",
	[PHYSFS_ERR_UNSUPPORTED] = "unsupported",
	[PHYSFS_ERR_PAST_EOF] = "past end of file",
	[PHYSFS_ERR_FILES_STILL_OPEN] = "files still open",
	[PHYSFS_ERR_INVALID_ARGUMENT] = "invalid argument",
	[PHYSFS_ERR_NOT_MOUNTED] = "not mounted",
	[PHYSFS_ERR_NOT_FOUND] = "not found",
	[PHYSFS_ERR_SYMLINK_FORBIDDEN] = "symlinks are forbidden",
	[PHYSFS_ERR_NO_WRITE_DIR] = "write directory is not set",
	[PHYSFS_ERR_OPEN_FOR_READING] = "file open for reading",
	[PHYSFS_ERR_OPEN_FOR_WRITING] = "file open for writing",
	[PHYSFS_ERR_NOT_A_FILE] = "not a file",
	[PHYSFS_ERR_READ_ONLY] = "read-only filesystem",
	[PHYSFS_ERR_CORRUPT] = "corrupted",
	[PHYSFS_ERR_SYMLINK_LOOP] = "infinite symbolic link loop",
	[PHYSFS_ERR_IO] = "i/o error",
	[PHYSFS_ERR_PERMISSION] = "permission denied",
	[PHYSFS_ERR_NO_SPACE] = "no space available for writing",
	[PHYSFS_ERR_BAD_FILENAME] = "filename is illegal or insecure",
	[PHYSFS_ERR_BUSY] = "tried to modify a file the OS needs",
	[PHYSFS_ERR_DIR_NOT_EMPTY] = "directory isn't empty",
	[PHYSFS_ERR_OS_ERROR] = "OS reported an error",
	[PHYSFS_ERR_DUPLICATE] = "duplicate resource",
	[PHYSFS_ERR_BAD_PASSWORD] = "bad password",
	[PHYSFS_ERR_APP_CALLBACK] = "app callback reported an error",
};

static char *
dupstr(const char *s)
{
	char *t;

	t = malloc(strlen(s)+1);
	if(t != NULL)
		strcpy(t, s);
	return t;
}

/* d with one / at the end; "" stays "" */
static char *
dirslash(const char *d, int keepempty)
{
	char *s;
	size_t n;

	n = strlen(d);
	s = malloc(n+2);
	strcpy(s, d);
	while(n > 1 && s[n-1] == '/')
		s[--n] = 0;
	if((n > 0 || !keepempty) && (n == 0 || s[n-1] != '/'))
		strcat(s, "/");
	return s;
}

/* a PhysicsFS path: relative, / separated, no . or .. parts */
static int
okpath(const char *p)
{
	const char *s;

	while(*p == '/')
		p++;
	for(s = p; *s != 0; ){
		if(s[0] == '.' && (s[1] == 0 || s[1] == '/'))
			goto bad;
		if(s[0] == '.' && s[1] == '.' && (s[2] == 0 || s[2] == '/'))
			goto bad;
		while(*s != 0 && *s != '/')
			s++;
		while(*s == '/')
			s++;
	}
	return 1;
bad:
	lasterr = PHYSFS_ERR_BAD_FILENAME;
	return 0;
}

/* dir/path, malloced */
static char *
join(const char *dir, const char *p)
{
	char *s;

	while(*p == '/')
		p++;
	s = malloc(strlen(dir)+strlen(p)+2);
	strcpy(s, dir);
	strcat(s, p);
	return s;
}

/* p as a path in m's directory, malloced, or NULL if outside its mount point */
static char *
inmount(Mount *m, const char *p)
{
	size_t n;

	while(*p == '/')
		p++;
	n = strlen(m->mp);
	if(n > 0){
		if(strncmp(p, m->mp, n-1) != 0 || (p[n-1] != '/' && p[n-1] != 0))
			return NULL;
		p += n-1;
	}
	return join(m->dirs, p);
}

/* p is a mount point or a directory above one */
static int
abovemount(const char *p)
{
	int i;
	size_t n;

	while(*p == '/')
		p++;
	n = strlen(p);
	for(i = 0; i < nsearch; i++)
		if(search[i].mp[0] != 0 && (n == 0 || (strncmp(search[i].mp, p, n) == 0 && search[i].mp[n] == '/')))
			return 1;
	return 0;
}

/* the search directory holding p, or -1; its file in *fp if fp is set */
static int
find(const char *p, struct stat *st, char **fp)
{
	char *f;
	int i, r;

	if(!okpath(p))
		return -1;
	for(i = 0; i < nsearch; i++){
		if((f = inmount(&search[i], p)) == NULL)
			continue;
		r = stat(f, st);
		if(r == 0){
			if(fp != NULL)
				*fp = f;
			else
				free(f);
			return i;
		}
		free(f);
	}
	lasterr = PHYSFS_ERR_NOT_FOUND;
	return -1;
}

int
PHYSFS_init(const char *argv0)
{
	char buf[4096], *s;

	if(inited){
		lasterr = PHYSFS_ERR_IS_INITIALIZED;
		return 0;
	}
	if(argv0 != NULL && strchr(argv0, '/') != NULL){
		strncpy(buf, argv0, sizeof buf-1);
		buf[sizeof buf-1] = 0;
		*(strrchr(buf, '/')+1) = 0;
		if(buf[0] != '/'){
			s = dupstr(buf);
			if(getcwd(buf, sizeof buf - strlen(s) - 2) == NULL)
				buf[0] = 0;
			strcat(buf, "/");
			strcat(buf, s);
			free(s);
		}
	}else if(getcwd(buf, sizeof buf - 1) == NULL)
		strcpy(buf, "/");
	basedir = dirslash(buf, 0);
	inited = 1;
	return 1;
}

int
PHYSFS_deinit(void)
{
	if(!inited){
		lasterr = PHYSFS_ERR_NOT_INITIALIZED;
		return 0;
	}
	while(nsearch > 0){
		nsearch--;
		free(search[nsearch].dir);
		free(search[nsearch].dirs);
		free(search[nsearch].mp);
	}
	free(writedir);
	writedir = NULL;
	free(basedir);
	basedir = NULL;
	inited = 0;
	return 1;
}

int
PHYSFS_isInit(void)
{
	return inited;
}

PHYSFS_ErrorCode
PHYSFS_getLastErrorCode(void)
{
	PHYSFS_ErrorCode e;

	e = lasterr;
	lasterr = PHYSFS_ERR_OK;
	return e;
}

const char *
PHYSFS_getErrorByCode(PHYSFS_ErrorCode e)
{
	if((unsigned)e >= sizeof errs/sizeof errs[0])
		return NULL;
	return errs[e];
}

void
PHYSFS_permitSymbolicLinks(int on)
{
	(void)on;
}

const char *
PHYSFS_getBaseDir(void)
{
	return basedir;
}

const char *
PHYSFS_getWriteDir(void)
{
	return writedir;
}

int
PHYSFS_setWriteDir(const char *d)
{
	struct stat st;

	free(writedir);
	writedir = NULL;
	if(d == NULL)
		return 1;
	if(stat(d, &st) < 0 || !S_ISDIR(st.st_mode)){
		lasterr = PHYSFS_ERR_NOT_FOUND;
		return 0;
	}
	writedir = dirslash(d, 0);
	return 1;
}

int
PHYSFS_mount(const char *d, const char *mp, int append)
{
	struct stat st;
	Mount m;
	int i;

	if(d == NULL){
		lasterr = PHYSFS_ERR_INVALID_ARGUMENT;
		return 0;
	}
	if(mp == NULL)
		mp = "";
	while(*mp == '/')
		mp++;
	if(!okpath(mp))
		return 0;
	if(stat(d, &st) < 0){
		lasterr = PHYSFS_ERR_NOT_FOUND;
		return 0;
	}
	if(!S_ISDIR(st.st_mode)){
		lasterr = PHYSFS_ERR_UNSUPPORTED;	/* archives */
		return 0;
	}
	for(i = 0; i < nsearch; i++)
		if(strcmp(search[i].dir, d) == 0)
			return 1;
	if(nsearch == Npath){
		lasterr = PHYSFS_ERR_OUT_OF_MEMORY;
		return 0;
	}
	m.dir = dupstr(d);
	m.dirs = dirslash(d, 0);
	m.mp = dirslash(mp, 1);
	if(append)
		search[nsearch] = m;
	else{
		memmove(search+1, search, nsearch*sizeof search[0]);
		search[0] = m;
	}
	nsearch++;
	return 1;
}

int
PHYSFS_unmount(const char *d)
{
	int i;

	for(i = 0; i < nsearch; i++)
		if(strcmp(search[i].dir, d) == 0){
			free(search[i].dir);
			free(search[i].dirs);
			free(search[i].mp);
			nsearch--;
			memmove(search+i, search+i+1, (nsearch-i)*sizeof search[0]);
			return 1;
		}
	lasterr = PHYSFS_ERR_NOT_MOUNTED;
	return 0;
}

char **
PHYSFS_getSearchPath(void)
{
	char **l;
	int i;

	l = malloc((nsearch+1)*sizeof l[0]);
	for(i = 0; i < nsearch; i++)
		l[i] = dupstr(search[i].dir);
	l[i] = NULL;
	return l;
}

void
PHYSFS_freeList(void *list)
{
	char **l;

	if(list == NULL)
		return;
	for(l = list; *l != NULL; l++)
		free(*l);
	free(list);
}

int
PHYSFS_mkdir(const char *p)
{
	char *f, *s, c;
	struct stat st;

	if(writedir == NULL){
		lasterr = PHYSFS_ERR_NO_WRITE_DIR;
		return 0;
	}
	if(!okpath(p))
		return 0;
	f = join(writedir, p);
	for(s = f + strlen(writedir); ; s++){
		if(*s == '/' || *s == 0){
			c = *s;
			*s = 0;
			if(stat(f, &st) < 0 && mkdir(f, 0777) < 0){
				free(f);
				lasterr = PHYSFS_ERR_IO;
				return 0;
			}
			*s = c;
			if(c == 0)
				break;
		}
	}
	free(f);
	return 1;
}

int
PHYSFS_delete(const char *p)
{
	char *f;
	int r;

	if(writedir == NULL){
		lasterr = PHYSFS_ERR_NO_WRITE_DIR;
		return 0;
	}
	if(!okpath(p))
		return 0;
	f = join(writedir, p);
	r = remove(f);	/* directories too */
	free(f);
	if(r < 0){
		lasterr = PHYSFS_ERR_IO;
		return 0;
	}
	return 1;
}

static int
cmpstr(const void *a, const void *b)
{
	return strcmp(*(char**)a, *(char**)b);
}

/* adds name to the list l of n, unless there */
static char **
addname(char **l, int *n, int *max, const char *name, size_t len)
{
	int j;

	for(j = 0; j < *n; j++)
		if(strncmp(l[j], name, len) == 0 && l[j][len] == 0)
			return l;
	if(*n+1 >= *max){
		*max *= 2;
		l = realloc(l, *max*sizeof l[0]);
	}
	l[*n] = malloc(len+1);
	memmove(l[*n], name, len);
	l[*n][len] = 0;
	(*n)++;
	return l;
}

char **
PHYSFS_enumerateFiles(const char *p)
{
	char **l, *f;
	const char *q, *e;
	DIR *d;
	struct dirent *de;
	size_t n;
	int i, nl, max;

	nl = 0;
	max = 64;
	l = malloc(max*sizeof l[0]);
	if(okpath(p)){
		while(*p == '/')
			p++;
		n = strlen(p);
		for(i = 0; i < nsearch; i++){
			/* mount points below p show as directories */
			if(search[i].mp[0] != 0 && (n == 0 || (strncmp(search[i].mp, p, n) == 0 && search[i].mp[n] == '/'))){
				q = search[i].mp + (n == 0 ? 0 : n+1);
				e = strchr(q, '/');
				if(e != NULL && e > q)
					l = addname(l, &nl, &max, q, e-q);
			}
			if((f = inmount(&search[i], p)) == NULL)
				continue;
			d = opendir(f);
			free(f);
			if(d == NULL)
				continue;
			while((de = readdir(d)) != NULL){
				if(strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0)
					continue;
				l = addname(l, &nl, &max, de->d_name, strlen(de->d_name));
			}
			closedir(d);
		}
	}
	qsort(l, nl, sizeof l[0], cmpstr);
	l[nl] = NULL;
	return l;
}

int
PHYSFS_exists(const char *p)
{
	struct stat st;

	return find(p, &st, NULL) >= 0 || abovemount(p);
}

int
PHYSFS_stat(const char *p, PHYSFS_Stat *s)
{
	struct stat st;

	memset(s, 0, sizeof *s);
	if(find(p, &st, NULL) < 0){
		if(!abovemount(p))
			return 0;
		lasterr = PHYSFS_ERR_OK;
		s->filesize = 0;
		s->modtime = s->createtime = s->accesstime = -1;
		s->filetype = PHYSFS_FILETYPE_DIRECTORY;
		s->readonly = 1;
		return 1;
	}
	s->filesize = S_ISDIR(st.st_mode) ? 0 : st.st_size;
	s->modtime = st.st_mtime;
	s->createtime = st.st_mtime;
	s->accesstime = st.st_atime;
	s->filetype = S_ISDIR(st.st_mode) ? PHYSFS_FILETYPE_DIRECTORY : PHYSFS_FILETYPE_REGULAR;
	s->readonly = 1;
	return 1;
}

/*
 * the open files: PhysicsFS refuses to close a handle it has not
 * open, and the game closes some twice (CInputStreamBuffer's close,
 * then its destructor's)
 */
typedef struct Open Open;
struct Open
{
	PHYSFS_File	f;
	Open	*next;
};
static Open	*opens;

static PHYSFS_File *
wrap(FILE *fp)
{
	Open *o;

	if(fp == NULL){
		lasterr = PHYSFS_ERR_IO;
		return NULL;
	}
	o = malloc(sizeof *o);
	o->f.opaque = fp;
	o->next = opens;
	opens = o;
	return &o->f;
}

/* take f from the open files: 0 if it was not one */
static int
unwrap(PHYSFS_File *f)
{
	Open **l;

	for(l = &opens; *l != NULL; l = &(*l)->next)
		if(&(*l)->f == f){
			*l = (*l)->next;
			return 1;
		}
	return 0;
}

static PHYSFS_File *
openw(const char *p, const char *mode)
{
	char *f;
	FILE *fp;

	if(writedir == NULL){
		lasterr = PHYSFS_ERR_NO_WRITE_DIR;
		return NULL;
	}
	if(!okpath(p))
		return NULL;
	f = join(writedir, p);
	fp = fopen(f, mode);
	free(f);
	return wrap(fp);
}

PHYSFS_File *
PHYSFS_openWrite(const char *p)
{
	return openw(p, "wb");
}

PHYSFS_File *
PHYSFS_openAppend(const char *p)
{
	return openw(p, "ab");
}

PHYSFS_File *
PHYSFS_openRead(const char *p)
{
	struct stat st;
	char *f;
	FILE *fp;

	if(find(p, &st, &f) < 0)
		return NULL;
	if(S_ISDIR(st.st_mode)){
		free(f);
		lasterr = PHYSFS_ERR_NOT_A_FILE;
		return NULL;
	}
	fp = fopen(f, "rb");
	free(f);
	return wrap(fp);
}

int
PHYSFS_close(PHYSFS_File *f)
{
	int r;

	if(!unwrap(f)){
		lasterr = PHYSFS_ERR_INVALID_ARGUMENT;
		return 0;
	}
	r = fclose(f->opaque);
	free(f);	/* f is its Open's first member */
	if(r != 0){
		lasterr = PHYSFS_ERR_IO;
		return 0;
	}
	return 1;
}

PHYSFS_sint64
PHYSFS_readBytes(PHYSFS_File *f, void *buf, PHYSFS_uint64 len)
{
	size_t n;

	n = fread(buf, 1, len, f->opaque);
	if(n < len && ferror((FILE*)f->opaque)){
		lasterr = PHYSFS_ERR_IO;
		if(n == 0)
			return -1;
	}
	return n;
}

PHYSFS_sint64
PHYSFS_writeBytes(PHYSFS_File *f, const void *buf, PHYSFS_uint64 len)
{
	size_t n;

	n = fwrite(buf, 1, len, f->opaque);
	if(n < len){
		lasterr = PHYSFS_ERR_IO;
		if(n == 0)
			return -1;
	}
	return n;
}

int
PHYSFS_eof(PHYSFS_File *f)
{
	FILE *fp;
	int c;

	fp = f->opaque;
	if(feof(fp))
		return 1;
	c = getc(fp);
	if(c == EOF)
		return 1;
	ungetc(c, fp);
	return 0;
}

PHYSFS_sint64
PHYSFS_tell(PHYSFS_File *f)
{
	return ftello(f->opaque);
}

int
PHYSFS_seek(PHYSFS_File *f, PHYSFS_uint64 off)
{
	if(fseeko(f->opaque, (off_t)off, SEEK_SET) != 0){
		lasterr = PHYSFS_ERR_IO;
		return 0;
	}
	return 1;
}

PHYSFS_sint64
PHYSFS_fileLength(PHYSFS_File *f)
{
	struct stat st;

	if(fstat(fileno((FILE*)f->opaque), &st) < 0)
		return -1;
	return st.st_size;
}

int
PHYSFS_flush(PHYSFS_File *f)
{
	return fflush(f->opaque) == 0;
}
