/* loader: reads the fighters', models' and textures' files from disc and sets them up. */
#include "player.h"
#include "system.h"
#include "sysdemo.h"
#include "work.h"
#include "model.h"
#include "o_sub0.h"
#include "adxsub.h"
#include "sound.h"
#include "mtrans.h"
#include "flps2asm.h"
#include "flps2etc.h"
#include "flps2vram.h"
#include "loader.h"

/* the model files of the staff roll, the continue and the ranking, and the first win picture */
#ifdef TARGET_OVERSEAS
#define FILE_STAFF_MODEL 0xE
#define FILE_CON_MODEL   0x7
#define FILE_RNK_MODEL   0x8
#define FILE_WIN_PIC     0x8D
#else
#define FILE_STAFF_MODEL 0xA
#define FILE_CON_MODEL   0x5
#define FILE_RNK_MODEL   0x6
#define FILE_WIN_PIC     0x8E
#endif

/* the address of file no in a pack that opens with each file's offset */
#define PACK_FILE(pack, no) ((void *)((char *)(pack) + ((int *)(pack))[no]))

/* a fighter's data and the sounds after it take this much of the free work area */
#define PL_RAM_SIZE 0x368000

/* the ending's models and their hierarchies, by character */
#ifdef TARGET_OVERSEAS
int end_model_data[23] = {
    0x5B, 0x5D, 0x5F, 0x61, 0x63, 0x65, 0x67, 0x69, 0x6B, 0x6D, 0x6F, 0x71,
    0x73, 0x81, 0x75, 0x77, 0x79, 0x7B, 0x7D, 0x7F, 0x85, 0x87, 0x83,
};

int end_hierarchy_data[23] = {
    0x5A, 0x5C, 0x5E, 0x60, 0x62, 0x64, 0x66, 0x68, 0x6A, 0x6C, 0x6E, 0x70,
    0x72, 0x80, 0x74, 0x76, 0x78, 0x7A, 0x7C, 0x7E, 0x84, 0x86, 0x82,
};
#else
int end_model_data[23] = {
    0x58, 0x5A, 0x5C, 0x5E, 0x60, 0x62, 0x64, 0x66, 0x68, 0x6A, 0x6C, 0x6E,
    0x70, 0x7E, 0x72, 0x74, 0x76, 0x78, 0x7A, 0x7C, 0x82, 0x84, 0x80,
};

int end_hierarchy_data[23] = {
    0x57, 0x59, 0x5B, 0x5D, 0x5F, 0x61, 0x63, 0x65, 0x67, 0x69, 0x6B, 0x6D,
    0x6F, 0x7D, 0x71, 0x73, 0x75, 0x77, 0x79, 0x7B, 0x81, 0x83, 0x7F,
};
#endif

#ifdef TARGET_OVERSEAS
/* the ending models' textures, by character */
static int ED00_TEX[2] = { 0x27, 0x28 };
static int ED01_TEX[2] = { 0x29, 0x2A };
static int ED02_TEX[2] = { 0x2B, 0x2C };
static int ED03_TEX[2] = { 0x2D, 0x2E };
static int ED04_TEX[2] = { 0x2F, 0x30 };
static int ED05_TEX[2] = { 0x31, 0x32 };
static int ED06_TEX[2] = { 0x33, 0x34 };
static int ED07_TEX[2] = { 0x35, 0x36 };
static int ED08_TEX[2] = { 0x37, 0x38 };
static int ED09_TEX[2] = { 0x39, 0x3A };
static int ED10_TEX[2] = { 0x3B, 0x3C };
static int ED11_TEX[2] = { 0x3D, 0x3E };
static int ED12_TEX[2] = { 0x3F, 0x40 };
static int ED13_TEX[2] = { 0x41, 0x42 };
static int ED14_TEX[2] = { 0x43, 0x44 };
static int ED15_TEX[2] = { 0x45, 0x46 };
static int ED16_TEX[2] = { 0x47, 0x48 };
static int ED17_TEX[2] = { 0x49, 0x4A };
static int ED18_TEX[2] = { 0x4B, 0x4C };
static int ED19_TEX[2] = { 0x4D, 0x4E };
static int ED20_TEX[2] = { 0x4F, 0x50 };
static int ED21_TEX[3] = { 0x51, 0x52, 0x53 };
static int ED22_TEX[2] = { 0x54, 0x55 };

