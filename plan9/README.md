# Colobot on Plan 9

Colobot is C++.  On amd64 native/ compiles it with clang (dist/pull
clang), whose objects 6l links with the Plan 9 C ones.  Elsewhere,
and with mk 'cxx=edg', the C++ goes through EDG's C-generating front
end (cpfe, built and patched by the edg9 repository) and the C it puts
out is compiled by the Plan 9 C compiler; the translation runs on a
Linux host or on 9front itself.
Graphics go through minigl (draw3d), a GL 1.1 subset over devdraw's
triangles, which a GPU driver of draw3d's can draw.

## What runs

On 9front (amd64), in a rio or riva window:

- The menus, missions, exercises and free game; CBot programs are
  compiled and run (CBot's 175 tests pass).
- Saved games, player profiles and settings, in $home/lib/colobot.
- Sound effects, and music once it is installed (mk music, below).
- The game is drawn at its window's size and lays itself out again
  when the window is resized; it quits when the window is deleted.
- colobot, typed in a rio or riva window, runs the game in it at its
  size; the game's log goes to $home/lib/colobot/log.
- With $mgstats=n, minigl prints every n frames the frame time, the
  triangles and devdraw's 'T' calls per frame; with $mgops set too,
  the calls and vertices of each draw op.

It has been played on an Intel 945GM (GMA 950) laptop with draw3d's
driver, and run in QEMU on memdraw and on virtio-gpu.

## Known gaps

- The minimap's green view cone needs a multiply draw op that devdraw
  does not have; it is not drawn.
- Terrain shadow maps are off, and there is no anti-aliasing.
- Only the C locale: the game is in English, with no translations.
- mk music cannot download the music on 9front (TLS 1.3, see Music).
- std::exception_ptr is always empty (edg9's runtime).
- On memdraw, the first frame after a resize takes a few seconds in a
  mission.
- 6c pads every struct and union to 8 bytes on amd64, and the
  translated C keeps that layout; glm needs glm.diff for it (below).

## Building on Linux

With plan9port's mk, in this directory:

	mk			# CBot and its tests
	mk game		# the game

conf/unix says where edg9, cxx9 (its C headers and runtime), EDG and
its cpfe, the 9front headers, libc++'s headers, minigl, sdl9's SDL2
headers (SDLINC) and a directory with glm and nlohmann (THIRD) are;
any of them can also be given on mk's command line.

The C lands in out/$objtype.  edg9 must have translated its runtime
(mk dupok=1) and libc++'s sources (cd libcxx; mk dupok=1 src) for the
same $objtype.  Then on Plan 9, with this tree there, in native/
(cxx=edg is needed on amd64 only, where clang is the default):

	mk 'cxx=edg'; mk 'cxx=edg' test	# CBot's tests ($home/src/edg9)
	mk 'cxx=edg' game		# links the game, 6.colobot

and install as below.

test/ has a small stand-in for googletest, with the parts CBot's
tests use; include/ has the headers that Plan 9 lacks (libintl.h:
no translations; getopt.h; posix.h, put in front of every file) and
the ones CMake would make (common/config.h, common/version.h).

The game takes common/system/system_plan9 (the window's size, the
data, settings, saves and log in $home/lib/colobot, opens paths and
links with the plumber) and
common/image_png_sdl (PNG through SDL_image) in place of the Linux
and libpng versions, and these:

- sdl9 (npe's fork), installed: SDL2, SDL_image with PNG, SDL_ttf
  over FreeType, and the parts of PhysicsFS 3 (over plain
  directories), libsndfile (WAV and Ogg Vorbis) and OpenAL that the
  game uses.
- getopt.cpp and posix.cpp: getopt_long_only and putenv("N=v").

## Building on Plan 9

Everything, the translation included, runs on 9front itself with a
cpfe built for Plan 9: mk in this directory takes its paths from
conf/plan9 there, and native/ builds as above.  It was done this way
on a 9front laptop (amd64, 2 cores, one or two mk jobs) with the cpfe
that edg9 had built of itself there (edg9's doc/native.md).  The
commands are rc; mk's arguments with an = in them are quoted.

### What it needs

- The compilers, loader and ar of branch dupok of the 9front fork,
  and branch ld-subnormal (CBotFileUtils_test has a float below
  FLT_MIN): bound over the system's, or a system on a branch of the
  fork that merges both (colobot, next).
- edg9 in $home/src/edg9, set up as its doc/native.md says: a cpfe
  in $home/bin/$objtype/cpfe, EDG's sources in $home/src/edg, cxx9
  in $home/src/cxx9, libc++ 17 in $home/src/llvm17, and its runtime
  and libc++'s sources translated (mk 'dupok=1'; cd libcxx;
  mk 'dupok=1' src).  2 GB without swap is enough.
- This checkout in $home/src/colobot9, and for the game its data
  submodule in data/ (colobot-data; a tarball from GitHub unpacked
  there will do).
- For the game:
  - FreeType 2.15 or later, which has a Plan 9 mkfile: unpack it
    in /sys/src/freetype or $home/src/freetype-2.15.0 (or another
    $home/src/freetype*) and run mk there; for a tree elsewhere, give
    its directory as FREETYPE.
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

    glm needs it: glm's union per component would make a vec4 of 32
    bytes (see Known gaps).  nlohmann/json is the json submodule's
    include/nlohmann.

### Steps

edg9's runtime, for the tests and for the game, a libthread program:

	cd $home/src/edg9/plan9
	mk librt.a6 edg.main.6 edg.threadmain.6

CBot and its tests:

	cd $home/src/colobot9/plan9
	mk			# CBot's C, about 7 minutes
	cd native
	mk 'cxx=edg'; mk 'cxx=edg' test	# 175 tests, 0 failed

mk in native translates the C that isn't there yet itself, so the two
mk's in plan9 can be left out; they are what renews the C after a
change to the C++.

The game:

	cd ..
	mk 'MINIGL=...' game		# the game's C, 203 units
	cd native
	mk 'cxx=edg' 'MINIGL=...' 'FREETYPE=...' game	# 6.colobot

The game's C took about 28 minutes (a quarter of it with one mk job,
the rest with two, NPROC=2; a unit takes 10 to 20 seconds), and
compiling and linking it one more.

### With clang, the default on amd64

On amd64 native/ compiles the C++ with clang, from llvm-project's
plan9 branch (dist/pull clang; its plan9/interop.md), with no
translation and no edg9:

	mk test		# CBot's tests
	mk 'MINIGL=...' 'FREETYPE=...' game
	mk 'MINIGL=...' 'FREETYPE=...' install

The game is 6.colobot.clang there and its objects are in
out/$objtype.clang.  mk 'cxx=edg' ... builds with edg9 instead, as
above, with its own objects.  Both need sdl9, FreeType, minigl and
THIRD as above; glm works for clang with or without glm.diff.

### On the 4th edition (9legacy), arm

The game also builds and runs on 9legacy on a Raspberry Pi 3 (arm,
1 GB).  The C++ is translated on Linux (objtype=arm, as above:
edg9's mk 'dupok=1' 'objtype=arm', in libcxx mk 'dupok=1'
'objtype=arm' src, here mk 'objtype=arm' and mk 'objtype=arm'
game) and out/arm copied over; native/ then builds as on 9front.

- The compilers: 5c, 5l and ar of branch arm-toolchain of the
  9legacy fork, installed as the system's.  Besides dupok it has
  four fixes the game needs: cc's vlong cast to void (libc++'s
  atomics), a float truth test compared as a float, no DIV or MOD
  made conditional (5l's call for them kept the condition on its
  first instruction only: the stack pointer ended 8 bytes off), and
  subnormal float constants in the loader.
- sdl9 from its main (with the reader for the 4th edition's
  /dev/cons, which has no /dev/kbd), FreeType and minigl build
  unchanged.

On a Raspberry Pi 3 with the VideoCore IV driver, at 640x440 and
the Lowest settings, the menu draws in about 120 ms and a mission in
about 1.5 s a frame, most of it in the kernel's draw calls.  The
textures stay well inside the 80 MB the kernel keeps for images.
There is no sound yet: the game does not open the audio device.

## Installing

In native/, after mk game:

	mk 'MINIGL=...' 'FREETYPE=...' install

puts, for the user who runs it:

- the game (6.colobot.clang, or 6.colobot with edg9) in
  $home/bin/$objtype/colobot;
- the data in $home/lib/colobot/data: colobot-data (DATA, default
  ../../data) laid out by ../datainst.rc as its CMake install does
  without translations and music;
- the music in $home/lib/colobot/data/music, by mk music (below);
  MUSIC=no leaves it out.

BIN puts the game elsewhere, the data staying in the home:

	mk 'MINIGL=...' 'FREETYPE=...' 'BIN=/'$objtype/bin/games install

### Music

The music is not in colobot-data's repository; its CMake build
downloads it.  mk music puts the 21 Ogg files (54 MB) in
$home/lib/colobot/data/music: each is copied from $DATA/music if a
CMake build downloaded it there, else downloaded from colobot.info
with hget (webfs is started if it is not running).  Files already
there are kept, so it can be run again after a download that failed.
It is ../music.rc, which takes the two directories as arguments.

colobot.info takes only TLS 1.3, which 9front's TLS does not have
yet, so on 9front the download fails and says so.  Until then, fetch
the files on another system into $DATA/music (a CMake build of the
data with MUSIC=ON does it, or, for each NAME music.rc lists,
https://colobot.info/files/music/NAME.ogg) and run mk music again.
On Linux the downloads can go straight into data/music:

	cd data/music
	for f in Intro1 Intro2 music0{02..13} Constructive \
		Humanitarian Hv2 Quite Infinite Proton Prototype; do
		curl -fLO https://colobot.info/files/music/$f.ogg
	done

### Running

In a rio or riva window:

	colobot

runs the game in that window, at its size less rio's border, unless
-resolution is given; it takes the game's other options too (for
example -runscene missions101).  It finds its data in
$home/lib/colobot/data, else in /sys/games/lib/colobot, unless
-datadir is given.  Settings and saved games go to
$home/lib/colobot/saves, and the game's output to
$home/lib/colobot/log (and its log.txt there), not over the window.
Started outside a window, it says so and exits.
