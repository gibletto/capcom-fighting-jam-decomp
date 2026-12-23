# The native renderer

The programs draw through the native renderer (CMake's `CFJ_RENDER=native`, the default). It replaces the decomp's
PS2 drawing modules with adapted copies that keep everything the game can see and hand what they draw to the host as
commands, not GS packets. The exact renderer (`CFJ_RENDER=exact`) runs the decomp's modules as they are through the
host's GS (`port/gs`). It is the reference the native one is checked against, and the PC and Linux packages carry it
in `exact/`.

## 1. What it replaces

| Module (decomp) | Native copy (`port/native`) |
|---|---|
| acrsdk/ps2/foundaps2.c | the frame's start registers, flClear and flFlip through native calls; the game-visible flPs2State fields as decompiled |
| acrsdk/ps2/flps2render.c | flSetRenderState keeps its globals; the registers it built go to the native queue |
| acrsdk/ps2/flps2ps.c | the fl primitives (sprites, lines, triangles) as one command each |
| acrsdk/ps2/flps2vram.c | handles, VRAM bookkeeping and system copies as decompiled; uploads by reference, named by handle |
| acrsdk/ps2/flps2seqs2.c | the cell cache, melt and palettes as decompiled; each cell's sprite one command, a melted cell's 16x16 texels sent alone |
| acrsdk/ps2/flps2d3d.c, flps2shader.c | the clays as decompiled: their VIF1 packets, VU1's programs (4) |
| acrsdk/ps2/flps2dma.c | the DMA queues, now carrying the native queue's markers (5) |
| middleware/PS2/FONT/flps2necfont.c | the glyph cache as decompiled; glyphs as commands |
| middleware/PS2/ADX/flSFD.c | each movie frame sent whole to the host's copy of its texture |

Each copy keeps its decomp file name, so a diff against the decomp shows what changed, and says what it adapts in its
first lines. Everything else the game links is the decomp's, as in the exact build.

## 2. Build

- `CFJ_RENDER` picks the programs' renderer: `native` (default) or `exact`. With `CFJ_RENDER_BOTH` (the default on
  the PC and Linux) the other renderer's programs are built too: the headless ones named for it
  (`cfj_headless_us_exact`), the PC's in the build's `exact/`, which `cmake --install` puts in the package.
- `cfj.cfg`'s `renderer = exact` (the exact program on the GPU) or `soft` (the exact program's reference
  renderer), or `--renderer`, makes the launcher and the native programs start `exact/cfj_NAME` with the same
  `cfj.cfg`, data and saves (`port/pc/pc_start.c`).
- The 3DS, PSP and MiSTer build the native programs only.
- The netplay build id (`port/tools/game_id.py`) hashes `port/native` too, so the two renderers' programs don't
  play each other.

## 3. What the game sees

The game calls about 85 routines of these modules. Below them it reads only a few globals: `flPs2State`'s
`ZBuffMax`, `InterlaceMode` and `DrawDisable`, `flWidth`, `flHeight` and `flPS2FlipCancelFlag`. It draws into
the two display buffers and one Z buffer, reads nothing back that a draw depends on, and locks textures only where
the system copy is kept, so a lock never needs VRAM.

The native copies keep every write the game can read as the decomp makes it: handles, heap allocations, the
flTexture and flPalette fields, the render-state globals and the VRAM bookkeeping. What they leave as their own
packets would have it is the packets' bookkeeping: the temporary buffer's place and buffers, the VIF1 DMA queues'
counts, places and buffers, and the font's place in its packet room. `port/tools/native_mask.txt` lists those, and
the gate (10) compares the two renderers' states without them.

## 4. Clay and VU1

- The clays (the stages and 3D models) keep their path: flps2d3d.c and flps2shader.c build VIF1 packets, VIF1
  unpacks them into VU1's memory, and the game's VU1 programs run as C (`port/gs/vu1_c.c`).
- **The native kick.** The strip packet a program sends the GS (one PACKED tag, a triangle strip with ST, RGBAQ and
  XYZF2, or RGBAQ and XYZF2) is decoded straight into vertices for the sink's strip (`gs_gif.c`). The materials'
  register packets go through the GIF as register writes.