TEX_LIST END_TEX[23] = {
    { 2, ED00_TEX }, { 2, ED01_TEX }, { 2, ED02_TEX }, { 2, ED03_TEX }, { 2, ED04_TEX }, { 2, ED05_TEX },
    { 2, ED06_TEX }, { 2, ED07_TEX }, { 2, ED08_TEX }, { 2, ED09_TEX }, { 2, ED10_TEX }, { 2, ED11_TEX },
    { 2, ED12_TEX }, { 2, ED13_TEX }, { 2, ED14_TEX }, { 2, ED15_TEX }, { 2, ED16_TEX }, { 2, ED17_TEX },
    { 2, ED18_TEX }, { 2, ED19_TEX }, { 2, ED20_TEX }, { 3, ED21_TEX }, { 2, ED22_TEX },
};

/* the texture files load_texlist reads, by number */
int filedef[86] = {
    0x113, 0x114, 0x115, 0x116, 0x117, 0x118, 0x119, 0x11A, 0x11B, 0x11C, 0x11D, 0x11E,
    0x11F, 0x120, 0x121, 0x122, 0x123, 0x124, 0x125, 0x126, 0x127, 0x128, 0x129, 0x12A,
    0x12B, 0x12C, 0x12D, 0x12E, 0x12F, 0x130, 0x131, 0x132, 0x133, 0x134, 0x135, 0x136,
    0x137, 0x138, 0x139, 0x13A, 0x13B, 0x13C, 0x13D, 0x13E, 0x13F, 0x140, 0x141, 0x142,
    0x143, 0x144, 0x145, 0x146, 0x147, 0x148, 0x149, 0x14A, 0x14B, 0x14C, 0x14D, 0x14E,
    0x14F, 0x150, 0x151, 0x152, 0x153, 0x154, 0x155, 0x156, 0x157, 0x158, 0x159, 0x15A,
    0x15B, 0x15C, 0x15D, 0x15E, 0x15F, 0x160, 0x161, 0x162, 0x163, 0x164, 0x165, 0x166,
    0x167, 0x168,
};

#else
/* the ending models' textures, by character */
static int ED00_TEX[2] = { 0x39, 0x3A };
static int ED01_TEX[2] = { 0x3B, 0x3C };
static int ED02_TEX[2] = { 0x3D, 0x3E };
static int ED03_TEX[2] = { 0x3F, 0x40 };
static int ED04_TEX[2] = { 0x41, 0x42 };
static int ED05_TEX[2] = { 0x43, 0x44 };
static int ED06_TEX[2] = { 0x45, 0x46 };
static int ED07_TEX[2] = { 0x47, 0x48 };
static int ED08_TEX[2] = { 0x49, 0x4A };
static int ED09_TEX[2] = { 0x4B, 0x4C };
static int ED10_TEX[2] = { 0x4D, 0x4E };
static int ED11_TEX[2] = { 0x4F, 0x50 };
static int ED12_TEX[2] = { 0x51, 0x52 };
static int ED13_TEX[2] = { 0x53, 0x54 };
static int ED14_TEX[2] = { 0x55, 0x56 };
static int ED15_TEX[2] = { 0x57, 0x58 };
static int ED16_TEX[2] = { 0x59, 0x5A };
static int ED17_TEX[2] = { 0x5B, 0x5C };
static int ED18_TEX[2] = { 0x5D, 0x5E };
static int ED19_TEX[2] = { 0x5F, 0x60 };
static int ED20_TEX[2] = { 0x61, 0x62 };
#ifdef TARGET_JP
static int ED21_TEX[3] = { 0x63, 0x64, 0x65 }; /* a third texture, as on the overseas discs */
static int ED22_TEX[2] = { 0x66, 0x67 };
#else
static int ED21_TEX[2] = { 0x63, 0x64 };
static int ED22_TEX[2] = { 0x65, 0x66 };
#endif

TEX_LIST END_TEX[23] = {
    { 2, ED00_TEX }, { 2, ED01_TEX }, { 2, ED02_TEX }, { 2, ED03_TEX }, { 2, ED04_TEX }, { 2, ED05_TEX },
    { 2, ED06_TEX }, { 2, ED07_TEX }, { 2, ED08_TEX }, { 2, ED09_TEX }, { 2, ED10_TEX }, { 2, ED11_TEX },
    { 2, ED12_TEX }, { 2, ED13_TEX }, { 2, ED14_TEX }, { 2, ED15_TEX }, { 2, ED16_TEX }, { 2, ED17_TEX },
#ifdef TARGET_JP
    { 2, ED18_TEX }, { 2, ED19_TEX }, { 2, ED20_TEX }, { 3, ED21_TEX }, { 2, ED22_TEX },
#else
    { 2, ED18_TEX }, { 2, ED19_TEX }, { 2, ED20_TEX }, { 2, ED21_TEX }, { 2, ED22_TEX },
#endif
};

