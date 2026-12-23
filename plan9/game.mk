# The game: colobot-base/src as the minigl build has it
# (cmake -DCOLOBOT_GRAPHICS=minigl), and colobot-app's main, with
# common/system/system_plan9 and common/image_png_sdl for their Linux
# and libpng versions.  SDL2, SDL_image and SDL_ttf are sdl9's
# (SDLINC); PhysicsFS, libsndfile and OpenAL are the subsets in
# physfs/, sndfile/ and openal/ (native/mkfile builds them).
MKSHELL=$PLAN9/bin/rc

# sdl9's SDL2 headers after Plan 9's, then the glue's, then THIRD:
# a directory with the header-only glm, patched by glm.diff, and
# nlohmann (json)
GAMEFLAGS=\
	--preinclude include/posix.h\
	-DTEST_VIRTUAL=\
	-D__plan9__ -D__$objtype'__'\
	--sys_include $SDLINC\
	--sys_include physfs\
	--sys_include sndfile\
	--sys_include openal/AL\
	--sys_include $THIRD\
	-Iinclude\
	-I$MINIGL\
	-I../colobot-base/src\
	-I../lib/localename\


# Plan 9 versions of POSIX calls the game makes, and what edg9's runtime
# lacks
GLUE=getopt posix exceptptr

game:V: ${GAME:%=$O/game/%.c} $O/game/main.c ${GLUE:%=$O/game/plan9/%.c}

$O/game/%.c:	../colobot-base/src/%.cpp
	mkdir -p `{echo $target | sed 's,/[^/]*$,,'}
	$CPFE $CPPFLAGS $GAMEFLAGS --gen_c_file_name $target $prereq

$O/game/main.c:	../colobot-app/src/main.cpp
	mkdir -p $O/game
	$CPFE $CPPFLAGS $GAMEFLAGS --gen_c_file_name $target $prereq

$O/game/plan9/%.c:	%.cpp
	mkdir -p $O/game/plan9
	$CPFE $CPPFLAGS $GAMEFLAGS --gen_c_file_name $target $prereq
