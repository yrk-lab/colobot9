# Colobot on Plan 9

Colobot is C++, and the Plan 9 compilers are C compilers, so the C++
goes through EDG's C-generating front end (cpfe, built and patched by
the edg9 repository) on a Linux host and the C it puts out is compiled
by 6c on Plan 9.  Graphics go through minigl (draw3d), a GL 1.1 subset
over devdraw's triangles.

Host (Linux, plan9port mk), in this directory:

	mk			# CBot and its tests
	mk game HOSTINC='...'	# the game

conf/unix says where edg9, EDG and its cpfe, the 9front headers,
libc++'s headers and minigl are; any of EDG9, EDG, CPFE, NINE, LIBCXX
and MINIGL can also be given on mk's command line.

The C lands in out/$objtype.  edg9 must have translated its runtime
(mk dupok=1) and libc++'s sources (cd libcxx; mk dupok=1 src) for the
same $objtype.

Plan 9, in native/:

	mk; mk test	# links and runs CBot's tests ($home/src/edg9)

test/ has a small stand-in for googletest, with the parts CBot's
tests use; include/ has the headers that Plan 9 lacks (libintl.h:
no translations; getopt.h; posix.h, put in front of every file) and
the ones CMake would make (common/config.h, common/version.h).

Not done yet: the game's SDL, PNG, sndfile and OpenAL parts and
common/system on Plan 9.  Until then `mk game` takes the host's
headers for those through HOSTINC, as a compile check: all 200 files
translate and compile with 6c.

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
- For the game: draw3d's minigl in $home/src/draw3d/minigl, and glm
  and nlohmann/json (public, git/clone over https with webfs running;
  git9 has no submodules, so lib/json is cloned into place by hand).
  The game's SDL, PNG, sndfile and OpenAL parts are not ported yet.

Then:

	mk; cd native; mk; mk test
