# Host names: what the kept code needs from the replaced modules

Written by `port/tools/host_names.py` (`nm` over a clean build of the decomp at its HEAD, the arcade FJMLOAD's and
the US SLUS_209.50's link lists; decomp 92ddcf0). The kept code is the game's own, compiled for the host as it is:
src/ (with its sound data), acrsdk/common, middleware/PS2/acrmw.c, CSE's EE side (cse, eflSpuMap, emlMemMap,
emlRefPhd, emlSndDrv, emlTSB), and arcade/ (the arcade program) or srcps2/ (the US program). Each name below is one
the kept code uses and only a module below it defines: the game's interface to the foundation library, the
middleware and the libraries.

How the ports provide each group:

- acrsdk/ps2's flps2etc, flps2motion and ps2PAD, and middleware/PS2/ADX/flADX: the decomp's, compiled as they are
  over the host's libraries.
- The drawing modules (foundaps2, flps2vram, flps2render, flps2ps, flps2seqs2, flps2d3d, with flps2dma and
  flps2shader), the system font and flSFD: the decomp's as they are in the exact renderer's programs, and adapted
  copies (`port/native`, `docs/NATIVE.md`) in the native renderer's.
- flps2math and flps2asm: the port's C in place of their VU0 and assembly code (`port/game/fl_math.c`,
  `fl_asm.c`).
- CSE's IOP link: the port's sound driver and SPU (`port/snd`).
- CRI's, Namco's and Sony's libraries: the port's hosts (`port/game`'s cri_host.c, namco_host.c, sce_host.c and the
  rest). newlib and libgcc: the host's C library.

What a symbol scan doesn't show, from reading the kept code:

- Fixed addresses. arcade/boot.c takes the board's backup memory at 0x50000000, the JVS buffers at 0x60002000 and
  0x60002300, and an IOP module's buffer at 0x500000. middleware/PS2/acrmw.c reads the field bit of GS_CSR
  (0x12001000). The European srcps2/bootsub.c (video_mode_box, a follow-up) builds a GS packet in the scratchpad
  (0x70000000) and queues it with flPS2psAddQueue. Each has a host form: the host's array or copy in its place, the
  same bytes on the PS2.
- Done as HOST_PORT forms:
  - for the host to build and run: HANG() (common.h), the 128-bit types (eetypes.h, flps2dma.h), va_list
    (stdarg.h), the scratchpad (flps2dma.h's FL_SPR_ADRS), ExitHandler (eekernel.h), the arcade board's memories
    (arcade/boot.c), and VU0's sums in C (flps2seqs2.c's VFTOI4, flps2shader.c's texture matrix rows and matrix
    product);
  - the European version at 60 Hz: foundaps2.c's display mode, and sysinit.c's PAL menu skipped;
  - an original read before a table (player.c, below);
  - the host's speed, with the same results: memmgr.c's hints for its block table and list walks (memmgr.h),
    plAMO.c's kept chunks and resumed directory walks while a model is converted (plAMO.h, model.c's plAMOKeep),
    and flps2etc.c's flMemcpy and flMemset through the C library where the bytes don't overlap.
- The EE's registers need no change to the decomp: the build makes the host's eeregs.h from the decomp's
  (port/tools/host_eeregs.py), each register's address turned into the host's copy of it. Any change to eeregs.h's
  text moves gcc 2.96's code for two of the PS2 programs' CRI routines.
- 64-bit `long`. MW's EE `long` is 64 bits. Kept code and headers use it for GS registers (eestruct.h's bitfields,
  foundaps2.h's FLPS2State, pltim2.c's TIM2 header, flps2dma.h's QWORD) and vibuf.h's times; the game's own code
  has none of its own, and no `long long`. The port's prefix (port/include/port_prefix.h) defines `long` as
  `long long` for the decomp's files, and the port's own files include the decomp's headers through a wrapper
  that does the same, so both sides see one layout.
