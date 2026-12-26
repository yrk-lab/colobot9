# cxx=edg: compiles the C that ../mkfile translates into ../out/$objtype
# with the native compiler, and links it with edg9's runtime and libc++
# objects.  C that isn't there yet is translated first, by ../mkfile;
# C that is there is taken as it is (cd ..; mk; mk game renews it).
# edg9 needs: plan9/librt.a$O and edg.main.$O (cd plan9; mk), and
# libc++'s sources compiled (cd libcxx/plan9; mk dupok=1 ...).
# CBot's stringstreams and the tests' cout also need libc++'s ios,
# ios.instantiations, locale and iostream translated into that
# directory, with std::__throw_bad_alloc and nl_langinfo, which
# edg9's runtime does not give yet.

TESTPROG=$O.cbottest
PROG=$O.colobot

CFLAGS=-FVw
# intptr for a u.h that lacks it (the 4th edition's has only uintptr;
# 32-bit, as its targets are): npe's headers use it
CFLAGS=$CFLAGS `{grep -s '[ 	]intptr;' /$objtype/include/u.h || echo '-Dintptr=long'}
EDG9=$home/src/edg9
CXX9=$home/src/cxx9
RT=$EDG9/plan9
LIBCXX=$EDG9/libcxx/out/$objtype/src
OUT=../out/$objtype

<../files.mk

CBOTO=${CBOT:%=$OUT/CBot/%.$O} ${COMMON:%=$OUT/common/%.$O}
TESTO=${TESTS:%=$OUT/test/%.$O} $OUT/test/main.$O $OUT/test/gtest.$O
GAMEO=${GAME:%=$OUT/game/%.$O} $OUT/game/main.$O ${GLUE:%=$OUT/game/plan9/%.$O}
# COMDAT functions under #pragma dupok: objects, not an archive
# (edg9's libcxx.a$O works too with an ar that knows DUPOK: branch
# dupok of the 9front and plan9f forks, edg9 doc/system.md)
LIBO=`{ls $LIBCXX/*.c $LIBCXX/*/*.c | sed 's/\.c$/.'$O'/'}

$OUT/%.c:D:
	cd ..
	mk 'objtype='$objtype 'EDG9='$EDG9 'CXX9='$CXX9 'MINIGL='$MINIGL 'SDLINC='$SDLINC out/$objtype/$stem.c

$OUT/%.$O: $OUT/%.c
	$CC $CFLAGS -o $target $prereq

$LIBCXX/%.$O: $LIBCXX/%.c
	$CC $CFLAGS -o $target $prereq

cbottest.ctors.$O: $CBOTO $TESTO $LIBO
	rc $RT/munch $prereq >cbottest.ctors.c
	$CC $CFLAGS cbottest.ctors.c

$RT/librt.a$O $RT/edg.main.$O $RT/edg.threadmain.$O:
	cd $RT
	mk 'CXX9='$CXX9 `{basename $target}

# libc++'s objects first: the loader takes a dupok definition after a
# plain one, not a plain one after a dupok one, and functional.cpp
# defines bad_function_call's destructors that <functional> also has
# inline
$O.cbottest: $RT/edg.main.$O $LIBO $CBOTO $TESTO cbottest.ctors.$O $RT/librt.a$O
	$LD $LDFLAGS -o $target $prereq

# The game: ../game.mk's C, the glue in ../physfs, ../sndfile and
# ../openal, sdl9 (installed: its libraries and SDLINC), minigl and
# FreeType's libfreetype (builds/plan9).  It is a libthread program,
# as sdl9 needs: edg9's edg.threadmain, not edg.main.
# physfs.c and al.c use cxx9's C library, as the game does;
# sndfile.c (stb_vorbis) wants npe's stdint.h and no stdio
GLUEO=physfs.$O al.$O sndfile.$O

physfs.$O: ../physfs/physfs.c
	$CC $CFLAGS -p -I$CXX9/edg/include -I$CXX9/include -I../physfs -o $target $prereq

# SDL.h takes the C library that is already there
al.$O: ../openal/al.c
	$CC $CFLAGS -p -D__EDG9_STDLIB_H -I$CXX9/edg/include -I$CXX9/include -I$SDLINC -I../openal -o $target $prereq

sndfile.$O: ../sndfile/sndfile.c
	$CC $CFLAGS -p -I/sys/include/npe -I../sndfile -D__plan9__ -D__$objtype^__ -o $target $prereq

# the game runs CBot, and common/stringutils is CBot's
colobot.ctors.$O: $GAMEO $CBOTO $LIBO
	rc $RT/munch $prereq >colobot.ctors.c
	$CC $CFLAGS colobot.ctors.c

$O.colobot: $RT/edg.threadmain.$O $LIBO $GAMEO $CBOTO $GLUEO colobot.ctors.$O $RT/librt.a$O
	$LD $LDFLAGS -o $target $prereq $GAMELIBS

clean:V:
	rm -f *.[$OS] [$OS].cbottest [$OS].colobot *.ctors.c
	rm -f $OUT/*/*.[$OS] $OUT/*/*/*.[$OS] $OUT/*/*/*/*.[$OS] $OUT/*/*/*/*/*.[$OS]
