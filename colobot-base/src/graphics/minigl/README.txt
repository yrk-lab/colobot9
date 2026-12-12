src/graphics/minigl

The graphics device and renderers on minigl, the GL 1.1 subset over
draw3d's triangle message ('T'), from the yrk-lab/draw3d repository.

Build with
    cmake -DCOLOBOT_GRAPHICS=minigl -DMINIGL_DIR=/path/to/draw3d/minigl
after building $MINIGL_DIR/unix/libminigl.a (make in that directory).
On a POSIX host it draws with draw3d's exact reference rasterizer and
writes frames as PPM files: mgshots="frame frame ...", mgframes=N to
exit after frame N, mgstats=1 for calls and triangles per frame. Run
with SDL_VIDEODRIVER=dummy; there is no window.

What the GL 3.3 shaders do per pixel is done per vertex or in passes:
lighting per vertex (sun and sky, no specular), fog as minigl's fog,
detail textures as a second pass multiplying at equal depth, recolour
as a recoloured copy of the texture. No shadow maps, no framebuffers,
no lines or points. See doc/colobot.md in draw3d.
