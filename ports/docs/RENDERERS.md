# The renderers

The programs draw through the **native renderer** (`docs/NATIVE.md`): the game's drawing modules hand the host
commands, and `port/gpu/gpu_draw.c` makes them a frame list of passes, draws and clears. A back end draws it:

- **SDL_GPU** (`port/gpu/gpu_sdl.c`: Vulkan, Direct3D 12 or Metal), the PC's default;
- **OpenGL 3.3** (`port/gpu/gpu_gl.c`, core profile, its functions through SDL), where SDL_GPU can't be had;
- **OpenGL 1.4** (`port/gpu/gpu_gl1.c`), the MiSTer's, through the Pinedra GPU core's driver; on the PC a test
  option (`--renderer gl1`);
- **citro3d** on the 3DS (`port/ctr/ctr_gpu.c`) and **the GE** on the PSP (`port/psp/psp_gu.c`, `docs/PSP.md`);
- `--gpu-null`, which draws nothing, for timing the CPU side.

The **exact renderer's** programs (the PC and Linux packages' `exact/`) run the decomp's modules as they are: the
game's DMA goes through the host's GS (`port/gs/gs_gif.c`), and its primitives go to one of:

- **soft**: `port/gs/gs_draw.c`, the reference renderer. It draws into the host's copy of the GS's 4 MB through
  every stage the GS has. `--gs-plain` draws each pixel through the plain code, one primitive after another; the
  default adds fast paths, which give the same memory to the bit (the README lists them).
- **gpu** or **gl**: `port/gpu/gpu_gs.c`, which keeps the GS's memory on the GPU (below), and the same frame list
  and back ends.

`cfj.cfg`'s `renderer` (or `--renderer`) picks one: `gpu` or `gl` for the native program's back end, `exact` (the
exact program on SDL_GPU) or `soft`, which start the `exact` folder's program (`port/pc/pc_start.c`) with the same
`cfj.cfg`, data and saves. Without an `exact` folder the native program draws with gpu. The two renderers'
programs don't play each other over the network: the renderer is in the game's id. `gpu_driver = vulkan` or
`direct3d12` picks SDL_GPU's driver; by default Vulkan is tried first, then SDL's own choice.

## How the GPU renderers draw

On the native renderer the frame list comes from `port/native/native_gs.c`: its images are the surfaces the game's
transfers write and the copies of what it sent by handle, with no page bookkeeping (`docs/NATIVE.md`). The rest of
this section's first part is the exact renderer's.

On the exact renderer, `gs_draw.c` keeps primitives in batches, whichever renderer draws them. A batch is drawn
before anything reads or writes the GS memory it touches. With a GPU renderer (`gs_renderer`, `port/gs/gs_gpu.h`),
the batch goes to the GPU instead of the threads. It carries each primitive's decoded state (`GSSetup`), its texture
from `gs_draw.c`'s cache (decoded a 32 by 32 tile at a time, a CLUT format's as indices), and the batch's palettes.

The GS's memory stays the host's. `gpu_gs.c` keeps each frame and Z buffer the game draws into as an image of
the GPU's: a target, as wide as its buffer and 1024 rows high. It tracks state per 8 KB page:

- **Current pages.** For each page, each target either holds it current or doesn't.
- **Owner.** At most one target, the page's owner, holds the page newer than the memory.
- **Drawing.** Before a primitive draws into a page its target doesn't hold current, the page is uploaded from
  the memory. If another target owns the page, that target's copy is read back first.
- **Reads.** When something reads the memory, `gs_draw.c` has the pages' owners read back first: a texture tile
  decoded from a drawn page, a local-to-host transfer, the `--check` hash, a shot.
- **CPU writes.** Transfers that write the memory leave every target's copy of those pages out of date.

Frames and Z buffers start on page boundaries, so each page is a rectangle of a target.

**The internal resolution** (`resolution`, `gpu_gs_set_scale`): a target can be drawn N times the GS's pixels each
way, 1 to 8. GS pixel (x, y) is the target's pixel (xN, yN), whose centre falls where the GS samples that pixel. A
read-back takes just those pixels, so the memory, the game's state and the reference checks get what a 1x draw
gives: the 3x picture taken at every third pixel each way is the 1x picture to the bit (US and arcade routes; the
arcade's moving VERSUS portraits differ by up to 10 in a few edge columns, the GPU's own rounding). Pages brought up
from the memory are each pixel repeated. What the game draws from its own frames (a texture decoded from a drawn
page) is at the GS's resolution. A change of resolution reads every target back and makes it again. `auto` picks the
least that fills the window's height, so a window resize can change it. The GPU renderers' shots (`--shot`, F12) are
their own picture at the internal resolution. `--hidden` runs the PC program without showing its window or reading
the gamepads, for tests.