- **No VU1 state across frames.** Nothing a program leaves in VU1's data memory or registers reaches a later
  frame's triangles or GS registers. Every frame's packets set what the programs read. Poisoning all of VU1's data
  memory and registers at each frame's end changes no frame list or game state on any route. So VU1 isn't in the
  state.
- **Frames run again** (netplay's corrections) send VU1 nothing with the native renderer (9), so no program runs in
  them. Where VU1 does run in them (the exact renderer), they draw nothing. So of a strip packet only what outlasts
  it counts: the last two vertices the GS takes, the strip's stage carried to the next packet, and the clip flags.
  Those come from the last four vertices alone, so a re-run's packet runs on those four. The clipping programs run in
  full.
  `--vu1-four-check` runs every strip packet both ways and stops at a difference.

## 5. The native queue

- The native calls (`port/native/native.h`) record their work as commands in a list for the frame
  (`native_queue.c`): register writes, image loads and primitives. Each call leaves a marker, a DMA tag of its own
  (`GS_MARK`), in the DMA queue where its packet went. The order with what is still queued as packets (the clays)
  holds.
- The frame's queue runs at flFlip after the vertical blank's swap, as the packets did. VIF1 meeting a marker runs
  its commands into the GS side. With `--gs-pipe on` they go through the pipe's ring.
- The commands (`gs.h`):
  - REG: registers, consecutive writes in one command;
  - DATA, REF: a transfer's data, copied or by reference;
  - KEY: the next transfer's key, the texels' identity as the sending module knows it;
  - QUAD: a sprite (PRIM, TEX0, RGBAQ and four corners);
  - PRIM: an fl primitive (PRIM and each vertex's registers);
  - TEX, BIND: a texture or palette sent by handle, and the handles the next TEX0 draws with (7).
- The queue is in the state. A save copies only the part used.

## 6. The GS side

`port/native/native_gs.c` takes what `gs_gif.c` hands on (`GSNative`), in place of `gs_draw.c` and `gpu_gs.c`.

- **Registers and setups.** The registers stay `gs_gif.c`'s, the one register file both the commands and the clays'
  packets write. A primitive's state is decoded into a setup only when a register that changes it was written
  (`gs_setup_gen`). A write of a value already there changes nothing, and a setup equal to the last keeps its draw.
- **Surfaces.** A transfer from the host writes a surface: a plain copy in the rows it came in, at its buffer's block
  address in `gs_mem`, the texture's width its stride. There is no swizzle and no page bookkeeping. The written
  rectangle is marked and taken up into the surface's image when a draw next samples it. Texels past a surface (a
  texture wider than its buffer) come from the GS's addressing.
- **Kept images and held texels.** The game reloads the same texels in turn (the fighters' pages). A whole keyed
  transfer of texels a surface has had before takes the image kept for them, and writes nothing to `gs_mem`. Those
  texels are held on the host and written in only when something reads that memory.
- **The CLUT** loads from the surfaces, as the GS loads it from memory. A palette row (the CLUT's colours for a
  draw) is looked up by its key: the palette's version or the CLUT's generation, its format, offset, size and
  alpha. A CLUT load that changes nothing keeps the generation.
- **Targets** are the frame and Z buffers a draw names, kept by their base. The shown buffers are never surfaces.

## 7. Textures by the game's handles

- The fl layer says what it sends and what it draws with. `native_tex_sent` gives a texture's or palette's handle,
  level, format, VRAM block and the rectangle sent, from flPS2VramTrans, flPS2UnlockTexture, the cells and the
  movie. `native_tex_bind` gives the texture and palette before each TEX0 from flPS2SendTextureRegister, the font
  and the cells.
- The GS side keeps each handle's copy, rows as sent, in an arena that is a state zone (9). A load puts back what
  VRAM had, which the game's system copies alone can't (cells melted in since). Which send last wrote each VRAM
  block is kept too: a texture another's send wrote over isn't drawn from its copy.
- A draw samples the named texture's copy, and the named palette's colours, when the TEX0 names it where it was
  sent. Otherwise it samples the surface (the clays' textures, whose TEX0 comes from VU1 unnamed). A send of the
  texels the copy already has keeps its version, so the images and palette rows made from it stand.
- `CFJ_HOST_TEX=0` turns this off (the surfaces only); `CFJ_HOST_CHECK` checks each palette against the CLUT's.

## 8. The frame list

`port/gpu/gpu_draw.c` makes the frame list the back ends draw (`gpu_gs.h`'s `GpuApi`): passes of draws, each with a
pipeline key (the blend, the Z test and write, the channel mask), constants (texture, wrap, filter, alpha test,
fog, palette row) and vertices.

- **Draws join.** A primitive with the last draw's setup, texture and pass adds its vertices to it. A strip's
  vertices and boxes are made once, and its flat or alpha-tested triangles join the last draw.
  A vertex that several of a strip's triangles name is in the draw once, from the kernel to `glDrawRangeElements`
  (`GpuDraw`'s corners); a back end that takes only triangle lists is given those.
- **Clears are ops.** flClear and the frame's start clear, and the game's full-screen sprites that only clear, are
  clear ops (colour, Z or both, in a box). A Z clear that a covering one follows before any Z test is dropped, and a
  draw's Z writes that a Z clear covers before any Z test are given up. An alpha-tested draw that can write no
  pixel is an empty clear.
- **Sprites keep their rectangle** (`GPU_DRAW_RECT`), for back ends that draw rectangles their own way.
- **A target as a texture**: a draw may sample a target. The back end samples its own image, with no read-back.
- **No read-backs** a frame. Shots read the shown target back when asked for.
- The back ends: SDL_GPU (`gpu_sdl.c`) and OpenGL 3.3 (`gpu_gl.c`) on the PC, OpenGL 1.4 (`gpu_gl1.c`) on the
  MiSTer, citro3d on the 3DS (`port/ctr/ctr_gpu.c`), the GE on the PSP (`port/psp/psp_gu.c`), and `--gpu-null`,
  which draws nothing (for timing). `docs/RENDERERS.md` describes what each draws differently.

## 9. Rollback and the state

- **In the state:** the native queue, the surfaces (in `gs_mem`), the texture copies' arena and records, which send
  owns each VRAM block, and the registers. VU1 isn't (4). The texture records and surfaces are the host's own
  zones of the undo log (`state_add_host_zone`). Their versions count from each load, so they are left out of the
  state's sums: the netplay checksum and the state tests' zone sum.
- **Frames run again draw nothing** (`gs_nodraw`). Their sends are walked for their tags alone (`gs_sends_off`): no
  VIF1, VU1 or GIF work. Of the queue's runs and the registers written directly, only the textures sent and the
  transfers to VRAM run (`native_queue_unseen`), so the texture copies and `gs_mem` are what a drawn run leaves. The
  registers stay as the last frame drawn left them, in order with its sends. After a wrong guess that is what the
  guessed frames left, and the next frame's sends set what they draw with: `CFJ_MISPREDICT` at depths 2 and 4 gives
  the same registers and pictures as a run without. The picture shown is the last one drawn.
- **After a load**, images and palette rows made from what the load changed are made again from the surfaces and
  copies. Kept images and held texels whose keys came before the loaded frame stay.

## 10. Checks

- **Frame lists.** `--frame-list FILE` writes each frame's draws: their state, what they sample (content hashes,
  primitive by primitive) and their vertices. `port/tools/frame_list.py` compares two.
- **The gate**, `tools/native_gate.sh BUILD OUT PROGRAM ROUTE VSYNCS`, runs a route on both renderers' headless
  programs. It compares their frame lists, and the game's states at the given vertical blanks by symbol
  (`port/tools/state_diff.py --exe`), less `native_mask.txt` (3). The frame lists' compare leaves out the movie's
  differences (11) by `port/tools/native_frames_mask.txt`'s rules. Any other difference is a bug: the renderer must
  not feed game logic.
- **Rollback.** `--state-test N`, and the `CFJ_MISPREDICT`, `CFJ_MASH` and `CFJ_MEMHASH` runs (`docs/NETPLAY.md`):
  a run with corrections shows the same frames as one without.
- **`--vu1 check`** runs VU1's programs as C and in the interpreter and compares them, on either renderer.
- **The speed gate**, `tools/speed_gate.sh BUILD OUT PROGRAM ROUTE`, runs both renderers with `--gpu-null` and
  `--gs-prof` and prints each window's frame times. Built for ARM and run under qemu, it gives the MiSTer's CPU
  side's costs.

## 11. What it draws differently from the exact renderer

- **The movie.** The exact renderer's movie packet ends in a reference that runs on into the next allocation, so it
  draws the packets queued after it twice. The native one draws them once. Its movie sprite starts at x = -1, so the
  edge sample reads beside the frame: VRAM's neighbour on the exact renderer, the copy's edge on the native one.
  Column 0 differs by a few steps in the movie's rows.
- **Z.** The Z clears and Z writes given up (8) change no pixel.
- The back ends' own differences from the GS are in `docs/RENDERERS.md`.

## 12. The direct path (the MiSTer)

The MiSTer draws with no GS memory, VIF, VU1 or GIF, and keeps nothing of the renderer in the state; what it keeps
across frames is made again from game memory after a load. Steps, each gated on the PC by frame lists against the
native renderer's (`cfj_headless_PROGRAM_direct`):

- **D2.** The native queue's runs go straight to `native_direct.c`: the registers the primitives draw with, written
  as an A+D would, and the primitives to the renderer. Transfers and CLUT loads are passed over: textures and
  palettes reach it as the host's copies (7).
- **D3.** Clays (`port/native/native_clay.c`): VIF1's words walked on the host
  in place of VIF1 and VU1. The walk keeps the cycle, the double buffer and a copy of VU1's data memory (UNPACK
  V4-32 copied in), knows the program from the Vu1Code_ array its MPG's code comes from, and passes the BIND marks
  on. At MSCAL it keeps the matrices; at each MSCNT a material's A+D go to the registers and a strip's triangles come
  from the program's kernel (`port/native/clay_xform.c`), drawn as the GS path draws the packet
  (`native_clay_strip`). The kernels' carry runs on across the clays as VU1's registers would.
- **Meshes** (`port/native/native_mesh.c`): a material's strips aren't unpacked and walked each frame. The first time
  they're drawn they're read into a mesh of the host's own, each vertex once and the triangles by their corners, and
  from then on drawn from it, four vertices at a time. The clay's writers say when its packets change or move, and a
  state loaded forgets the meshes of the packets lately written, so none of it is in the state. Places aren't rounded
  to the GS's sixteenths of a pixel; Z is, to whole numbers, as the game's sprites and models tie on Z and the later
  one shows. Rectangles, skinned strips, the fogged clipper's, and a clipper's on the edge of clip space still go by
  the packets. `CFJ_MESH=0` turns the meshes off, `CFJ_MESH_SNAP=1` rounds places as the packets do, and
  `CFJ_MESH_CHECK=1` reads each again as it's drawn. A picture check needs a run without the rounding too: with it,
  a fault in the Zs doesn't show.
- **D4.** The MiSTer's program draws by the direct path, and so does the PC's test of it. Both are built with
  `CFJ_NO_GS` and link none of the GS side: `port/gs` but for `gs_setup.c` (the registers' reading), the renderer's
  VRAM surfaces (6) and the options that go with them (`--gs-prof`, `--gs-dump`, `--vu1`, `--gs-pipe` and the like).
  `native_direct.c` is what stands in for it: the registers, the DMA chains' walk and the frame's few calls. A
  clay's packet is run where the walk unpacked it, not from a copy.

Follow-ups, after D4 unless the device's numbers show their cost negligible:

- **fl state to the renderer.** The register file is a GS-shaped layer between the fl copies and `gpu_draw.c`. The
  copies are to call the direct renderer with fl-level state (the render state, the texture handle, the vertices),
  and the register decode goes.
- **FLClay.** The walk reads the clays from the DMA chain; walking the game's FLClay data directly is the later
  option.
