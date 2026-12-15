# Colobot on Plan 9

Colobot is C++, and the Plan 9 compilers are C compilers, so the C++
goes through EDG's C-generating front end (cpfe, built and patched by
the edg9 repository) on a Linux host and the C it puts out is compiled
by 6c on Plan 9.  Graphics go through minigl (draw3d), a GL 1.1 subset
over devdraw's triangles.

Host (Linux, plan9port mk), in this directory:

	mk			# CBot and its tests
	mk game		# the game

conf/unix says where edg9, EDG and its cpfe, the 9front headers,
libc++'s headers, minigl, sdl9's SDL2 headers (SDLINC) and a
directory with glm and nlohmann (THIRD) are; any of them can also be
given on mk's command line.

The C lands in out/$objtype.  edg9 must have translated its runtime
(mk dupok=1) and libc++'s sources (cd libcxx; mk dupok=1 src) for the
same $objtype.

Plan 9, in native/:

	mk; mk test	# links and runs CBot's tests ($home/src/edg9)
	mk game		# links the game, 6.colobot

test/ has a small stand-in for googletest, with the parts CBot's
tests use; include/ has the headers that Plan 9 lacks (libintl.h:
no translations; getopt.h; posix.h, put in front of every file) and
the ones CMake would make (common/config.h, common/version.h).

The game takes common/system/system_plan9 (saves in
$home/lib/colobot, opens paths and links with the plumber) and
common/image_png_sdl (PNG through SDL_image) in place of the Linux
and libpng versions, and these, built by native/mkfile:

- sdl9 (npe's fork: SDL2, SDL_image with PNG, SDL_ttf over FreeType),
  installed; FreeType's builds/plan9 tree in /sys/src/freetype.
- physfs/: the part of PhysicsFS 3 the game uses, over plain
  directories.
- sndfile/: libsndfile's reading of WAV and Ogg Vorbis (stb_vorbis).
- openal/: the part of OpenAL the game uses, mixed in SDL's audio
  callback (from warzone9, with distance models and pitch).
- getopt.cpp and posix.cpp: getopt_long_only and putenv("N=v").

## Building on Plan 9

Everything, the translation included, runs on 9front itself with a
cpfe built for Plan 9: mk in this directory takes its paths from
conf/plan9 there, and native/ builds as above.  It was done this way
on a 9front laptop (amd64, 2 cores, one mk job at a time) with the
cpfe that edg9 had built of itself there (edg9's doc/native.md).
The commands are rc; mk's arguments with an = in them are quoted.

### What it needs

- The compilers, loader and ar of branch dupok of the 9front fork,
  and branch ld-subnormal (CBotFileUtils_test has a float below
  FLT_MIN): bound over the system's, or a system on a branch of the
  fork that merges both (colobot, riva-colobot).
- edg9 in $home/src/edg9, set up as its doc/native.md says: a cpfe
  in $home/bin/$objtype/cpfe, EDG's sources in $home/src/edg,
  libc++'s patched headers in $home/lib/libcxx17, and its runtime
  and libc++'s sources translated (mk 'dupok=1'; cd libcxx;
  mk 'dupok=1' src).
- This checkout in $home/src/colobot9, and for the game its data
  submodule in data/ (colobot-data; a tarball from GitHub unpacked
  there will do).
- For the game:
  - FreeType 2.15 or later, which has a Plan 9 mkfile: unpack it
    anywhere and run mk there; give its directory as FREETYPE
    (default /sys/src/freetype).
  - sdl9 (npe's fork, with SDL2, SDL_image and SDL_ttf): mk install
    in its checkout, then in libnpe_sdl2_ttf mk 'FREETYPE=...'
    install.  This puts the headers in /sys/include/npe and the
    libraries in /$objtype/lib.
  - draw3d's minigl: mk in its minigl directory; give the directory
    as MINIGL (default $home/src/draw3d/minigl).
  - glm and nlohmann/json headers in $home/lib/colobot-third (glm/
    and nlohmann/ side by side), with glm.diff applied to glm:

	cd $home/lib/colobot-third
	patch -p1 $home/src/colobot9/plan9/glm.diff

    glm needs it: 6c pads every struct and union to 8 bytes on
    amd64, which glm's union per component would turn into a vec4
    of 32 bytes.  nlohmann/json is the json submodule's
    include/nlohmann.

### Steps

edg9's runtime for the game, a libthread program:

	cd $home/src/edg9/plan9
	mk librt.a6 rt.main.6 librtthread.a6 rt.threadmain.6

CBot and its tests:

	cd $home/src/colobot9/plan9
	mk			# CBot's C, about 7 minutes
	cd native
	mk; mk test		# 175 tests, 0 failed

The game:

	cd ..
	mk 'MINIGL=...' game		# the game's C, 203 units
	cd native
	mk 'MINIGL=...' 'FREETYPE=...' game	# 6.colobot

The game's C took about 28 minutes (a quarter of it with one mk job,
the rest with two, NPROC=2; a unit takes 10 to 20 seconds), and
compiling and linking it one more.

### Installing

	mk 'MINIGL=...' 'FREETYPE=...' install

puts 6.colobot in $home/bin/$objtype/colobot, the data, laid out as
colobot-data's CMake install does without translations and music
(../datainst.rc), in $home/lib/colobot/data, and ../colobot.rc in
$home/bin/rc/colobot.  That runs the game in a new window of the rio
(or riva) it is started in, 640x480 unless -resolution says
otherwise; saved games and settings go to $home/lib/colobot.
BIN puts the game elsewhere, the wrapper and the data staying in the
home:

	mk 'MINIGL=...' 'FREETYPE=...' 'BIN=/'$objtype/bin/games install