/* the texture files load_texlist reads, by number */
#ifdef TARGET_JP
int filedef[104] = {
#else
int filedef[103] = {
#endif
    0x114, 0x115, 0x116, 0x117, 0x118, 0x119, 0x11A, 0x11B, 0x11C, 0x11D, 0x11E, 0x11F,
    0x120, 0x121, 0x122, 0x123, 0x124, 0x125, 0x126, 0x127, 0x128, 0x129, 0x12A, 0x12B,
    0x12C, 0x12D, 0x12E, 0x12F, 0x130, 0x131, 0x132, 0x133, 0x134, 0x135, 0x136, 0x137,
    0x138, 0x139, 0x13A, 0x13B, 0x13C, 0x13D, 0x13E, 0x13F, 0x140, 0x141, 0x142, 0x143,
    0x144, 0x145, 0x146, 0x147, 0x148, 0x149, 0x14A, 0x14B, 0x14C, 0x14D, 0x14E, 0x14F,
    0x150, 0x151, 0x152, 0x153, 0x154, 0x155, 0x156, 0x157, 0x158, 0x159, 0x15A, 0x15B,
    0x15C, 0x15D, 0x15E, 0x15F, 0x160, 0x161, 0x162, 0x163, 0x164, 0x165, 0x166, 0x167,
    0x168, 0x169, 0x16A, 0x16B, 0x16C, 0x16D, 0x16E, 0x16F, 0x170, 0x171, 0x172, 0x173,
    0x174, 0x175, 0x176, 0x177, 0x178, 0x179, 0x17A,
#ifdef TARGET_JP
    0x17B,
#endif
};

#endif
/* the flags flCreateTextureFromTim2_mem takes for each type of texture */
static unsigned int f_type[2] = { 4, 3 };

/* the system's texture files: logo_load_req and mkTexture's fid */
#ifdef TARGET_US
short filedef_sys[3] = { 0, 0xAB, 0xAC };
#elif defined(TARGET_EU)
short filedef_sys[3] = { 0, 0xA9, 0xAA };
#else
short filedef_sys[3] = { 0, 0xAA, 0xAB };
#endif

/* each character's data file */
#ifdef TARGET_OVERSEAS
const unsigned short pl_pak_tbl[PL_MAX] = {
    0x1B, 0x1B, 0x1C, 0x1D, 0x1E, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1F, 0x20, 0x1B, 0x1B, 0x1B, 0x1B,
    0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x1B, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x1B, 0x2E,
    0x1B, 0x1B, 0x2F, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x30, 0x31, 0x1B, 0x1B,
};
#else
const unsigned short pl_pak_tbl[PL_MAX] = {
    0x17, 0x17, 0x18, 0x19, 0x1A, 0x17, 0x17, 0x17, 0x17, 0x17, 0x1B, 0x1C, 0x17, 0x17, 0x17, 0x17,
    0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x17, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x17, 0x2A,
    0x17, 0x17, 0x2B, 0x17, 0x17, 0x17, 0x17, 0x17, 0x17, 0x17, 0x17, 0x17, 0x2C, 0x2D, 0x17, 0x17,
};
#endif

void load_player(PLW *pl)
{
    int pl_type;
    char *ram_ptr;

    pl_type = pl->pl_type_buff;
    pl->pl_type = pl_type;
    pl->chain_no = 0xFF;
    pl->table_bin = &pl_table_bin[pl->pl_id];
    pl->obj_color = pl->pl_id ? 8 : 0;
    if (pl_mt[0].mtid == pl_type) {
        ram_ptr = pl_mt[0].ram_adrs;
    } else if (pl_mt[1].mtid == pl_type) {
        ram_ptr = pl_mt[1].ram_adrs;
    } else {
        ram_ptr = RAM_FREE_WORK_START + pl->pl_id * PL_RAM_SIZE;
        if (ram_ptr == pl_mt[pl->pl_id ^ 1].ram_adrs) {
            ram_ptr = RAM_FREE_WORK_START + (pl->pl_id ^ 1) * PL_RAM_SIZE;
        }
        load_bin(pl_pak_tbl[pl_type] | AFS_DATA, ram_ptr);
        load_bin(pl_snd_tbl[pl_type + 1] | AFS_DATA, ram_ptr + PL_SND_OFFSET);
    }
    pl->ram_adrs = ram_ptr;
    pl_mt[pl->pl_id].ram_adrs = ram_ptr;
    pl_mt[pl->pl_id].mtid = pl_type;
    load_tex_player(pl);
}

void load_req_player(PLW *pl, int pl_type)
{
    char *ram_ptr;

    pl->pl_type = pl_type;
    pl->chain_no = 0xFF;
    pl->table_bin = &pl_table_bin[pl->pl_id];
    pl->obj_color = pl->pl_id ? 8 : 0;
    if (pl_mt[0].mtid == pl_type) {
        ram_ptr = pl_mt[0].ram_adrs;
    } else if (pl_mt[1].mtid == pl_type) {
        ram_ptr = pl_mt[1].ram_adrs;
    } else {
        ram_ptr = RAM_FREE_WORK_START + pl->pl_id * PL_RAM_SIZE;
        if (ram_ptr == pl_mt[pl->pl_id ^ 1].ram_adrs) {
            ram_ptr = RAM_FREE_WORK_START + (pl->pl_id ^ 1) * PL_RAM_SIZE;
        }
        load_bin_req(pl_pak_tbl[pl_type] | AFS_DATA, ram_ptr);
        load_bin_req(pl_snd_tbl[pl_type + 1] | AFS_DATA, ram_ptr + PL_SND_OFFSET);
    }
    pl->ram_adrs = ram_ptr;
    pl_mt[pl->pl_id].ram_adrs = ram_ptr;
    pl_mt[pl->pl_id].mtid = pl_type;
}

void load_req_player3(int p1_type, int p2_type)
{
    char *ram_ptr;
    int i;
    int pl_type;
    int old_mtid;
    char *old_adrs;

    old_mtid = -1;
    old_adrs = 0;
    for (i = 0; i < 2; i++) {
        pl_type = i ? p2_type : p1_type;
        if (pl_mt[0].mtid == pl_type) {
            ram_ptr = pl_mt[0].ram_adrs;
        } else if (pl_mt[1].mtid == pl_type) {
            ram_ptr = pl_mt[1].ram_adrs;
        } else if (old_mtid == pl_type) {
            ram_ptr = old_adrs;
        } else {
            ram_ptr = RAM_FREE_WORK_START + player_work[i].pl_id * PL_RAM_SIZE;
            if (ram_ptr == pl_mt[player_work[i].pl_id ^ 1].ram_adrs) {
                ram_ptr = RAM_FREE_WORK_START + (player_work[i].pl_id ^ 1) * PL_RAM_SIZE;
            }
            load_bin_req(pl_pak_tbl[pl_type] | AFS_DATA, mdl_load_ptr);
            load_bin_req(pl_snd_tbl[pl_type + 1] | AFS_DATA, (char *)mdl_load_ptr + PL_SND_OFFSET);
            pl_mt[player_work[i].pl_id].req_load = -1;
        }
        old_mtid = pl_mt[player_work[i].pl_id].mtid;
        old_adrs = pl_mt[player_work[i].pl_id].ram_adrs;
        player_work[i].ram_adrs = ram_ptr;
        pl_mt[player_work[i].pl_id].ram_adrs = ram_ptr;
        pl_mt[player_work[i].pl_id].mtid = pl_type;
        if (pl_mt[0].req_load | pl_mt[1].req_load) {
            break;
        }
    }
}

void load_cpy_player(PLW *pl, int pl_type)
{
    pl->pl_type = pl_type;
    pl->chain_no = 0xFF;
    pl->table_bin = &pl_table_bin[pl->pl_id];
    pl->obj_color = pl->pl_id ? 8 : 0;
    flPS2_Mem_move64(mdl_load_ptr, pl->ram_adrs, PL_RAM_SIZE / 64);
    pl_mt[pl->pl_id].req_load = 0;
}

void release_tex_all(void)
{
    int i;

    for (i = 0; i < 512; i++) {
        if (mem_tex[i]) {
            if (mem_tex[i] & 0xFFFF0000) {
                if (flReleasePaletteHandle((mem_tex[i] & 0xFFFF0000) >> 16) == 1) {
                    mem_tex[i] &= 0xFFFF;
                }
            }
            if (flReleaseTextureHandle(mem_tex[i] & 0xFFFF) == 1) {
                mem_tex[i] &= 0xFFFF0000;
            }
        }
    }
}

void release_texture(int id, int num)
{
    int i;

    for (i = 0; i < num; i++, id++) {
        if (mem_tex[id]) {
            if (mem_tex[id] & 0xFFFF0000) {
                if (flReleasePaletteHandle((mem_tex[id] & 0xFFFF0000) >> 16) == 1) {
                    mem_tex[id] &= 0xFFFF;
                }
            }
            if (flReleaseTextureHandle(mem_tex[id] & 0xFFFF) == 1) {
                mem_tex[id] &= 0xFFFF0000;
            }
        }
    }
}

int load_texlist(TEX_LIST *texlist, int tex_id, int type)
{
    int i;
    int num;
    int *fid;
    char *adrs;

    adrs = data_load_ptr;
    num = texlist->num;
    if (num > 50) {
        num = 50;
    }
    fid = texlist->tex_no;
    for (i = 0; i < num; i++) {
        load_bin(filedef[*fid] | AFS_DATA, adrs);
        mem_tex[tex_id++] = flCreateTextureFromTim2_mem(adrs, f_type[0]);
        fid++;
    }
    return num;
}

int load_texlist2(int texlist, int tex_id, int type)
{
    int i;
    int num;
    char *adrs;

    adrs = data_load_ptr;
    if (type) {
        adrs = mdl_load_ptr;
    } else {
        load_bin(texlist | AFS_DATA, adrs);
    }
    num = *(int *)adrs;
    if (num > 50) {
        num = 50;
    }
    for (i = 0; i < num; i++) {
        mem_tex[tex_id++] = flCreateTextureFromTim2_mem(PACK_FILE(adrs, i * 2 + 1), f_type[0]);
    }
    return num;
}

int load_texlist3(int m_adr, int tex_id, int type)
{
    int i;
    int num;

    num = *(int *)m_adr;
    if (num > 50) {
        num = 50;
    }
    for (i = 2; i < num; i++) {
        mem_tex[tex_id++] = flCreateTextureFromTim2_mem(PACK_FILE(m_adr, i * 2 + 1), f_type[0]);
    }
    return num - 2;
}

int load_file_mdl(void *buf, int no)
{
    return load_bin(no | AFS_DATA, buf);
}

void win_load_file(int tex_id, unsigned char seq)
{
    int no;

    if (seq == 0) {
        if (player_work[Sys->win_player].pl_new_type == 8) {
            no = 23;
        } else {
            no = player_work[Sys->win_player].pl_new_type;
        }
    } else if (player_work[Sys->win_player].pl_new_type != player_work[Sys->win_player].pl_new_buff[0]) {
        no = player_work[Sys->win_player].pl_new_buff[0];
    } else {
        no = player_work[Sys->win_player].pl_new_buff[1];
    }
    load_bin((no + FILE_WIN_PIC) | AFS_DATA, data_load_ptr);
    mem_tex[tex_id] = flCreateTextureFromTim2_mem(data_load_ptr, f_type[0]);
}

void mkTexture(int fid, int texid, int type)
{
    char *adrs;

    adrs = data_load_ptr;
    load_bin(filedef_sys[fid] | AFS_DATA, adrs);
    mem_tex[texid] = flCreateTextureFromTim2_mem(adrs, f_type[type]);
}

void logo_load_req(int fid)
{
    load_bin_req(filedef_sys[fid] | AFS_DATA, data_load_ptr);
}

void logo_tex_set(int texid, int type)
{
    mem_tex[texid] = flCreateTextureFromTim2_mem(data_load_ptr, f_type[type]);
}

void *GetLinkFileAddress(void *adrs, int file_no)
{
    return PACK_FILE(adrs, file_no * 2 + 1);
}

void load_tex_player(PLW *pl)
{
    char *em_ptr = pl->ram_adrs;
    TBL_BIN *bin;

    pl_mt[pl->pl_id].ram_adrs = em_ptr;
    bin = pl->table_bin;
    pl->ram_adrs = PACK_FILE(em_ptr, 1);
    bin->bin_tbl = PACK_FILE(em_ptr, 3);
    bin->bin_hit = PACK_FILE(em_ptr, 5);
    em_ptr = PACK_FILE(em_ptr, 7);
    bin->bin_tem = em_ptr;
    bin->bin_emt = PACK_FILE(em_ptr, 0);
    bin->bin_ema = PACK_FILE(em_ptr, 1);
    bin->bin_emy = PACK_FILE(em_ptr, 2);
    bin->bin_eme = PACK_FILE(em_ptr, 3);
    bin->bin_emr = PACK_FILE(em_ptr, 4);
    bin->bin_eml = PACK_FILE(em_ptr, 5);
    bin->bin_em0 = PACK_FILE(em_ptr, 6);
    bin->bin_em1 = PACK_FILE(em_ptr, 7);
    pl_mt[pl->pl_id].bin_top = (unsigned int *)pl->ram_adrs;
    pl_mt[pl->pl_id].mtid = pl->pl_type_buff;
    pl_mt[pl->pl_id].mtpl = pl->pl_color_buff;
    flMeltTransChangeData(&pl_mt[pl->pl_id], pl->table_bin->bin_bin);
}

void pit_load_model(void)
{
    int i;
    int cnt;
    int tex;
    MDLW *w;
    void *adrs;

    tex = 0;
    for (cnt = 0; cnt < 2; cnt++) {
        if (cnt) {
            adrs = FIX_FREE_WORK_START + FIX_PIT_MODEL1;
        } else {
            adrs = FIX_FREE_WORK_START + FIX_PIT_MODEL0;
        }
        i = get_start_mdlw(1);
        if (i < 0) {
            return;
        }
        pit_mdlw_top[cnt] = (short)i;
        pit_mdlw_ptr[cnt] = get_mdlw_ptr(i);
        set_used_mdlw(i, 1);
        w = model_work_set2(i, (unsigned int)adrs, tex + 0x80, 0);
        tex += w->tex_ctr;
    }
    load_pit_face(3, player_work[0].pl_new_type);
    load_pit_face(4, player_work[1].pl_new_type);
    load_pit_face(5, player_work[0].pl_new_buff[0]);
    load_pit_face(6, player_work[0].pl_new_buff[1]);
    load_pit_face(7, player_work[1].pl_new_buff[0]);
    load_pit_face(8, player_work[1].pl_new_buff[1]);
}

void pit_load_model3(void)
{
    int i;
    int cnt;
    int tex;
    MDLW *w;
    unsigned int m_adr;

    tex = 0;
    for (cnt = 0; cnt < 2; cnt++) {
        if (cnt) {
            m_adr = (unsigned int)(FIX_FREE_WORK_START + FIX_PIT_MODEL1);
        } else {
            m_adr = (unsigned int)(FIX_FREE_WORK_START + FIX_PIT_MODEL0);
        }
        i = get_start_mdlw(1);
        if (i < 0) {
            return;
        }
        pit_mdlw_top[cnt] = (short)i;
        pit_mdlw_ptr[cnt] = get_mdlw_ptr(i);
        set_used_mdlw(i, 1);
        w = model_work_set2(i, m_adr, tex + 0x80, 0);
        tex += w->tex_ctr;
    }
    load_pit_face(3, player_work[0].pl_new_type);
    load_pit_face(4, player_work[1].pl_new_type);
    load_pit_face(5, player_work[0].pl_new_buff[0]);
    load_pit_face(6, player_work[0].pl_new_buff[1]);
    load_pit_face(7, player_work[1].pl_new_buff[0]);
    load_pit_face(8, player_work[1].pl_new_buff[1]);
}

void pit_load_model2(void)
{
    int i;
    void *adrs;

    adrs = FIX_FREE_WORK_START + FIX_PIT_MODEL1;
    i = get_start_mdlw(1);
    if (i < 0) {
        return;
    }
    pit_mdlw_top[1] = (short)i;
    pit_mdlw_ptr[1] = get_mdlw_ptr(i);
    set_used_mdlw(i, 1);
    model_work_set2(i, (unsigned int)adrs, 0x80, 0);
}

void load_pit_face(char tex, char fac)
{
    PLContext con;
    int th;
    int i;
    unsigned char *dst;
    unsigned char *src;

    if (fac > 22) {
        fac = 0;
    }
    src = (unsigned char *)(FIX_FREE_WORK_START + FIX_PIT_FACE);
    Meltw(PACK_FILE(src, fac), data_load_ptr);
    th = mem_tex[0x80 + tex] & 0xFFFF;
    flLockTexture(0, th, &con, 3);
    src = data_load_ptr;
    src += 0x40;
    dst = con.ptr;
    for (i = 0; i < 0x1000; i++) {
        *dst++ = *src++;
    }
    flUnlockTexture(th);
    th = mem_tex[0x80 + tex] >> 16 & 0xFFFF;
    flLockPalette(0, th, &con, 3);
    dst = con.ptr;
    for (i = 0; i < 0x200; i++) {
        *dst++ = *src++;
    }
    flUnlockPalette(th);
}

void sel_load_model(void)
{
    int i;
    void *adrs;
#ifdef TARGET_PS2
    MDLW *w;
#endif

    bak_load_model();
    adrs = FIX_FREE_WORK_START + FIX_SEL_MODEL;
    i = get_start_mdlw(1);
    if (i < 0) {
        return;
    }
    sel_mdlw_top[0] = (short)i;
    sel_mdlw_ptr[0] = get_mdlw_ptr(i);
    set_used_mdlw(i, 1);
#ifdef TARGET_PS2
    w = model_work_set2(i, (unsigned int)adrs, 0xC0, 0);
    if (Sys->cs_mode_flag) {
        adrs = FIX_FREE_WORK_START + FIX_SEL_MODEL2;
        i = get_start_mdlw(1);
        if (i < 0) {
            return;
        }
        sel_mdlw_top[1] = (short)i;
        sel_mdlw_ptr[1] = get_mdlw_ptr(i);
        set_used_mdlw(i, 1);
        model_work_set2(i, (unsigned int)adrs, w->tex_ctr + 0xC0, 0);
    }
#else
    model_work_set2(i, (unsigned int)adrs, 0xC0, 0);
#endif
}

/* halves the alpha of a w by h block of 32-bit colours, as the PS2 takes 0x80 as opaque */
static void convert_alpha(char *p, short w, short h)
{
    short x;
    short y;
    unsigned char a;

    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++) {
            a = p[3];
            if (a == 0xFF) {
                a = 0x80;
            } else if (a != 0) {
                a >>= 1;
                if (a == 0) {
                    a = 1;
                }
            }
            p[3] = a;
            p += 4;
        }
    }
}

