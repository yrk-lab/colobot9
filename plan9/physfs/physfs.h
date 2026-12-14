/*
 * The part of PhysicsFS 3 that Colobot uses, over plain directories
 * (no archives), in POSIX C over edg9's C library (physfs.c).
 */
#ifndef PHYSFS_H
#define PHYSFS_H

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned char	PHYSFS_uint8;
typedef signed char	PHYSFS_sint8;
typedef unsigned short	PHYSFS_uint16;
typedef signed short	PHYSFS_sint16;
typedef unsigned int	PHYSFS_uint32;
typedef signed int	PHYSFS_sint32;
typedef unsigned long long	PHYSFS_uint64;
typedef signed long long	PHYSFS_sint64;

typedef struct PHYSFS_File
{
	void	*opaque;
} PHYSFS_File;
typedef PHYSFS_File PHYSFS_file;

typedef enum PHYSFS_FileType
{
	PHYSFS_FILETYPE_REGULAR,
	PHYSFS_FILETYPE_DIRECTORY,
	PHYSFS_FILETYPE_SYMLINK,
	PHYSFS_FILETYPE_OTHER
} PHYSFS_FileType;

typedef struct PHYSFS_Stat
{
	PHYSFS_sint64	filesize;
	PHYSFS_sint64	modtime;
	PHYSFS_sint64	createtime;
	PHYSFS_sint64	accesstime;
	PHYSFS_FileType	filetype;
	int	readonly;
} PHYSFS_Stat;

typedef enum PHYSFS_ErrorCode
{
	PHYSFS_ERR_OK,
	PHYSFS_ERR_OTHER_ERROR,
	PHYSFS_ERR_OUT_OF_MEMORY,
	PHYSFS_ERR_NOT_INITIALIZED,
	PHYSFS_ERR_IS_INITIALIZED,
	PHYSFS_ERR_ARGV0_IS_NULL,
	PHYSFS_ERR_UNSUPPORTED,
	PHYSFS_ERR_PAST_EOF,
	PHYSFS_ERR_FILES_STILL_OPEN,
	PHYSFS_ERR_INVALID_ARGUMENT,
	PHYSFS_ERR_NOT_MOUNTED,
	PHYSFS_ERR_NOT_FOUND,
	PHYSFS_ERR_SYMLINK_FORBIDDEN,
	PHYSFS_ERR_NO_WRITE_DIR,
	PHYSFS_ERR_OPEN_FOR_READING,
	PHYSFS_ERR_OPEN_FOR_WRITING,
	PHYSFS_ERR_NOT_A_FILE,
	PHYSFS_ERR_READ_ONLY,
	PHYSFS_ERR_CORRUPT,
	PHYSFS_ERR_SYMLINK_LOOP,
	PHYSFS_ERR_IO,
	PHYSFS_ERR_PERMISSION,
	PHYSFS_ERR_NO_SPACE,
	PHYSFS_ERR_BAD_FILENAME,
	PHYSFS_ERR_BUSY,
	PHYSFS_ERR_DIR_NOT_EMPTY,
	PHYSFS_ERR_OS_ERROR,
	PHYSFS_ERR_DUPLICATE,
	PHYSFS_ERR_BAD_PASSWORD,
	PHYSFS_ERR_APP_CALLBACK
} PHYSFS_ErrorCode;

int	PHYSFS_init(const char*);
int	PHYSFS_deinit(void);
int	PHYSFS_isInit(void);
PHYSFS_ErrorCode	PHYSFS_getLastErrorCode(void);
const char	*PHYSFS_getErrorByCode(PHYSFS_ErrorCode);
void	PHYSFS_permitSymbolicLinks(int);
const char	*PHYSFS_getBaseDir(void);
const char	*PHYSFS_getWriteDir(void);
int	PHYSFS_setWriteDir(const char*);
int	PHYSFS_mount(const char *dir, const char *mountpoint, int append);
int	PHYSFS_unmount(const char *dir);
char	**PHYSFS_getSearchPath(void);
void	PHYSFS_freeList(void*);
int	PHYSFS_mkdir(const char*);
int	PHYSFS_delete(const char*);
char	**PHYSFS_enumerateFiles(const char*);
int	PHYSFS_exists(const char*);
int	PHYSFS_stat(const char*, PHYSFS_Stat*);
PHYSFS_File	*PHYSFS_openWrite(const char*);
PHYSFS_File	*PHYSFS_openAppend(const char*);
PHYSFS_File	*PHYSFS_openRead(const char*);
int	PHYSFS_close(PHYSFS_File*);
PHYSFS_sint64	PHYSFS_readBytes(PHYSFS_File*, void*, PHYSFS_uint64);
PHYSFS_sint64	PHYSFS_writeBytes(PHYSFS_File*, const void*, PHYSFS_uint64);
int	PHYSFS_eof(PHYSFS_File*);
PHYSFS_sint64	PHYSFS_tell(PHYSFS_File*);
int	PHYSFS_seek(PHYSFS_File*, PHYSFS_uint64);
PHYSFS_sint64	PHYSFS_fileLength(PHYSFS_File*);
int	PHYSFS_flush(PHYSFS_File*);

#ifdef __cplusplus
}
#endif

#endif
