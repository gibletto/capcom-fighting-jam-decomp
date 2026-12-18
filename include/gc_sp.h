/* What the gc input starts for each character, by s1_dir (pldef's gc_sp_lnd and gc_sp_jmp pick a table). */
#ifndef GC_SP_H
#define GC_SP_H

#define GC_SUPER 0x8000  /* a super, not a special */
#define GC_SUPER3 0x4000 /* a super started as a level 3 one */
#define GC_NONE 0xFFFF   /* nothing */

extern const unsigned short pl00_gc_sp_lnd[16];
extern const unsigned short pl02_gc_sp_lnd[16];
extern const unsigned short pl03_gc_sp_lnd[16];
extern const unsigned short pl04_gc_sp_lnd[16];
extern const unsigned short pl0a_gc_sp_lnd[16];
extern const unsigned short pl0b_gc_sp_lnd[16];
extern const unsigned short pl10_gc_sp_lnd[16];
extern const unsigned short pl11_gc_sp_lnd[16];
extern const unsigned short pl12_gc_sp_lnd[16];
extern const unsigned short pl13_gc_sp_lnd[16];
extern const unsigned short pl14_gc_sp_lnd[16];
extern const unsigned short pl15_gc_sp_lnd[16];
extern const unsigned short pl16_gc_sp_lnd[16];
extern const unsigned short pl18_gc_sp_lnd[16];
extern const unsigned short pl19_gc_sp_lnd[16];
extern const unsigned short pl1a_gc_sp_lnd[16];
extern const unsigned short pl1b_gc_sp_lnd[16];
extern const unsigned short pl1c_gc_sp_lnd[16];
extern const unsigned short pl1d_gc_sp_lnd[16];
extern const unsigned short pl1f_gc_sp_lnd[16];
extern const unsigned short pl22_gc_sp_lnd[16];
extern const unsigned short pl2c_gc_sp_lnd[16];
extern const unsigned short pl2d_gc_sp_lnd[16];
extern const unsigned short none_gc_sp_jmp[16];

#endif