- Reads and writes past an array, as the PS2 has them (the host compiler's warnings): mlPAD.c's
  `flpad_io_map[csh[j]]` past its 25 entries, model.c's `mdlw_heap[MDLW_MAX]` (the byte after it, read and
  cleared), sel.c's `col[2]`/`sel[2]` (inside the struct, so the same on every host), player.c's
  `hit_back_kind[d0]` with a negative `d0` (a damage_back of 64 to 127 in a char: the PS2 reads `pl_yure_tbl`, the
  table linked before it, and so does the host's HOST_PORT form). What lies after a global
  table differs on the host; each needs the PS2's neighbour's value (a HOST_PORT form) where the game can reach it.
- Alignment. arcade.c and boot.c align statics with `__attribute__((aligned(...)))` (64 and 128); the host keeps them.
- Floats. The EE's single precision has no denormals, infinities or NaNs and rounds toward zero, so a host's IEEE
  sums can differ from the PS2's in the last bit. The hosts agree with one another when every build uses SSE2 (not
  x87) on x86, no fused multiply-adds (-ffp-contract=off) and one denormal mode (NEON flushes them): netplay between
  platforms needs that, and the state checksums show whether it holds.
- mlPAD's doubles (`dptofp`, `litodp`, `atan2`): fp-bit soft-float on the PS2, native doubles on the host.

Columns: the name; function or data (as the defining object has it); A = the arcade program needs it,
U = the US program; the module that defines it; the kept modules that use it (the first three, and
how many).

Kept modules: arcade 253, US 260.

