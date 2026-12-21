/*
 * decomp.h  The decomp's headers for the port's own files: the game's and the foundation library's types and
 * routines, seen as the game's C sees them (port_prefix.h's 64-bit long), beside the host's C library.
 */

#ifndef DECOMP_H
#define DECOMP_H

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* the host's C library in place of the decomp's (their guards set, so theirs are skipped) */
#define STDARG_H
#define STDDEF_H
#define STDIO_H
#define STRING_H
#define STDLIB_H
#define MATH_H

#ifndef HOST_PORT
#define HOST_PORT 1
#endif
#define long long long
#include "host_eeregs.h" /* the EE's registers as the host's copies (CMakeLists.txt), before anything takes eeregs.h */
#include "common.h"
#include "foundaps2.h"
#include "flps2asm.h"
#include "flps2etc.h"
#include "flps2math.h"
#include "flps2render.h"
#include "flps2vram.h"
#include "flpad.h"
#include "ps2pad.h"
#include "fladx.h"
#include "flps2necfont.h"
#include "flsfd.h"
#include "cri_adxf.h"
#include "cri_adxt.h"
#include "cri_adxm.h"
#include "cri_mwsfd.h"
#include "acrmw.h"
#include "cse.h"
#include "efl.h"
#include "eml.h"
#include "libgraph.h"
#include "libmc.h"
#include "libdbc.h"
#include "libpad2.h"
#include "libvib.h"
#include "sifdev.h"
#include "sifrpc.h"
#include "sif.h"
#include "eekernel.h"
#include "libcdvd.h"
#ifdef CFJ_ARCADE
#include "acmem.h"
#include "n246jvio.h"
#include "boot.h"
#endif
#undef long

/* foundaps2.c's, which no header gives */
extern int flFrame;
void flPS2VSyncCallback(void);

#endif
