/* Loading the fighters', models' and textures' files, and setting them up. */
#ifndef LOADER_H
#define LOADER_H

#include "player.h"
#include "model.h"

/* where a fighter's sounds start in its part of the free work area */
#define PL_SND_OFFSET 0x2E8000

/* where the models and pictures kept loaded sit in the fixed work area (FIX_FREE_WORK_START) */
#ifdef TARGET_PS2
#define FIX_WIP_MODEL  0x034000
#define FIX_EFT_MODEL  0x055000
#define FIX_PIT_MODEL0 0x133000
#define FIX_PIT_MODEL1 0x1DE000
#define FIX_PIT_FACE   0x30E000
#define FIX_SEL_MODEL  0x323000
#define FIX_SEL_FACE   0x3C6000
#define FIX_SEL_MODEL2 0x55C000 /* the console modes' second select model */
#define FIX_WIN_MODEL  0x471000
#define FIX_OPT_MODEL0 0x510000
#define FIX_OPT_MODEL1 0x535000
#else
#define FIX_WIP_MODEL  0x030000
#define FIX_EFT_MODEL  0x050000
#define FIX_PIT_MODEL0 0x130000
#define FIX_PIT_MODEL1 0x1E0000
#define FIX_PIT_FACE   0x310000
#define FIX_SEL_MODEL  0x330000
#define FIX_SEL_FACE   0x3E0000
#endif

void release_tex_all(void);
void load_sel_face(char tex, char fac, char type);
void sel_load_model(void);
void load_req_player(PLW *pl, int pl_type);

void load_pit_face(char tex, char fac);
void load_cpy_player(PLW *pl, int pl_type);
void pit_load_model3(void);
void pit_load_model(void);
void load_tex_player(PLW *pl);
void load_req_player3(int p1_type, int p2_type);
void load_player(PLW *pl);
void eft_load_model2(void);
void eft_load_model(void);
void staff_load_model(void);
void end_load_model(void);
void bak_load_model(void);
void wip_load_model(void);
void rnk_load_model(void);
void con_load_model(void);
void win_load_model(void);
void pit_load_model2(void);
#ifdef TARGET_PS2
void opt_load_model(unsigned char no);
#endif
void *GetLinkFileAddress(void *adrs, int file_no);
void logo_tex_set(int texid, int type);
void logo_load_req(int fid);
void mkTexture(int fid, int texid, int type);
void win_load_file(int tex_id, unsigned char seq);
int load_file_mdl(void *buf, int no);
int load_texlist3(int m_adr, int tex_id, int type);
int load_texlist2(int texlist, int tex_id, int type);
int load_texlist(TEX_LIST *texlist, int tex_id, int type);
void release_texture(int id, int num);
#endif
