# Colobot on Plan 9

Colobot is C++, and the Plan 9 compilers are C compilers, so the C++
goes through EDG's C-generating front end (cpfe, built and patched by
the edg9 repository) on a Linux host and the C it puts out is compiled
by 6c on Plan 9.  Graphics go through minigl (draw3d), a GL 1.1 subset
over devdraw's triangles.

Host (Linux, plan9port mk), in this directory:

	mk EDG9=... EDG=... NINE=... LIBCXX=...	# CBot and its tests
	mk game ... HOSTINC='...'		# the game

The C lands in out/$objtype.  edg9 must have translated its runtime
(mk dupok=1) and libc++'s sources (cd libcxx; mk dupok=1 src) for the
same $objtype.

Plan 9, in native/:

	mk EDG9=/path/to/edg9; mk test	# links and runs CBot's tests

test/ has a small stand-in for googletest, with the parts CBot's
tests use; include/ has the headers that Plan 9 lacks (libintl.h:
no translations; getopt.h; posix.h, put in front of every file) and
the ones CMake would make (common/config.h, common/version.h).

Not done yet: the game's SDL, PNG, sndfile and OpenAL parts and
common/system on Plan 9.  Until then `mk game` takes the host's
headers for those through HOSTINC, as a compile check: all 200 files
translate and compile with 6c.
