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

The translation can run on Plan 9 itself too, with a cpfe built for
Plan 9: mk in this directory then takes its paths from conf/plan9,
and native/ builds as above.  Not yet tried end to end.  What it
expects, besides this checkout in $home/src/colobot9:

- edg9 in $home/src/edg9, set up as its README's "Building on
  Plan 9" says: a cpfe in $home/bin/$objtype/cpfe (copied from
  elsewhere on a small machine: building one takes about 3 GB, more
  than a 9front laptop with 2 GB has; such a laptop runs one copied
  from a 9front VM, built from edg9 804d916, which gives the host's
  C for all of CBot), EDG's tree in $home/src/edg,
  libc++'s patched headers in $home/lib/libcxx17, and its runtime and
  libc++'s sources translated (mk dupok=1; cd libcxx; mk dupok=1 src).
- The compilers, loader and ar of branch dupok of the 9front fork,
  and branch ld-subnormal (CBotFileUtils_test has a float below
  FLT_MIN): bound over the system's, or a system kept on the fork's
  branch colobot, which merges both and draw3d's drivers into front.
- For the game: draw3d's minigl in $home/src/draw3d/minigl, sdl9
  installed, FreeType in /sys/src/freetype, and glm and
  nlohmann/json in $home/lib/colobot-third (public, git/clone over
  https with webfs running).

Then:

	mk; cd native; mk; mk test
