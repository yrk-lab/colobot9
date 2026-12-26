/*
 * The start of the game built by clang: sdl9 needs a libthread program,
 * whose main is libthread's, so main.cpp's is compiled as colobotmain
 * (-Dmain=colobotmain).  With edg9, its edg.threadmain does this.
 */
#include <u.h>
#include <libc.h>
#include <thread.h>

extern int colobotmain(int, char**);
extern int fflush(void*);

int mainstacksize = 16*1024*1024;

void
threadmain(int argc, char *argv[])
{
	int status;

	argv0 = argv[0];
	status = colobotmain(argc, argv);
	fflush(nil);
	threadexitsall(status == 0 ? nil : "error");
}