void load_sel_face(char tex, char fac, char type)
{
    PLContext con;
    int th;
    unsigned char *dst;
    char *src;

    if (fac > 22) {
        fac = 0;
    }
    src = FIX_FREE_WORK_START + FIX_SEL_FACE;
    Meltw(PACK_FILE(src, fac), data_load_ptr);
    if (type) {
        th = mem_tex[0x100 + tex] & 0xFFFF;
    } else {
        th = mem_tex[0xC0 + tex] & 0xFFFF;
    }
    flLockTexture(0, th, &con, 3);
    src = data_load_ptr;
    flPS2_Mem_move64(src + 0x40, con.ptr, 0x400);
    flUnlockTexture(th);
    if (type) {
        th = mem_tex[0x100 + tex] >> 16 & 0xFFFF;
    } else {
        th = mem_tex[0xC0 + tex] >> 16 & 0xFFFF;
    }
    flLockPalette(0, th, &con, 3);
    dst = con.ptr;
    convert_alpha(src + 0x10040, 16, 16);
    flPS2_Mem_move64(src + 0x10040, dst, 16);
    flUnlockPalette(th);
}

void eft_load_model(void)
{
    int i;
    void *adrs;

    adrs = FIX_FREE_WORK_START + FIX_EFT_MODEL;
    i = get_start_mdlw(1);
    if (i < 0) {
        return;
    }
    eft_mdlw_top[0] = (short)i;
    eft_mdlw_ptr[0] = get_mdlw_ptr(i);
    set_used_mdlw(i, 1);
    model_work_set2(i, (unsigned int)adrs, 0x180, 0);
}

