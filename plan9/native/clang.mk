# cxx=clang: compiles the C++ itself with clang, whose
# x86_64-unknown-plan9-kencc objects link with 6l beside 6c's
# (llvm-project's plan9/interop.md).  Nothing is translated and edg9
# isn't needed; the C++ library and runtime are clang's.  glm and
# nlohmann are in THIRD, glm with or without glm.diff.  Headers are not
# tracked: mk 'cxx=clang' clean after changing one.

TESTPROG=$O.cbottest.clang
PROG=$O.colobot.clang
B=../out/$objtype.clang
THIRD=$home/lib/colobot-third
OPT=-O2

<../files.mk

TARGET='--target=x86_64-unknown-plan9-kencc'
CXXFLAGS=$TARGET '-std=c++20' $OPT -w\
	-include u.h -include ../include/posix.h\
	'-DTEST_VIRTUAL='\
	-I../include -I../test -I$MINIGL\
	-I../../colobot-base/src\
	-I../../colobot-common/src\
	-I../../CBot/src\
	-I../../lib/localename\
	-isystem $SDLINC\
	-isystem ../physfs -isystem ../sndfile -isystem ../openal/AL\
	-isystem $THIRD
CFLAGS=$TARGET $OPT -w
# the C headers of clang's libc++, as the game has them
CLIB=-isystem /sys/include/clang/kencc-c++/c

CBOTO=${CBOT:%=$B/cbot/%.$O} ${COMMON:%=$B/common/%.$O}
TESTO=${TESTS:%=$B/test/%.$O} $B/glue/main.$O $B/glue/gtest.$O
GAMEO=${GAME:%=$B/game/%.$O} $B/main.$O\
	$B/plan9/getopt.$O $B/plan9/posix.$O\
	$B/c/threadmain.$O $B/c/physfs.$O $B/c/al.$O $B/c/sndfile.$O

# all of them at once, as two mkdir -p can trip over each other
$B/dirs:
	mkdir -p `{echo $CBOTO $TESTO $GAMEO | tr ' ' '\012' | sed 's;/[^/]*$;;' | sort -u}
	touch $target

$TESTPROG: $CBOTO $TESTO
	c++l -o $target $prereq

$PROG: $GAMEO $CBOTO
	c++l -o $target $prereq $GAMELIBS

$B/cbot/%.$O: ../../CBot/src/CBot/%.cpp $B/dirs
	clang++ $CXXFLAGS -c -o $target ../../CBot/src/CBot/$stem.cpp

$B/common/%.$O: ../../colobot-common/src/common/%.cpp $B/dirs
	clang++ $CXXFLAGS -c -o $target ../../colobot-common/src/common/$stem.cpp

$B/test/%.$O: ../../test/src/CBot/%.cpp $B/dirs
	clang++ $CXXFLAGS -c -o $target ../../test/src/CBot/$stem.cpp

$B/glue/%.$O: ../test/%.cpp $B/dirs
	clang++ $CXXFLAGS -c -o $target ../test/$stem.cpp

$B/plan9/%.$O: ../%.cpp $B/dirs
	clang++ $CXXFLAGS -c -o $target ../$stem.cpp

$B/game/%.$O: ../../colobot-base/src/%.cpp $B/dirs
	clang++ $CXXFLAGS -c -o $target ../../colobot-base/src/$stem.cpp

# main is libthread's: ../threadmain.c calls this one
$B/main.$O: ../../colobot-app/src/main.cpp $B/dirs
	clang++ $CXXFLAGS '-Dmain=colobotmain' -c -o $target ../../colobot-app/src/main.cpp

$B/c/threadmain.$O: ../threadmain.c $B/dirs
	clang $CFLAGS -c -o $target ../threadmain.c

$B/c/physfs.$O: ../physfs/physfs.c $B/dirs
	clang $CFLAGS $CLIB -I../physfs -c -o $target ../physfs/physfs.c

# as with edg9, SDL.h takes the C library that is already there
$B/c/al.$O: ../openal/al.c $B/dirs
	clang $CFLAGS $CLIB -D__EDG9_STDLIB_H -I$SDLINC -I../openal -c -o $target ../openal/al.c

$B/c/sndfile.$O: ../sndfile/sndfile.c $B/dirs
	clang $CFLAGS -I/sys/include/npe -I../sndfile -D__amd64__ -c -o $target ../sndfile/sndfile.c

clean:V:
	rm -rf $B [$OS].colobot.clang [$OS].cbottest.clang