Each primitive becomes triangles in the target's pixels, half a pixel on, so that the GPU's pixel centres fall
where the GS samples (on the pixel's corner). A sprite becomes two triangles, flat from its last vertex. Its
state becomes a pipeline's key and the shader's constants:

- **Pipeline key:** the blend's factors, the Z test, and which channels are written.
- **Shader constants:** the texture, its wrapping and filter, the alpha test, and fog.

Consecutive primitives that share all of it are one draw. The shader (`gpu_gs.hlsl`; `gpu_gs.glsl` for OpenGL)
works out each pixel as `gs_draw.c` does, in the GS's integers:

- texels read by hand with Load, wrapped as CLAMP says;
- a CLUT format's indices looked up in the batch's palette;
- bilinear in sixteenths, with the level of detail where the filter depends on it;
- the texture function, fog and the alpha test.

The alpha test's AFAIL modes become a second draw of the failing pixels with only Z, or only the frame, or only
its RGB written. Z is a 32-bit float depth buffer, holding the GS's Z divided by the format's range.

The blend `(A - B) * C + D` maps onto the GPU's blend:

| Form | GPU blend |
|---|---|
| `C` | the source's alpha, the frame's alpha, or the constant `FIX / 128` |
| `(Cs - Cd) * C + Cd` | `Cs * C + Cd * (1 - C)` |
| `Cs * C + Cd` | added |
| `(Cs - Cd) * C` | subtracted |
| the rest | similarly (`gpu_gs.c`'s `blend_key`) |

To make that work, the frame keeps its alpha as `min(A, 128) / 128`.

The picture is copied out of the target by a small pass (the display's rectangle of it, with the FBMSK bits
cleared, below), then scaled to the window. There's no read-back. SDL_GPU wraps the copy as a texture of SDL's
renderer. OpenGL blits it to the window, turned over: its targets keep the GS's row 0 at their first row, which
is OpenGL's bottom, so the uploads, read-backs and scissors need no flipping.

The pipelines both programs' draws were seen to use (14) are made when the SDL_GPU renderer starts, in about
2 ms. One met later is made at first use and logged with its time (`gpu: pipeline ... made at vsync ...`), so a
stall from a pipeline compile shows in the log.

### Why OpenGL 3.3 and not OpenGL 1

The other port this one's front ends come from draws its OpenGL with the fixed-function pipeline of OpenGL 1.4.
That suits its hardware, whose textures and blends a fixed pipeline can express. The GS's can't be expressed
that way:

- **Palettes** are looked up per texel, from a CLUT that changes between primitives, and a bilinear filter
  mixes the looked-up colours, not the indices.
- **MODULATE** scales by 128, not 255, so 0x80 is 1.0 and a texel can brighten.
- **The alpha test** has the GS's four ways of failing.
- **The blend factors** come from the GS's alpha, where 0x80 is 1.0.

All of these need texelFetch, integers and bit operations in the shader: OpenGL 3.3's GLSL 330. OpenGL 3.3
runs on every PC GPU of the last fifteen years, and the gl renderer shares the SDL_GPU renderer's shader logic
line for line (`gpu_gs.glsl` against `gpu_gs.hlsl`).

`port/tools/gpu_shaders.sh` builds the HLSL into `gpu_gs_shaders.h`:

- DXBC with the Windows SDK's fxc, for Direct3D 12;
- SPIR-V with DXC 1.9.2609, for Vulkan.

Run it after changing the shader, and commit both.

## Checking the bookkeeping: the shadow renderer

`--gs-renderer shadow` (headless) sends the batches to a stand-in GPU inside `gs_draw.c`, which has:

- its own copy of the 4 MB, drawn into by the software renderer;
- its own copies of the textures, taken only from the tiles the cache marks fresh.

Every page it has drawn is spoilt in the host's memory until the page is read back. A read that misses a page,
an upload that misses a tile, or a palette out of place changes the picture or the hash.

On both fight routes (the US program to 2400 and the arcade to 2400), its GS hashes every 60 vertical blanks and
its shots are the same as `--gs-plain`'s. It took 316,499 tiles (US) and 528,448 (arcade), and found no textured
primitive without a kept texture.

## What the GPU draws differently

These are the expected differences. `gpu_gs_report` logs the ones a run meets at its end, with counts.

- **The blend rounds; the GS truncates.** A blended pixel can come out a step or two brighter per layer.
- **FBMSK's partial bytes.** The game draws with FBMSK 1, which keeps red's lowest bit. A GPU's write mask is
  per channel, so the GPU writes that bit. Each target remembers the bits every draw into it kept: a read-back
  takes them from the memory, and the picture's copy clears them, since they are 0 in the memory the game starts
  from and nothing writes them. What still differs: a blend reads the GPU's bit where the GS's is 0, a step of
  red at most.
- **Alpha over 128.** A source alpha over 128 blends as 128. A frame's alpha over 128 reads back as 128.
- **Blend forms with no GPU equivalent.** Where `D` is `A` or `B` but `B` isn't 0, the form is drawn nearly.
  The game doesn't use these.
- **Not drawn as the GS does:** COLCLAMP 0, PABE, DATE, dithering, partial FBMSK bytes that change between draws
  into a target, lines and points. The game uses none of these.
- **Z buffers:** a Z buffer the CPU writes isn't uploaded, and one read as memory isn't read back. A new Z target
  starts at 0, as the memory under it does when it's first made (the 70 pages each run reports). Each route also
  reads 3 Z pages back at a scene change, which come back unchanged.
- **Texture coordinates** are interpolated in floats. The shader adds a 4096th of a texel before rounding down,
  so that a coordinate which is whole in the GS's arithmetic stays whole. The game's half-texel offsets (`-1/512`)
  are kept.

## Measured

Measured with the exact renderer's programs. Shots of the PC programs on the GPU renderers, against `--gs-plain`'s
at the same vertical blanks. SDL_GPU on Vulkan, SDL_GPU on Direct3D 12 and OpenGL 3.3 (NVIDIA's driver) all give the
same shots. The counts are pixels whose largest channel difference is over 0, and over 16. Of 286,720 pixels (640 by
448).

| Route | Vertical blank | Differ | Over 16 | Most |
|---|---|---|---|---|
| US: select | 1500 | 58.1% | 0 | 6 |
| US: fight | 2140 | 5.7% | 0 | 4 |
| US: fight | 2300 | 9.8% | 0 | 4 |
| Arcade: select | 1600 | 29.4% | 0 | 13 |
| Arcade: fight | 2000 | 9.8% | 0 | 4 |
| Arcade: fight | 2400 | 10.4% | 0 | 4 |

The differing pixels are the blend's rounding; the select screens blend the most. Before the FBMSK bits were
cleared, the fights differed in about 52% of their pixels, nearly all of them by red's low bit. The shown picture
was checked against the shot at the same vertical blank: the same.

Cost, on a 16-core Ryzen 9 9950X3D2 and its GPU, in a window with vsync on, averaged over the fights' vertical
blanks 2000 to 3000:

| Renderer | US fight | Arcade fight |
|---|---|---|
| gpu (SDL_GPU, Vulkan; one thread) | 3.1 ms | 2.8 ms |
| gl (OpenGL 3.3; one thread) | 4.6 ms | 3.6 ms |
| soft, 16 threads | 4.3 ms | 4.2 ms |
| soft, 4 threads | 7.4 ms | 7.1 ms |

The times are a frame of the game and its drawing. All rows hold 60 fps. The present adds 0.3 to 0.4 ms on SDL_GPU,
under 0.1 ms on OpenGL, and about 1 ms on soft, which reads the picture out of the GS's memory and uploads it. The
GPU renderer re-uploads about 700 texture tiles a frame in the fight: the game sends its sprites' tiles each frame.

## The 3DS (citro3d)

`port/ctr/ctr_gpu.c` is the GPU layer's back end on the PICA200, through citro3d. It draws the same frame list as
the PC's back ends, with these differences of its own:

- **Paletted textures are sampled nearest.** A CLUT texture's index goes through the lighting's lookup tables
  (four 256-entry tables, one per channel), and those can't be filtered. Where the GS filters a paletted texture
  bilinearly (the select screen's portraits, the VS screen), the edges are harder. The log counts these
  primitives as "CLUT textures sampled nearest".
- **Targets are 512 rows** (`GPU_TARGET_H`), not 1024: the 3DS's VRAM is 6 MB. The game draws in the first 448.
- **The colour combiner's scales.** A modulated colour is doubled, and a product of two alphas is multiplied by
  4, so that 128 means 1 as on the GS. A sum can round a step differently from the PC.
- **Not drawn:** region clamping and repeating, fog and FBA; the bits FBMSK keeps aren't cleared.

Its shots with the exact renderer's programs, against `--gs-plain` at the same vertical blanks. The US route is the
one above, with START at 900 and 960 for the attract's movie. Measured in Azahar (software renderer).

| Route | Vertical blank | Mean difference | Pixels off by more than 8 |
|---|---|---|---|
| US: title, menus | 300 to 1200 | 0.04 to 2.4 | 0 to 8% |
| US: select | 1500 | 4.6 | 18.5% |
| US: VS screen | 1800 | 3.6 | 14.1% |
| US: fight | 2100 to 2700 | 1.1 to 1.3 | 1.8 to 2.7% |
| Arcade: select | 1500, 1800 | 2.9 to 3.0 | 10.5 to 10.6% |

The pixels over 8 are the portraits' edges, all of them from the nearest sampling.

On the exact renderer, the game streams the same few textures through its memory each frame: in a fight, about ten
256 by 256 PSMT8 transfers a frame, with 52 different contents in 100 frames. `gs_gif.c` keeps each whole transfer
of whole pages with its data and the pages it made (16 MB of them, `gs_trx_room`; 8 MB on an Old 3DS). A transfer
whose data matches a kept one, compared byte for byte, has those pages copied in instead of swizzled again.
`gs_draw.c` knows a texture by its transfer, so it decodes it once and keeps it. The GS's memory and hashes are
unchanged (`--check`: the same GS hashes, with and without `--gs-plain`).

## The MiSTer (OpenGL 1.4)

`port/gpu/gpu_gl1.c` draws the frame list with fixed-function OpenGL 1.4 and framebuffer objects, through the
Pinedra GPU core's driver.

- **Images** are power-of-two textures, their first row the GS's row 0. A Z buffer is a 24-bit renderbuffer. A
  CLUT format's indices are a paletted texture for each palette they are drawn with, so the driver looks up the
  colours and a filter works on colours. Where a driver has no palettes (a desktop's), each palette's texture is
  made from the indices.
- **CLUT images written in part.** Pinedra's driver writes a paletted texture's whole image through its palette
  again after any write into it. So a CLUT image whose indices are written in part after it's drawn with (a fight's
  sprites) holds colours, not indices, until its indices are written whole again. Draws from such an image whose
  texels all lie in one tile of it (64 or 128 square) are drawn from that tile, a texture of its own made whole
  again after a write, not from the whole image.
- **Draws** set the blend, the Z test, the channels written and the alpha test, and shade in the texture
  environment's combiners. The GS's alpha 128 is OpenGL's 1, so the combiners scale by 2 or 4 and an untextured
  draw's vertices are scaled. The vertices are window coordinates, through the driver's window-vertex extension
  where it has one. Sprites go to the driver as their four corners (quads), not as two triangles.
- **The picture.** Where the picture is shown one to one, the shown frame buffers are drawn straight into the
  window, not into textures copied out at the present.
- **What it draws differently** from the other back ends (`gpu_gl1_report` counts them):
  - region clamping and repeating, fog and FBA aren't drawn;
  - the combiners round to 8 bits at each step, so a colour or alpha can be 1 off;
  - a reverse-subtracting blend keeps the frame's alpha, and where the driver can't keep the blend's alpha factors
    apart (the MiSTer's), a blend blends the alpha too;
  - the bits FBMSK keeps aren't cleared in the picture;
  - where the GPU keeps no Z buffer across framebuffers (the MiSTer's tiles), a pass back into a target after
    another's starts from a cleared Z buffer. A self-test at the start finds this and the alpha factors.

## The PSP (the GE)

`port/psp/psp_gu.c` draws the frame list with the PSP's graphics engine, beside the CPU, at the screen's 480 by
272. Textures are drawn in place from the host's copies where their format allows. `docs/PSP.md` lists what it
draws differently.