void eft_load_model2(void)
{
    int i;
    void *adrs;

    adrs = FIX_FREE_WORK_START + FIX_EFT_MODEL;
    i = get_start_mdlw(1);
    if (i < 0) {
        return;
    }
    eft_mdlw_top[0] = (short)i;
    eft_mdlw_ptr[0] = get_mdlw_ptr(i);
    set_used_mdlw(i, 1);
    model_work_set2(i, (unsigned int)adrs, 0x180, 0);
}

void win_load_model(void)
{
    int i;
#ifdef TARGET_PS2
    void *adrs;

    adrs = FIX_FREE_WORK_START + FIX_WIN_MODEL;
#endif

    i = get_start_mdlw(1);
    if (i < 0) {
        return;
    }
    win_mdlw_top[1] = (short)i;
    win_mdlw_ptr[1] = get_mdlw_ptr(i);
    set_used_mdlw(i, 1);
#ifdef TARGET_PS2
    model_work_set3(i, (unsigned int)adrs, 0x100, 0);
#else
    model_work_set3(i, (unsigned int)mdl_load_ptr, 0x100, 0);
#endif
    bak_load_model();
}

void con_load_model(void)
{
    int i;

    bak_load_model();
    load_bin(FILE_CON_MODEL | AFS_DATA, mdl_load_ptr);
    i = get_start_mdlw(1);
    if (i < 0) {
        return;
    }
    win_mdlw_top[2] = (short)i;
    win_mdlw_ptr[2] = get_mdlw_ptr(i);
    set_used_mdlw(i, 1);
    model_work_set2(i, (unsigned int)mdl_load_ptr, 0x100, 0);
}