| group | names | functions | data | arcade | US |
|---|---|---|---|---|---|
| acrsdk/ps2: flps2asm | 2 | 2 | 0 | 2 | 1 |
| acrsdk/ps2: flps2d3d | 3 | 3 | 0 | 3 | 3 |
| acrsdk/ps2: flps2etc | 8 | 8 | 0 | 8 | 6 |
| acrsdk/ps2: flps2math | 19 | 19 | 0 | 19 | 19 |
| acrsdk/ps2: flps2motion | 1 | 1 | 0 | 1 | 1 |
| acrsdk/ps2: flps2ps | 5 | 5 | 0 | 5 | 3 |
| acrsdk/ps2: flps2render | 4 | 4 | 0 | 4 | 4 |
| acrsdk/ps2: flps2seqs2 | 4 | 4 | 0 | 4 | 4 |
| acrsdk/ps2: flps2vram | 8 | 8 | 0 | 8 | 8 |
| acrsdk/ps2: foundaps2 | 6 | 4 | 2 | 6 | 6 |
| acrsdk/ps2: ps2PAD | 6 | 5 | 1 | 5 | 6 |
| CSE's IOP link (the port's sound driver and SPU in its place) | 6 | 6 | 0 | 6 | 6 |
| acrsdk middleware: ADX and Sofdec glue | 5 | 5 | 0 | 5 | 5 |
| acrsdk middleware: the system font (graphics) | 14 | 13 | 1 | 14 | 13 |
| lib: CRI (ADX, Sofdec, middleware) | 31 | 31 | 0 | 29 | 31 |
| lib: Namco (System 246) | 27 | 27 | 0 | 27 | 0 |
| lib: SCE | 33 | 33 | 0 | 20 | 15 |
| lib: newlib and libgcc (the host's C library) | 19 | 19 | 0 | 15 | 17 |
| all | 201 | 197 | 4 | 181 | 148 |

## acrsdk/ps2: flps2asm

| name | kind | in | defined in | used by |
|---|---|---|---|---|
| `flPS2_Clear_Mem` | function | A | acrsdk/ps2/flps2asm | arcade |
| `flPS2_Mem_move64` | function | AU | acrsdk/ps2/flps2asm | loader |

## acrsdk/ps2: flps2d3d

| name | kind | in | defined in | used by |
|---|---|---|---|---|
| `flCreateClayHandle` | function | AU | acrsdk/ps2/flps2d3d | model |
| `flExecuteClay` | function | AU | acrsdk/ps2/flps2d3d | drawsub |
| `flReleaseClayHandle` | function | AU | acrsdk/ps2/flps2d3d | model |

## acrsdk/ps2: flps2etc

| name | kind | in | defined in | used by |
|---|---|---|---|---|
| `flAllocMemory` | function | AU | acrsdk/ps2/flps2etc | adxsub, main, sub0 |
| `flCompact` | function | AU | acrsdk/ps2/flps2etc | movie, sub1 |
| `flCreateTextureFromTim2_mem` | function | AU | acrsdk/ps2/flps2etc | ending, loader, sub0 |
| `flFileRead` | function | A | acrsdk/ps2/flps2etc | arcade |
| `flFileSize` | function | A | acrsdk/ps2/flps2etc | arcade |
| `flGetFrame` | function | AU | acrsdk/ps2/flps2etc | model |
| `flMemset` | function | AU | acrsdk/ps2/flps2etc | main |
| `flReleaseFrame` | function | AU | acrsdk/ps2/flps2etc | model |

## acrsdk/ps2: flps2math

| name | kind | in | defined in | used by |
|---|---|---|---|---|
| `flCos` | function | AU | acrsdk/ps2/flps2math | camera, eft, pls22 +1 |
| `flmatInit` | function | AU | acrsdk/ps2/flps2math | drawsub, font, scrdisp |
| `flmatMakeLookAt` | function | AU | acrsdk/ps2/flps2math | camera, draw |
| `flmatMakeScale` | function | AU | acrsdk/ps2/flps2math | drawsub |
| `flmatMakeTrans` | function | AU | acrsdk/ps2/flps2math | drawsub |
| `flmatMul33_2` | function | AU | acrsdk/ps2/flps2math | drawsub |
| `flmatrLoad` | function | AU | acrsdk/ps2/flps2math | mtrans |
| `flmatrMakeProjection` | function | AU | acrsdk/ps2/flps2math | camera, draw |
| `flmatRotX33` | function | AU | acrsdk/ps2/flps2math | drawsub |
| `flmatRotY33` | function | AU | acrsdk/ps2/flps2math | drawsub |
| `flmatRotZ33` | function | AU | acrsdk/ps2/flps2math | drawsub |
| `flmatScaleFactor33` | function | AU | acrsdk/ps2/flps2math | drawsub |
| `flmatSetTrans` | function | AU | acrsdk/ps2/flps2math | drawsub |
| `flmatSetXYZ33` | function | AU | acrsdk/ps2/flps2math | drawsub |
| `flSin` | function | AU | acrsdk/ps2/flps2math | camera, eft, pause +2 |
| `flSqrt` | function | AU | acrsdk/ps2/flps2math | camera |
| `flTan` | function | AU | acrsdk/ps2/flps2math | camera |
| `flvecRotZ` | function | AU | acrsdk/ps2/flps2math | eft |
| `flvecrRotTransPers` | function | AU | acrsdk/ps2/flps2math | drawsub, font, scrdisp |

## acrsdk/ps2: flps2motion

| name | kind | in | defined in | used by |
|---|---|---|---|---|
| `flReleaseInitMotionSetHandle` | function | AU | acrsdk/ps2/flps2motion | model |

## acrsdk/ps2: flps2ps

| name | kind | in | defined in | used by |
|---|---|---|---|---|
| `flps0008` | function | AU | acrsdk/ps2/flps2ps | cs_menu, ending, gameover +2 |
| `flps0D00` | function | AU | acrsdk/ps2/flps2ps | drawsub, scrdisp |
| `flps0F00` | function | AU | acrsdk/ps2/flps2ps | ending, font, scrdisp |
| `flPS2DrawLine` | function | A | acrsdk/ps2/flps2ps | arcade |
| `flPS2DrawTriangle` | function | A | acrsdk/ps2/flps2ps | arcade |

## acrsdk/ps2: flps2render

| name | kind | in | defined in | used by |
|---|---|---|---|---|
| `flAdjustScreen` | function | AU | acrsdk/ps2/flps2render | sub0 |
| `flBeginRender` | function | AU | acrsdk/ps2/flps2render | arcade, main |
| `flEndRender` | function | AU | acrsdk/ps2/flps2render | arcade, main |
| `flSetRenderState` | function | AU | acrsdk/ps2/flps2render | arcade, camera, cs_menu +14 |

## acrsdk/ps2: flps2seqs2

| name | kind | in | defined in | used by |
|---|---|---|---|---|
| `flCreateSSHandle` | function | AU | acrsdk/ps2/flps2seqs2 | mtrans |
| `flReleaseSSHandle` | function | AU | acrsdk/ps2/flps2seqs2 | mtrans |
| `flTransSS` | function | AU | acrsdk/ps2/flps2seqs2 | mtrans |
| `flUpdateSSSystem` | function | AU | acrsdk/ps2/flps2seqs2 | mtrans |

## acrsdk/ps2: flps2vram

| name | kind | in | defined in | used by |
|---|---|---|---|---|
| `flCompactVRAM` | function | AU | acrsdk/ps2/flps2vram | movie, sub1 |
| `flLockPalette` | function | AU | acrsdk/ps2/flps2vram | loader |
| `flLockTexture` | function | AU | acrsdk/ps2/flps2vram | loader |
| `flReleasePaletteHandle` | function | AU | acrsdk/ps2/flps2vram | loader |
| `flReleaseTextureHandle` | function | AU | acrsdk/ps2/flps2vram | loader, sysdemo |
| `flReloadTexture` | function | AU | acrsdk/ps2/flps2vram | cs_menu, ending, font +2 |
| `flUnlockPalette` | function | AU | acrsdk/ps2/flps2vram | loader |
| `flUnlockTexture` | function | AU | acrsdk/ps2/flps2vram | loader |

## acrsdk/ps2: foundaps2

| name | kind | in | defined in | used by |
|---|---|---|---|---|
| `flClear` | function | AU | acrsdk/ps2/foundaps2 | draw |
| `flFlip` | function | AU | acrsdk/ps2/foundaps2 | arcade, main |
| `flInitialize` | function | AU | acrsdk/ps2/foundaps2 | main |
| `flPS2ChangeGraphicMode` | function | AU | acrsdk/ps2/foundaps2 | arcade, bootsub |
| `flPS2FlipCancelFlag` | data | AU | acrsdk/ps2/foundaps2 | acrmw |
| `flPs2State` | data | AU | acrsdk/ps2/foundaps2 | acrmw |

## acrsdk/ps2: ps2PAD

| name | kind | in | defined in | used by |
|---|---|---|---|---|
| `flPADConfigSetACRtoXX` | function | AU | acrsdk/ps2/ps2PAD | mlPAD |
| `flPADShockSet` | function | U | acrsdk/ps2/ps2PAD | sub0 |
| `tarPADFixedAnalogSelectSwitch` | function | AU | acrsdk/ps2/ps2PAD | mlPAD |
| `tarPADInit` | function | AU | acrsdk/ps2/ps2PAD | mlPAD |
| `tarPADRead` | function | AU | acrsdk/ps2/ps2PAD | mlPAD |
| `tarpad_root` | data | AU | acrsdk/ps2/ps2PAD | mlPAD |

## CSE's IOP link (the port's sound driver and SPU in its place)

| name | kind | in | defined in | used by |
|---|---|---|---|---|
| `flSifRpcInit` | function | AU | middleware/PS2/CapSndEng/eflSifRpc | cse |
| `flSifRpcSend` | function | AU | middleware/PS2/CapSndEng/eflSifRpc | cse, emlSndDrv |
| `mlRpcQueueGetNumVtransReq` | function | AU | middleware/PS2/CapSndEng/emlRpcQueue | cse |
| `mlRpcQueueInit` | function | AU | middleware/PS2/CapSndEng/emlRpcQueue | cse |
| `mlRpcQueueSend` | function | AU | middleware/PS2/CapSndEng/emlRpcQueue | cse |
| `mlRpcQueueSetData` | function | AU | middleware/PS2/CapSndEng/emlRpcQueue | cse, emlSndDrv |

## acrsdk middleware: ADX and Sofdec glue

| name | kind | in | defined in | used by |
|---|---|---|---|---|
| `flAdxControll` | function | AU | middleware/PS2/ADX/flADX | acrmw |
| `flAdxInitialize` | function | AU | middleware/PS2/ADX/flADX | adxsub |
| `flSfdCreateTextureEX` | function | AU | middleware/PS2/ADX/flSFD | movie |
| `flSfdCrisofdecInit` | function | AU | middleware/PS2/ADX/flSFD | adxsub |
| `flSfdReloadTexture` | function | AU | middleware/PS2/ADX/flSFD | movie |

## acrsdk middleware: the system font (graphics)

| name | kind | in | defined in | used by |
|---|---|---|---|---|
| `flfntCreate` | function | AU | middleware/PS2/FONT/flps2necfont | sub0 |
| `flfntDrawAll` | function | A | middleware/PS2/FONT/flps2necfont | arcade |
| `flfntGetSystemMemorySize` | function | AU | middleware/PS2/FONT/flps2necfont | sub0 |
| `flfntInit` | function | AU | middleware/PS2/FONT/flps2necfont | arcade, cs_menu, game +5 |
| `flfntLocate` | function | AU | middleware/PS2/FONT/flps2necfont | arcade, ending, font +5 |
| `flfntPrintf` | function | AU | middleware/PS2/FONT/flps2necfont | arcade, ending, font +5 |
| `flfntSetPalData` | function | AU | middleware/PS2/FONT/flps2necfont | arcade, sub0 |
| `flfntSetPalette` | function | AU | middleware/PS2/FONT/flps2necfont | arcade, gameover, op_mode6 +4 |
| `flfntSetSize` | function | AU | middleware/PS2/FONT/flps2necfont | arcade, ending, gameover +6 |
| `flfntSetZ` | function | AU | middleware/PS2/FONT/flps2necfont | arcade, font, sysinit +1 |
| `flfntStackReset` | function | AU | middleware/PS2/FONT/flps2necfont | arcade, trans |
| `FontDrawAll_sub` | function | AU | middleware/PS2/FONT/flps2necfont | trans |
| `FontViewSet` | function | AU | middleware/PS2/FONT/flps2necfont | trans |
| `np` | data | AU | middleware/PS2/FONT/flps2necfont | sub0 |

## lib: CRI (ADX, Sofdec, middleware)

| name | kind | in | defined in | used by |
|---|---|---|---|---|
| `ADXF_Close` | function | AU | lib/ADXF_CALC_BYTE2SCT | adxsub |
| `ADXF_GetFsizeSct` | function | AU | lib/ADXF_CALC_BYTE2SCT | adxsub |
| `ADXF_GetPtStat` | function | AU | lib/ADXF_CALC_BYTE2SCT | adxsub |
| `ADXF_GetStat` | function | AU | lib/ADXF_CALC_BYTE2SCT | adxsub |
| `ADXF_LoadPartitionNw` | function | AU | lib/ADXF_CALC_BYTE2SCT | adxsub |
| `ADXF_Open` | function | AU | lib/ADXF_CALC_BYTE2SCT | adxsub |
| `ADXF_OpenAfs` | function | AU | lib/ADXF_CALC_BYTE2SCT | adxsub |
| `ADXF_ReadNw` | function | AU | lib/ADXF_CALC_BYTE2SCT | adxsub |
| `ADXF_StopNw` | function | AU | lib/ADXF_CALC_BYTE2SCT | adxsub |
| `ADXT_Init` | function | AU | lib/ADXT_ConfigVsyncSvr | adxsub |
| `ADXT_StartSeamless` | function | AU | lib/ADXT_EntryFname | adxsub |
| `ADXT_StartAfs` | function | AU | lib/ADXT_StartAfs | adxsub |
| `mwPlySwitchToIdle` | function | AU | lib/MWRSC_SaveRsc | acrmw |
| `ADXM_ExecMain` | function | AU | lib/adxm_lock | acrmw, sound |
| `ADXM_Lock` | function | U | lib/adxm_lock | mcsub |
| `ADXM_Unlock` | function | U | lib/adxm_lock | mcsub |
| `ADXT_Create` | function | AU | lib/adxt_disp_rna_stat | adxsub |
| `ADXT_EntryErrFunc` | function | AU | lib/adxt_disp_rna_stat | adxsub |
| `ADXT_GetStat` | function | AU | lib/adxt_disp_rna_stat | adxsub |
| `ADXT_Pause` | function | AU | lib/adxt_disp_rna_stat | adxsub |
| `ADXT_SetOutputMono` | function | AU | lib/adxt_disp_rna_stat | sound |
| `ADXT_SetOutVol` | function | AU | lib/adxt_disp_rna_stat | adxsub |
| `ADXT_Stop` | function | AU | lib/adxt_disp_rna_stat | adxsub |
| `mwPlyEntryAfs` | function | AU | lib/mwPlyEntryFname | movie |
| `mwPlyEntryFname` | function | AU | lib/mwPlyEntryFname | movie |
| `mwPlyStartAfsLp` | function | AU | lib/mwPlyEntryFname | movie |
| `mwPlyStartSeamless` | function | AU | lib/mwPlyEntryFname | movie |
| `mwPlyGetCurFrm` | function | AU | lib/mwPlySetFrmSync | movie |
| `mwPlyRelCurFrm` | function | AU | lib/mwPlySetFrmSync | movie |
| `mwPlyCalcWorkCprmSfd` | function | AU | lib/mwsfcre_CalcWorkStmBuf | movie |
| `mwPlyCreateSofdec` | function | AU | lib/mwsfcre_CalcWorkStmBuf | movie |

## lib: Namco (System 246)

| name | kind | in | defined in | used by |
|---|---|---|---|---|
| `sceCdReadClock` | function | A | lib/accdvd | sub0 |
| `acMemInit` | function | A | lib/acmem | boot |
| `acMemRequest` | function | A | lib/acmem | boot |
| `acMemSetup` | function | A | lib/acmem | boot |
| `n246JvioBoardNum` | function | A | lib/n246jvio | boot |
| `n246JvioBoot` | function | A | lib/n246jvio | boot |
| `n246JvioCoinDec` | function | A | lib/n246jvio | boot, sysdata |
| `n246JvioCoinMechSet` | function | A | lib/n246jvio | sysdata |
| `n246JvioCounterSet` | function | A | lib/n246jvio | sysdata |
| `n246JvioCreditDec` | function | A | lib/n246jvio | boot, sysdata |
| `n246JvioInit` | function | A | lib/n246jvio | boot |
| `n246JvioInputSet` | function | A | lib/n246jvio | boot |
| `n246JvioJammaMode` | function | A | lib/n246jvio | boot, sysdata, testmenu |
| `n246JvioModeSet` | function | A | lib/n246jvio | boot |
| `n246JvioMonitorSet` | function | A | lib/n246jvio | boot |
| `n246JvioNode` | function | A | lib/n246jvio | boot |
| `n246JvioNodeInfo` | function | A | lib/n246jvio | testmenu |
| `n246JvioPlBoard` | function | A | lib/n246jvio | boot |
| `n246JvioPlSlot` | function | A | lib/n246jvio | boot |
| `n246JvioReady` | function | A | lib/n246jvio | testmenu |
| `n246JvioRecvFrame` | function | A | lib/n246jvio | boot |
| `n246JvioReqAdd` | function | A | lib/n246jvio | boot |
| `n246JvioReqClear` | function | A | lib/n246jvio | boot |
| `n246JvioReqSend` | function | A | lib/n246jvio | boot |
| `n246JvioSendFrame` | function | A | lib/n246jvio | boot |
| `n246JvioTestSw` | function | A | lib/n246jvio | boot |
| `n246JvioWork` | function | A | lib/n246jvio | boot, testmenu |

## lib: SCE

| name | kind | in | defined in | used by |
|---|---|---|---|---|
| `FlushCache` | function | A | lib/RFU000_FullReset | arcade, boot |
| `sceSifDmaStat` | function | A | lib/RFU000_FullReset | boot |
| `sceSifSetDma` | function | A | lib/RFU000_FullReset | boot |
| `SyncDCache` | function | A | lib/cache | boot, testmenu |
| `sceClose` | function | A | lib/filestub | boot |
| `sceFsReset` | function | A | lib/filestub | boot |
| `sceLseek` | function | A | lib/filestub | boot |
| `sceOpen` | function | A | lib/filestub | boot |
| `sceRead` | function | A | lib/filestub | boot |
| `sceSifAllocIopHeap` | function | A | lib/iopheap | boot |
| `sceSifFreeIopHeap` | function | A | lib/iopheap | boot |
| `sceSifInitIopHeap` | function | A | lib/iopheap | boot |
| `scePrintf` | function | AU | lib/kprintf | boot, cse, eflSpuMap +1 |
| `sceSifLoadFileReset` | function | A | lib/loadfile | boot |
| `sceSifLoadModule` | function | A | lib/loadfile | boot |
| `sceSifLoadModuleBuffer` | function | A | lib/loadfile | boot |
| `sceSifRebootIop` | function | A | lib/resetiop | boot |
| `sceSifSyncIop` | function | A | lib/resetiop | boot |
| `sceCdReadClock` | function | U | lib/sceCdReadClock | sub0 |
| `sceGsSyncV` | function | AU | lib/sceGsSyncV | testmenu, sound |
| `sceMcClose` | function | U | lib/sceMcInit | mcsub |
| `sceMcDelete` | function | U | lib/sceMcInit | mcsub |
| `sceMcFormat` | function | U | lib/sceMcInit | mcsub |
| `sceMcGetDir` | function | U | lib/sceMcInit | mcsub |
| `sceMcGetInfo` | function | U | lib/sceMcInit | mcsub |
| `sceMcInit` | function | U | lib/sceMcInit | mcsub |
| `sceMcMkdir` | function | U | lib/sceMcInit | mcsub |
| `sceMcOpen` | function | U | lib/sceMcInit | mcsub |
| `sceMcRead` | function | U | lib/sceMcInit | mcsub |
| `sceMcSync` | function | U | lib/sceMcInit | mcsub |
| `sceMcUnformat` | function | U | lib/sceMcInit | mcsub |
| `sceMcWrite` | function | U | lib/sceMcInit | mcsub |
| `sceSifInitRpc` | function | A | lib/sifrpc | boot |

## lib: newlib and libgcc (the host's C library)

| name | kind | in | defined in | used by |
|---|---|---|---|---|
| `printf` | function | A | lib/_printf_r | boot, cse |
| `sprintf` | function | AU | lib/_sprintf_r | boot, testmenu, clear +5 |
| `abs` | function | AU | lib/abs | emsub1, enemy, player |
| `atan2` | function | AU | lib/atan2 | mlPAD |
| `cosf` | function | U | lib/cosf | savesub |
| `dptofp` | function | AU | lib/dptofp | mlPAD |
| `exit` | function | A | lib/exit | boot |
| `litodp` | function | AU | lib/litodp | mlPAD |
| `memcmp` | function | U | lib/memcmp | op_mode5 |
| `memcpy` | function | AU | lib/memcpy | arcade, sysdata, testmenu +7 |
| `memset` | function | AU | lib/memset | arcade, boot, sysdata +24 |
| `strcat` | function | AU | lib/strcat | pause, mcsub |
| `strchr` | function | U | lib/strchr | gameover, savesub |
| `strcmp` | function | AU | lib/strcmp | sysdata, savesub |
| `strcpy` | function | AU | lib/strcpy | sysdata, gameover, op_mode3 +3 |
| `strlen` | function | AU | lib/strlen | boot, testmenu, font +5 |
| `strncmp` | function | AU | lib/strncmp | cse, eflSpuMap, emlRefPhd |
| `strncpy` | function | U | lib/strncpy | gameover, mcsub |
| `vsprintf` | function | AU | lib/vsprintf | font, pause, trans |