void rnk_load_model(void)
{
    int i;

    bak_load_model();
    load_bin(FILE_RNK_MODEL | AFS_DATA, arc_load_ptr);
    i = get_start_mdlw(1);
    if (i < 0) {
        return;
    }
    rnk_mdlw_top[1] = (short)i;
    rnk_mdlw_ptr[1] = get_mdlw_ptr(i);
    set_used_mdlw(i, 1);
    model_work_set2(i, (unsigned int)arc_load_ptr, 0x140, 0);
}

void wip_load_model(void)
{
    int i;
    void *adrs;

    adrs = FIX_FREE_WORK_START + FIX_WIP_MODEL;
    i = get_start_mdlw(1);
    if (i < 0) {
        return;
    }
    wip_mdlw_top[0] = (short)i;
    wip_mdlw_ptr[0] = get_mdlw_ptr(i);
    set_used_mdlw(i, 1);
    model_work_set2(i, (unsigned int)adrs, 0, 0);
}

/* inlined in rnk_load_model, con_load_model, win_load_model and sel_load_model */
#pragma auto_inline on
void bak_load_model(void)
{
    int i;
    void *adrs;

    adrs = FIX_FREE_WORK_START;
    i = get_start_mdlw(1);
    if (i < 0) {
        return;
    }
    bak_mdlw_top = (short)i;
    bak_mdlw_ptr = get_mdlw_ptr(i);
    set_used_mdlw(i, 1);
    model_work_set2(i, (unsigned int)adrs, 0x80, 0);
}
#pragma auto_inline reset

void end_load_model(void)
{
    int i;
    int cnt;
    int tex;
    char *model;
    char *hierarchy;
    MDLW *w;
    PLW *pw;

    pw = &player_work[Sys->win_player];
    model = mdl_load_ptr;
    hierarchy = model + 0x128000;
    tex = 0;
    for (cnt = 0; cnt < 2; cnt++) {
        unsigned char chr = pw->pl_new_buff[cnt];

        load_bin(end_model_data[chr] | AFS_DATA, model);
        load_bin(end_hierarchy_data[chr] | AFS_DATA, hierarchy);
        i = get_start_mdlw(1);
        if (i < 0) {
            return;
        }
        end_mdlw_top[cnt] = (short)i;
        end_mdlw_ptr[cnt] = get_mdlw_ptr(i);
        set_used_mdlw(i, 1);
        w = model_work_set(i, (unsigned int)mdl_load_ptr, tex + 0x40, &END_TEX[chr], 0);
        tex += w->tex_ctr;
    }
}

/* the staff roll's models, in the first of end_mdlw */
void staff_load_model(void)
{
    int i;

    load_bin(FILE_STAFF_MODEL | AFS_DATA, mdl_load_ptr);
    i = get_start_mdlw(1);
    if (i < 0) {
        return;
    }
    end_mdlw_top[0] = (short)i;
    end_mdlw_ptr[0] = get_mdlw_ptr(i);
    set_used_mdlw(i, 1);
    model_work_set2(i, (unsigned int)mdl_load_ptr, 0x40, 0);
}

#ifdef TARGET_PS2
/* the option menu's model no, with no 6 and 8 a second model after it; no 6's are kept loaded */
void opt_load_model(unsigned char no)
{
#ifdef TARGET_OVERSEAS
    int mdl_tbl[12] = { 0xF, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A };
#else
    int mdl_tbl[12] = { 0xB, 0xC, 0xD, 0xE, 0xF, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16 };
#endif
    int i;
    MDLW *w;
    void *adrs;

    if (no != 6) {
        adrs = mdl_load_ptr;
        load_bin(mdl_tbl[no] | AFS_DATA, adrs);
    } else {
        adrs = FIX_FREE_WORK_START + FIX_OPT_MODEL0;
    }
    i = get_start_mdlw(1);
    if (i < 0) {
        return;
    }
    opt_mdlw_top[0] = (short)i;
    opt_mdlw_ptr[0] = get_mdlw_ptr(i);
    set_used_mdlw(i, 1);
    if (no == 11) {
        w = model_work_set2(i, (unsigned int)adrs, 0, 0);
    } else {
        w = model_work_set2(i, (unsigned int)adrs, 0x1C0, 0);
    }
    if (no == 6 || no == 8) {
        if (no != 6) {
            load_bin(mdl_tbl[no + 1] | AFS_DATA, adrs);
        } else {
            adrs = FIX_FREE_WORK_START + FIX_OPT_MODEL1;
        }
        i = get_start_mdlw(1);
        if (i < 0) {
            return;
        }
        opt_mdlw_top[1] = (short)i;
        opt_mdlw_ptr[1] = get_mdlw_ptr(i);
        set_used_mdlw(i, 1);
        model_work_set2(i, (unsigned int)adrs, w->tex_ctr + 0x1C0, 0);
    }
}
#endif
