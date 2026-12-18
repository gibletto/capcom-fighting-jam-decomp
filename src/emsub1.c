/* emsub1: the computer opponent's script reader and the moves it drives. */
#include "player.h"
#include "system.h"
#include "o_sub0.h"
#include "plsub1.h"
#include "em_data.h"
#include "emdef.h"
#include "enemy.h"
#include "eft.h"
#include "o_sub2.h"
#include "q_sound.h"
#include "key.h"
#include "stdlib.h"
#include "emsub1.h"

#pragma inline_depth(4)

/* MW lays .bss out last declared first. */
unsigned short *a0;
unsigned short a0_cnt;
unsigned short a0_cnt2;
unsigned short a0_rem;
char d5_w;
unsigned char d6_w;
char em_err_w[2];
unsigned short *lib_ptr[2];
char em_dmm;
unsigned short em_err_w2[2];

static void em_taiki(PLW *pl_w);
static void em_atack(PLW *pl_w);
static void em_yoke(PLW *pl_w);
static void yoke_reset(PLW *pl_w);
static void em_eye(PLW *pl_w);
static int eye_routine_ck(PLW *pl_w);
static void em_read(PLW *pl_w);
static void next_read(PLW *pl_w);
static inline void next_read_sub(PLW *pl_w);
static void next_read0(PLW *pl_w);
static void next_read1(PLW *pl_w);
static void next_read2(PLW *pl_w);
static void em_read_sub(PLW *pl_w);
static void em_read0(PLW *pl_w);
static void read00(PLW *pl_w);
static void read01(PLW *pl_w);
static void read02(PLW *pl_w);
static void read03(PLW *pl_w);
static void read04(PLW *pl_w);
static void read05(PLW *pl_w);
static void read06(PLW *pl_w);
static void read07(PLW *pl_w);
static void read08(PLW *pl_w);
static void read09(PLW *pl_w);
static void read0a(PLW *pl_w);
static void read0b(PLW *pl_w);
static void read0c(PLW *pl_w);
static void read0d(PLW *pl_w);
static void read0e(PLW *pl_w);
static void read0f(PLW *pl_w);
static void read010(PLW *pl_w);
static void read011(PLW *pl_w);
static void read012(PLW *pl_w);
static void em_read1(PLW *pl_w);
static void read10(PLW *pl_w);
static void read11(PLW *pl_w);
static void read12(PLW *pl_w);
static void read13(PLW *pl_w);
static void read14(PLW *pl_w);
static void read15(PLW *pl_w);
static void read16(PLW *pl_w);
static void read17(PLW *pl_w);
static void read18(PLW *pl_w);
static void read19(PLW *pl_w);
static void read1a(PLW *pl_w);
static void read1b(PLW *pl_w);
static void read1c(PLW *pl_w);
static void em_read2(PLW *pl_w);
static void read20(PLW *pl_w);
static void read22(PLW *pl_w);
static void read23(PLW *pl_w);
static void em_read3(PLW *pl_w);
static void read30(PLW *pl_w);
static void read31(PLW *pl_w);
static void read32(PLW *pl_w);
static void read33(PLW *pl_w);
static void em_read4(PLW *pl_w);
static void em_read5(PLW *pl_w);
static void em_read50(PLW *pl_w);
static void em_read51(PLW *pl_w);
static void em_read6(PLW *pl_w);
static void em_read60(PLW *pl_w);
static void em_read600(PLW *pl_w);
static void em_read601(PLW *pl_w);
static void em_read602(PLW *pl_w);
static void em_read603(PLW *pl_w);
static void em_read604(PLW *pl_w);
static void em_read605(PLW *pl_w);
static void em_read606(PLW *pl_w);
static void em_read607(PLW *pl_w);
static void em_read608(PLW *pl_w);
static void em_read609(PLW *pl_w);
static void em_read60a(PLW *pl_w);
static void em_read60b(PLW *pl_w);
static void em_read60c(PLW *pl_w);
static void em_read60d(PLW *pl_w);
static void em_read60e(PLW *pl_w);
static void em_read60f(PLW *pl_w);
static void em_read610(PLW *pl_w);
static void em_read611(PLW *pl_w);
static void em_read612(PLW *pl_w);
static void em_read613(PLW *pl_w);
static void em_read614(PLW *pl_w);
static void em_read615(PLW *pl_w);
static void em_read616(PLW *pl_w);
static void em_read617(PLW *pl_w);
static void em_read618(PLW *pl_w);
static void em_read619(PLW *pl_w);
static void em_read61a(PLW *pl_w);
static void em_read61b(PLW *pl_w);
static void em_read61c(PLW *pl_w);
static void em_read61d(PLW *pl_w);
static void em_read61e(PLW *pl_w);
static void em_read626(PLW *pl_w);
static void em_read627(PLW *pl_w);
static void em_read628(PLW *pl_w);
static void em_read629(PLW *pl_w);
static void em_read62a(PLW *pl_w);
static void em_read62b(PLW *pl_w);
static void em_read6_dm(PLW *pl_w);
static void em_read61(PLW *pl_w);
static void em_read62(PLW *pl_w);
static void if_read_sub(PLW *pl_w);
static void if_read0(PLW *pl_w);
static void if_read1(PLW *pl_w);
static void if_read2(PLW *pl_w);
static void if_read3(PLW *pl_w);
static void if_read6(PLW *pl_w);
static void if_read60(PLW *pl_w);
static void if_read61(PLW *pl_w);
static void if_read62(PLW *pl_w);
static void if_read7(PLW *pl_w);
static void if_read9(PLW *pl_w);
static void if_reada(PLW *pl_w);
static void if_reada0(PLW *pl_w);
static void if_reada2(PLW *pl_w);
static void if_readc(PLW *pl_w);
static void em_read7(PLW *pl_w);
static void em_read70(PLW *pl_w);
static void em_read71(PLW *pl_w);
static void em_read8(PLW *pl_w);
static void em_read9(PLW *pl_w);
static void em_read90(PLW *pl_w);
static void em_read91(PLW *pl_w);
static void em_read92(PLW *pl_w);
static void em_read93(PLW *pl_w);
static void em_reada(PLW *pl_w);
static void em_reada0(PLW *pl_w);
static void em_reada1(PLW *pl_w);
static void em_reada00(PLW *pl_w);
static void em_reada01(PLW *pl_w);
static void em_reada02(PLW *pl_w);
static void em_reada03(PLW *pl_w);
static void em_reada04(PLW *pl_w);
static void em_reada05(PLW *pl_w);
static void em_reada06(PLW *pl_w);
static void em_reada07(PLW *pl_w);
static void em_reada08(PLW *pl_w);
static void em_reada09(PLW *pl_w);
static void em_reada0a(PLW *pl_w);
static void em_reada0b(PLW *pl_w);
static void em_reada0c(PLW *pl_w);
static void em_reada0d(PLW *pl_w);
static void em_reada0e(PLW *pl_w);
static void em_reada0f(PLW *pl_w);
static void em_reada10(PLW *pl_w);
static void em_reada11(PLW *pl_w);
static void em_reada12(PLW *pl_w);
static void em_reada13(PLW *pl_w);
static void em_reada14(PLW *pl_w);
static void em_reada15(PLW *pl_w);
static void em_reada16(PLW *pl_w);
static void em_reada17(PLW *pl_w);
static void em_reada18(PLW *pl_w);
static void em_reada19(PLW *pl_w);
static void em_reada1a(PLW *pl_w);
static void em_reada1b(PLW *pl_w);
static void em_reada1c(PLW *pl_w);
static void em_reada1d(PLW *pl_w);
static void em_reada1e(PLW *pl_w);
static void em_reada2(PLW *pl_w);
static void em_reada3(PLW *pl_w);
static void em_reada4(PLW *pl_w);
static void em_readb(PLW *pl_w);
static void em_readc(PLW *pl_w);
static void sw_case_seek(PLW *pl_w);
static void sw_end_seek(PLW *pl_w);
static void sw_read_sub(PLW *pl_w);
static void sw_read0(PLW *pl_w);
static void sw_read1(PLW *pl_w);
static void sw_read2(PLW *pl_w);
static void sw_read3(PLW *pl_w);
static void sw_read6(PLW *pl_w);
static void sw_read7(PLW *pl_w);
static void sw_read9(PLW *pl_w);
static void sw_reada(PLW *pl_w);
static void es_read_sub(PLW *pl_w);
static void es_read0(PLW *pl_w);
static void es_read1(PLW *pl_w);
static void es_read2(PLW *pl_w);
static void es_read3(PLW *pl_w);
static void es_read6(PLW *pl_w);
static void es_read7(PLW *pl_w);
static void es_read9(PLW *pl_w);
static void es_reada(PLW *pl_w);
static inline void em_move(PLW *pl_w);
static void em_move0(PLW *pl_w);
static void em_move00(PLW *pl_w);
static void em_move01(PLW *pl_w);
static void em_move02(PLW *pl_w);
static void em_move03(PLW *pl_w);
static void em_move04(PLW *pl_w);
static void em_move05(PLW *pl_w);
static void em_move06(PLW *pl_w);
static void em_move07(PLW *pl_w);
static void em_move08(PLW *pl_w);
static void em_move09(PLW *pl_w);
static void em_move0a(PLW *pl_w);
static void em_move0b(PLW *pl_w);
static void em_move0c(PLW *pl_w);
static void em_move0d(PLW *pl_w);
static void em_move1(PLW *pl_w);
static int walk_stop_check(PLW *pl_w);
static void em_move10(PLW *pl_w);
static void em_move11(PLW *pl_w);
static void em_move12(PLW *pl_w);
static void em_move13(PLW *pl_w);
static void em_move15(PLW *pl_w);
static void em_move16(PLW *pl_w);
static void em_move17(PLW *pl_w);
static void em_move18(PLW *pl_w);
static void em_move19(PLW *pl_w);
static void em_move1a(PLW *pl_w);
static void em_move2(PLW *pl_w);
static void em_move3(PLW *pl_w);
static void em_move30(PLW *pl_w);
static void em_move31(PLW *pl_w);
static void em_move32(PLW *pl_w);
static void em_move33(PLW *pl_w);
static void em_move4(PLW *pl_w);
static void em_move5(PLW *pl_w);
static void em_move6(PLW *pl_w);
static void em_move7(PLW *pl_w);
static int em_supercom_ck(PLW *pl_w);
static inline void em_move_exit(PLW *pl_w);
static inline int em_yoke_ck(PLW *pl_w, PLW *vs);
static inline void em_yoke_set(PLW *pl_w);
static inline void hansya_set(PLW *pl_w);
static inline int em_catch_ck2(PLW *pl_w);
static int em_catch_ck(PLW *pl_w);
static void em_atck_read(PLW *pl_w, unsigned short val);
static inline void param2_read(void);
static inline void param1_read(void);
static void no_read(void);
static void em_reset0(PLW *pl_w);
static void em_reset1(PLW *pl_w);
static void em_reset2(PLW *pl_w);

/* A part of a character's computer tables: each entry is the offset of a table from the part's start. */
#define EM_BIN_TOP(bin, no) ((bin) + ((int *)(bin))[no])

/* A table of scripts picked at random starts with the numbers picked from, by chance and em_oni_flag; each
   script's offset follows. */
#define EM_PICK_NUM 96

/* The script is read through a0, a0_cnt bytes in: a0_cnt2 words and a0_rem bytes. A byte or a word, by size. */
static inline unsigned short a0_read(short size)
{
    unsigned short *p = &a0[a0_cnt2];
    unsigned short data;

    switch (size) {
    case 1:
        data = *p;
        if (a0_rem == 0) {
            data = data >> 8;
        }
        data &= 0xFF;
        break;
    case 2:
        data = *p;
        break;
    }
    return data;
}

/* The same, signed: the routines that pass over a switch's commands read with it. */
static inline short sw_a0_read(short size)
{
    unsigned short *p = &a0[a0_cnt2];
    unsigned short data;

    switch (size) {
    case 1:
        data = *p;
        if (a0_rem == 0) {
            data = data >> 8;
        }
        data &= 0xFF;
        break;
    case 2:
        data = *p;
        break;
    }
    return data;
}

static inline unsigned short *a0_adrs_ret(void)
{
    return &a0[a0_cnt2];
}

static inline void a0_work_calc(short size)
{
    a0_cnt += size;
    a0_cnt2 = a0_cnt / 2;
    a0_rem = a0_cnt % 2;
}

static inline void em_read_init(void)
{
    a0_cnt = a0_cnt2 = a0_rem = 0;
}

void (*em_read60_tbl[44])(PLW *) = {
    em_read600,
    em_read601,
    em_read602,
    em_read603,
    em_read604,
    em_read605,
    em_read606,
    em_read607,
    em_read608,
    em_read609,
    em_read60a,
    em_read60b,
    em_read60c,
    em_read60d,
    em_read60e,
    em_read60f,
    em_read610,
    em_read611,
    em_read612,
    em_read613,
    em_read614,
    em_read615,
    em_read616,
    em_read617,
    em_read618,
    em_read619,
    em_read61a,
    em_read61b,
    em_read61c,
    em_read61d,
    em_read61e,
    em_read6_dm,
    em_read6_dm,
    em_read6_dm,
    em_read6_dm,
    em_read6_dm,
    em_read6_dm,
    em_read61e,
    em_read626,
    em_read627,
    em_read628,
    em_read629,
    em_read62a,
    em_read62b,
};

void (*es_read60_tbl[44])() = {
    param1_read,
    param1_read,
    no_read,
    param1_read,
    no_read,
    no_read,
    no_read,
    no_read,
    param1_read,
    param1_read,
    no_read,
    no_read,
    no_read,
    no_read,
    no_read,
    param1_read,
    param1_read,
    no_read,
    param1_read,
    no_read,
    no_read,
    no_read,
    param1_read,
    param1_read,
    no_read,
    no_read,
    param1_read,
    no_read,
    param1_read,
    param1_read,
    no_read,
    no_read,
    no_read,
    no_read,
    no_read,
    no_read,
    no_read,
    no_read,
    no_read,
    no_read,
    param1_read,
    param1_read,
    no_read,
    no_read,
};

/* By em_status: the waiting script, the attacking one, the dodging one, or the answer to the opponent. */
#pragma auto_inline on
void enemy_read(PLW *pl_w)
{
    static void (*enemy_read_tbl[4])(PLW *) = {
        em_taiki,
        em_atack,
        em_yoke,
        em_eye,
    };

    if (Sys->game_demo_flag) {
        return;
    }
    if (pl_w->em_timer >= 0x100) {
        pl_w->em_timer = 0xFF;
    }
    if (pl_w->em_timer < 0) {
        pl_w->em_timer = 0;
    }
    pl_w->em_status &= 3;
    enemy_read_tbl[pl_w->em_status](pl_w);
}

#pragma auto_inline reset

/* The waiting script, by em_level. */
static inline void taiki_reset(PLW *pl_w)
{
    pl_w->em_table_no = 0;
    pl_w->yoke_nai_flag = 0;
    a0 = (unsigned short *)EM_BIN_TOP(pl_w->table_bin->bin_emt, pl_w->em_level);
    em_read_init();
    pl_w->em_tbl_status = a0_read(2);
    a0_work_calc(2);
    pl_w->em_read_top = pl_w->em_taiki_ptr = a0_adrs_ret();
    pl_w->em_if_cnt = 0;
    pl_w->em_sw_cnt = 0;
}

static void em_taiki(PLW *pl_w)
{
    switch (pl_w->em_routine_0) {
    case 0:
        pl_w->em_routine_0++;
        taiki_reset(pl_w);
    case 1:
        switch (pl_w->em_routine_1) {
        case 0:
            pl_w->em_routine_1++;
            pl_w->em_read_ptr = pl_w->em_taiki_ptr;
            em_read(pl_w);
        case 1:
            em_move(pl_w);
        }
    }
}

/* An attacking script, picked at random by em_level and em_oni_flag. */
static inline void atck_reset(PLW *pl_w)
{
    unsigned char *bp;

    pl_w->yoke_nai_flag = 0;
    bp = (unsigned char *)EM_BIN_TOP(pl_w->table_bin->bin_ema, pl_w->em_level);
    pl_w->em_table_no = bp[(Rnd() & 0x1F) + pl_w->em_oni_flag];
    a0 = (unsigned short *)(pl_w->table_bin->bin_ema + ((int *)(bp + EM_PICK_NUM))[pl_w->em_table_no]);
    em_read_init();
    pl_w->em_tbl_status = a0_read(2);
    a0_work_calc(2);
    pl_w->em_atck_ptr = a0_adrs_ret();
    pl_w->em_if_cnt = 0;
    pl_w->em_sw_cnt = 0;
}

static void em_atack(PLW *pl_w)
{
    switch (pl_w->em_routine_0) {
    case 0:
        pl_w->em_routine_0++;
        atck_reset(pl_w);
    case 1:
        switch (pl_w->em_routine_1) {
        case 0:
            pl_w->em_routine_1++;
            pl_w->em_read_ptr = pl_w->em_atck_ptr;
            em_read(pl_w);
        case 1:
            em_move(pl_w);
        }
    }
}

/* em_dmm: whether the fighter is in a special move of kind 0 */
static inline void em_dmm_set(PLW *pl_w)
{
    if (pl_w->routine_0 == 1 && pl_w->routine_1 == 0 && (pl_w->routine_2 == 7 || pl_w->routine_2 == 11)) {
        if (pl_w->pl_sp_kind == 0) {
            em_dmm = 1;
        }
    } else {
        em_dmm = 0;
    }
}

static void em_yoke(PLW *pl_w)
{
    em_dmm_set(pl_w);
    switch (pl_w->em_routine_0) {
    case 0:
        pl_w->em_routine_0++;
        yoke_reset(pl_w);
    case 1:
        switch (pl_w->em_routine_1) {
        case 0:
            pl_w->em_routine_1++;
            pl_w->em_read_ptr = pl_w->em_yoke_ptr;
            em_read(pl_w);
        case 1:
            em_move(pl_w);
        }
    }
}

/* A dodging script, picked at random by the opponent's move (zip3) and em_oni_flag. */
static void yoke_reset(PLW *pl_w)
{
    char *bp;
    PLW *vs = pl_w->vs_player;

    pl_w->yoke_nai_flag = 0;
    bp = EM_BIN_TOP(pl_w->table_bin->bin_emy, vs->zip_adrs->zip3);
    pl_w->em_table_no = bp[(Rnd() & 0x1F) + pl_w->em_oni_flag];
    a0 = (unsigned short *)(pl_w->table_bin->bin_emy + ((int *)(bp + EM_PICK_NUM))[pl_w->em_table_no]);
    em_read_init();
    pl_w->em_tbl_status = a0_read(2);
    a0_work_calc(2);
    pl_w->em_yoke_ptr = a0_adrs_ret();
    pl_w->em_if_cnt = 0;
    pl_w->em_sw_cnt = 0;
}

/* The answer em_eye_ck picked. */
static inline void eye_reset(PLW *pl_w)
{
    char *bp;

    pl_w->yoke_nai_flag = 0;
    bp = pl_w->table_bin->bin_eme;
    pl_w->em_table_no = pl_w->em_eye_no;
    a0 = (unsigned short *)(pl_w->table_bin->bin_eme + ((int *)bp)[pl_w->em_table_no]);
    em_read_init();
    pl_w->em_tbl_status = a0_read(2);
    a0_work_calc(2);
    pl_w->em_eye_ptr = a0_adrs_ret();
    pl_w->em_if_cnt = 0;
    pl_w->em_sw_cnt = 0;
}

static void em_eye(PLW *pl_w)
{
    em_dmm_set(pl_w);
    switch (pl_w->em_routine_0) {
    case 0:
        pl_w->em_routine_0++;
        eye_reset(pl_w);
    case 1:
        switch (pl_w->em_routine_1) {
        case 0:
            pl_w->em_routine_1++;
            pl_w->em_read_ptr = pl_w->em_eye_ptr;
            em_read(pl_w);
        case 1:
            em_move(pl_w);
        }
    }
}

/* close to the opponent's attack on the ground */
static inline int eye_dist_ck(PLW *pl_w)
{
    PLW *vs = pl_w->vs_player;

    if (eye_routine_ck(pl_w) == 0) {
        return 0;
    }
    if (pl_w->em_target_dist >= 48) {
        return 0;
    }
    if (vs->pl_atck_flag == 0) {
        return 0;
    }
    if (vs->routine_0 == 1 && vs->routine_1 == 0 && vs->code_ptr->hit_no) {
        return 1;
    }
    return 0;
}

/* the opponent knocked down and rolling */
static inline int eye_mekuri_ck(PLW *pl_w)
{
    PLW *vs = pl_w->vs_player;

    if (eye_routine_ck(pl_w) == 0) {
        return 0;
    }
    if (vs->routine_0 != 1 || vs->routine_1 != 1 || vs->routine_2 != 1 || vs->routine_3 != 1) {
        return 0;
    }
    if (vs->damage_r_no != 2) {
        return 0;
    }
    if (vs->pl_down_flag == 0) {
        return 0;
    }
    return 1;
}

/* Picks an answer to the opponent, of those em_eye_flag allows; 1 if one was picked. */
int em_eye_ck(PLW *pl_w)
{
    PLW *vs = pl_w->vs_player;

    if (!pl_w->em_eye_flag) {
        return 0;
    }
    if (pl_w->em_status == 3) {
        return 0;
    }
    if (pl_w->em_eye_flag & 1 && eye_dist_ck(pl_w)) {
        pl_w->em_eye_no = 0;
        return 1;
    }
    if (pl_w->em_eye_flag & 2 && pl_w->reversal_ok == 1) {
        pl_w->reversal_flag = 1;
        if (pl_w->em_target_dist < 64 && vs->code_ptr->hit_no) {
            pl_w->tobi_dm_cnt = 0;
            pl_w->dm_dm_cnt = 0;
            pl_w->muteki_flag = 0;
            pl_w->no_catch_cnt = 6;
            pl_w->chr_dir = pl_w->pl_chr_dir;
            pl_w->em_eye_no = 1;
            return 1;
        }
    }
    if (pl_w->em_eye_flag & 4 && pl_w->em_target_dist < 96 && eye_mekuri_ck(pl_w)) {
        pl_w->em_eye_no = 2;
        return 1;
    }
    if (pl_w->em_eye_flag & 8 && eye_routine_ck(pl_w) && vs->routine_0 == 1 && vs->routine_1 == 1
        && vs->damage_r_no == 6) {
        pl_w->em_eye_no = 3;
        return 1;
    }
    return 0;
}

/* free to act: standing, walking, crouching and the like */
static int eye_routine_ck(PLW *pl_w)
{
    if (pl_w->routine_0 != 1 || pl_w->routine_1 != 0) {
        return 0;
    }
    if (pl_w->routine_2 == 3) {
        return 0;
    }
    if (pl_w->routine_2 == 9) {
        return 0;
    }
    if (pl_w->routine_2 == 10) {
        return 0;
    }
    if (pl_w->routine_2 == 5) {
        return 0;
    }
    if (pl_w->routine_2 == 7) {
        return 0;
    }
    if (pl_w->routine_2 == 11) {
        return 0;
    }
    if (pl_w->routine_2 == 12) {
        return 0;
    }
    if (pl_w->routine_2 == 8) {
        return 0;
    }
    if (pl_w->routine_2 == 19) {
        return 0;
    }
    if (pl_w->routine_2 == 13) {
        return 0;
    }
    if (pl_w->routine_2 == 15) {
        return 0;
    }
    if (pl_w->routine_2 == 17) {
        return 0;
    }
    if (pl_w->routine_2 == 14) {
        return 0;
    }
    return 1;
}

/* Starts the answer's script at once. */
void em_eye_set(PLW *pl_w)
{
    pl_w->em_status = 3;
    pl_w->em_routine_0 = 0;
    pl_w->em_routine_1 = 0;
    pl_w->em_routine_2 = 0;
    pl_w->em_routine_3 = 0;
    enemy_read(pl_w);
}

/* Runs the script at em_read_ptr from its start, then keeps the place it stopped at. */
static void em_read(PLW *pl_w)
{
    a0 = pl_w->em_read_ptr;
    em_read_init();
    pl_w->em_read_buff0 = a0_read(2);
    a0_work_calc(2);
    if ((pl_w->em_read_buff0 & 0xFF00) == 0xFF00) {
        next_read_sub(pl_w);
    }
    em_read_sub(pl_w);
    a0 = a0_adrs_ret();
    em_read_init();
    pl_w->em_read_ptr = a0;
    switch (pl_w->em_status) {
    case 0:
        pl_w->em_taiki_ptr = a0;
        break;
    case 1:
        pl_w->em_atck_ptr = a0;
        break;
    case 2:
        pl_w->em_yoke_ptr = a0;
        break;
    case 3:
        pl_w->em_eye_ptr = a0;
        break;
    }
}

/* Runs the script's next command. */
static void next_read(PLW *pl_w)
{
    pl_w->em_read_buff0 = a0_read(2);
    a0_work_calc(2);
    pl_w->em_read_ptr = a0_adrs_ret();
    if ((pl_w->em_read_buff0 & 0xFF00) != 0xFF00) {
        em_read_sub(pl_w);
    } else {
        next_read_sub(pl_w);
        em_read_sub(pl_w);
    }
}

/* A command 0xFFnn: a jump to another script. */
static inline void next_read_sub(PLW *pl_w)
{
    static void (*next_read_tbl[3])(PLW *) = {
        next_read0,
        next_read1,
        next_read2,
    };

    next_read_tbl[(unsigned char)pl_w->em_read_buff0](pl_w);
}

/* To an attacking script. */
static void next_read0(PLW *pl_w)
{
    if (pl_w->em_status == 0) {
        taiki_reset(pl_w);
    }
    pl_w->em_status = 1;
    atck_reset(pl_w);
    a0 = pl_w->em_read_ptr = pl_w->em_atck_ptr;
    em_read_init();
    pl_w->em_read_buff0 = a0_read(2);
    a0_work_calc(2);
}

/* Back to the waiting script. */
static void next_read1(PLW *pl_w)
{
    if (pl_w->em_status == 0) {
        pl_w->em_status = 0;
        taiki_reset(pl_w);
        a0 = pl_w->em_read_ptr = pl_w->em_taiki_ptr;
        em_read_init();
        pl_w->em_read_buff0 = a0_read(2);
        a0_work_calc(2);
        if ((pl_w->em_read_buff0 & 0xFF00) == 0xFF00) {
            next_read_sub(pl_w);
        }
    } else {
        pl_w->em_status = 0;
        pl_w->em_tbl_status = pl_w->em_tbl_keep;
        a0 = pl_w->em_read_ptr = pl_w->em_taiki_ptr;
        em_read_init();
        pl_w->em_read_buff0 = a0_read(2);
        a0_work_calc(2);
        if ((pl_w->em_read_buff0 & 0xFF00) == 0xFF00) {
            taiki_reset(pl_w);
            next_read_sub(pl_w);
        }
    }
}

/* 1 by the chance tbl gives the fighter's difficulty, in 32 */
static inline int kakuritu_sub(PLW *pl_w, unsigned int *tbl)
{
    return (tbl[pl_w->pl_nando] & 1 << (Rnd() & 0x1F)) ? 1 : 0;
}

/* Back to waiting or on to an attack, by chance. */
static void next_read2(PLW *pl_w)
{
    if (kakuritu_sub(pl_w, taiki_ritu_tbl)) {
        next_read1(pl_w);
    } else {
        next_read0(pl_w);
    }
}

/* A bad command: the error kept in em_err_w, and the waiting script started again. */
static inline void error_to_taiki(PLW *pl_w, int no)
{
    em_err_w[pl_w->pl_id] = no;
    taiki_reset(pl_w);
    pl_w->em_read_ptr = pl_w->em_taiki_ptr;
    em_read(pl_w);
    em_move(pl_w);
}

/* Runs a command, by its group (the high byte). */
static void em_read_sub(PLW *pl_w)
{
    static void (*em_read_tbl[13])(PLW *) = {
        em_read0, em_read1, em_read2, em_read3, em_read4, em_read5, em_read6,
        em_read7, em_read8, em_read9, em_reada, em_readb, em_readc,
    };
    unsigned short work;

    work = pl_w->em_read_buff0 >> 8;
    if (work >= 13) {
        error_to_taiki(pl_w, 1);
        em_err_w2[pl_w->pl_id] = work;
    } else {
        em_read_tbl[work](pl_w);
    }
}

/* Group 0: the waits. */
static void em_read0(PLW *pl_w)
{
    static void (*em_read0_tbl[19])(PLW *) = {
        read00, read01, read02, read03, read04, read05, read06, read07, read08, read09,
        read0a, read0b, read0c, read0d, read0e, read0f, read010, read011, read012,
    };
    unsigned short work;

    work = (unsigned char)pl_w->em_read_buff0;
    if (work >= 19) {
        error_to_taiki(pl_w, 2);
        em_err_w2[pl_w->pl_id] = work;
    } else {
        em_read0_tbl[work](pl_w);
    }
}

/* Back to standing, unless it already stands. */
static inline void em_read0_sub(PLW *pl_w)
{
    if (pl_w->routine_0 != 1 || pl_w->routine_1 != 0 || pl_w->routine_2 != 0) {
        pl_w->routine_0 = 1;
        pl_w->routine_1 = 0;
        pl_w->routine_2 = 0;
        pl_w->routine_3 = 0;
    }
}

/* The attack the script asked for, started. */
static inline void em_atck_start(PLW *pl_w)
{
    pl_w->em_routine_2 = 3;
    pl_w->em_routine_3 = 0;
    pl_w->routine_0 = 1;
    pl_w->routine_1 = 0;
    pl_w->routine_2 = 5;
    pl_w->routine_3 = 0;
    cancel_time_set(pl_w);
    pl_w->pl_atck_flag = 1;
    pl_w->em_comb_flag = 0;
    pl_w->chr_dir = pl_w->pl_chr_dir;
}

/* 00: a wait of the frames read */
static void read00(PLW *pl_w)
{
    pl_w->em_routine_2 = 0;
    pl_w->em_routine_3 = 0;
    pl_w->em_timer = a0_read(2);
    a0_work_calc(2);
    em_read0_sub(pl_w);
}

/* 01: standing up, unless it already stands */
static void read01(PLW *pl_w)
{
    if (pl_w->pl_stand_flag) {
        next_read(pl_w);
        return;
    }
    pl_w->em_routine_2 = 0;
    pl_w->em_routine_3 = 1;
    pl_w->routine_0 = 1;
    pl_w->routine_1 = 0;
    pl_w->routine_2 = 1;
    pl_w->routine_3 = 0;
}

/* 02: crouching, unless it already crouches */
static void read02(PLW *pl_w)
{
    if (pl_w->pl_stand_flag == 0) {
        next_read(pl_w);
        return;
    }
    pl_w->em_routine_2 = 0;
    pl_w->em_routine_3 = 2;
    pl_w->routine_0 = 1;
    pl_w->routine_1 = 0;
    pl_w->routine_2 = 1;
    pl_w->routine_3 = 2;
}

/* 03: while the opponent is in the air */
static void read03(PLW *pl_w)
{
    if (pl_w->vs_player->jump_flag != 1) {
        next_read(pl_w);
    } else {
        pl_w->em_routine_2 = 0;
        pl_w->em_routine_3 = 3;
        em_read0_sub(pl_w);
    }
}

/* 04: while the opponent is higher than the height read, over its ground */
static void read04(PLW *pl_w)
{
    PLW *vs = pl_w->vs_player;
    float height;

    pl_w->em_read_buff2 = a0_read(2);
    a0_work_calc(2);
    if (vs->jump_flag != 1) {
        next_read(pl_w);
        return;
    }
    height = pl_w->em_read_buff2;
    height += vs->land_pos;
    if (vs->disp_pos.yy.w.h <= height) {
        if (vs->rate_y < 0) {
            next_read(pl_w);
        } else {
            pl_w->em_routine_2 = 0;
            pl_w->em_routine_3 = 4;
            em_read0_sub(pl_w);
        }
    } else {
        pl_w->em_routine_2 = 0;
        pl_w->em_routine_3 = 4;
        em_read0_sub(pl_w);
    }
}

/* 05: the attack the opponent's coming attack calls for */
static void read05(PLW *pl_w)
{
    if (auto_atck_set(pl_w) == 0) {
        next_read(pl_w);
    } else {
        em_atck_start(pl_w);
    }
}

/* 06: frames waited for the opponent's attack, answered when it comes */
static void read06(PLW *pl_w)
{
    pl_w->em_routine_2 = 0;
    pl_w->em_routine_3 = 6;
    em_read0_sub(pl_w);
    pl_w->em_timer = a0_read(2);
    a0_work_calc(2);
    if (auto_atck_set(pl_w)) {
        em_atck_start(pl_w);
    }
}

/* the distance from the fighter to the near edge of sh's attack */
static inline short atck_dist_calc(PLW *pl_w, HITW *sh)
{
    ATCK_TBL *atck;
    short x;

    atck = sh->atck_tbl_ptr;
    atck += sh->code_ptr->atck_hit;

    if (sh->chr_dir) {
        x = atck->atari_lx - atck->atari_dx;
    } else {
        x = atck->atari_dx - atck->atari_lx;
    }
    x += sh->disp_pos.xx.w.h;
    return abs((short)(pl_w->disp_pos.xx.w.h - x));
}

/* 07: while the opponent's shot is farther than the distance read */
static void read07(PLW *pl_w)
{
    PLW *vs = pl_w->vs_player;
    HITW *sh = vs->pl_shl_adrs;

    pl_w->em_read_buff2 = a0_read(2);
    a0_work_calc(2);
    if (!vs->pl_shl_cnt || !sh || sh->routine_0 != 1) {
        next_read(pl_w);
    } else if (atck_dist_calc(pl_w, sh) > pl_w->em_read_buff2) {
        pl_w->em_routine_2 = 0;
        pl_w->em_routine_3 = 7;
        em_read0_sub(pl_w);
    } else {
        next_read(pl_w);
    }
}

/* 08: the wait an answer or an attack keeps, by difficulty */
static void read08(PLW *pl_w)
{
    if (pl_w->em_status) {
        hansya_set(pl_w);
        if (pl_w->em_timer <= 0) {
            next_read(pl_w);
        } else {
            pl_w->em_routine_2 = 0;
            pl_w->em_routine_3 = 8;
            em_read0_sub(pl_w);
        }
    } else {
        read0b(pl_w);
    }
}

/* 09: while its own shot is out */
static void read09(PLW *pl_w)
{
    if (!pl_w->pl_shl_cnt || !pl_w->pl_shl_adrs) {
        next_read(pl_w);
    } else {
        pl_w->em_routine_2 = 0;
        pl_w->em_routine_3 = 9;
        em_read0_sub(pl_w);
    }
}

/* 0a: until the opponent can be thrown */
static void read0a(PLW *pl_w)
{
    if (em_catch_ck(pl_w)) {
        next_read(pl_w);
    } else {
        pl_w->em_routine_2 = 0;
        pl_w->em_routine_3 = 10;
        em_read0_sub(pl_w);
    }
}

/* 0b: a wait by difficulty */
static void read0b(PLW *pl_w)
{
    hansya_set(pl_w);
    if (pl_w->em_timer <= 0) {
        next_read(pl_w);
        return;
    }
    pl_w->em_routine_2 = 0;
    pl_w->em_routine_3 = 0;
    em_read0_sub(pl_w);
}

/* 0c: a frame */
static void read0c(PLW *pl_w)
{
    pl_w->em_timer = 1;
    pl_w->em_routine_2 = 0;
    pl_w->em_routine_3 = 8;
    em_read0_sub(pl_w);
}

/* 0d: the frames read */
static void read0d(PLW *pl_w)
{
    pl_w->em_timer = a0_read(2);
    a0_work_calc(2);
    pl_w->em_routine_2 = 0;
    pl_w->em_routine_3 = 8;
    em_read0_sub(pl_w);
}

/* 0e: until the opponent is nearer than the distance read, for at most the frames read */
static void read0e(PLW *pl_w)
{
    pl_w->em_read_buff2 = a0_read(2);
    a0_work_calc(2);
    pl_w->em_timer = a0_read(2);
    a0_work_calc(2);
    if (pl_w->em_read_buff2 >= pl_w->em_target_dist) {
        next_read(pl_w);
    } else {
        pl_w->em_routine_2 = 0;
        pl_w->em_routine_3 = 11;
        em_read0_sub(pl_w);
    }
}

/* 0f: until it is farther */
static void read0f(PLW *pl_w)
{
    pl_w->em_read_buff2 = a0_read(2);
    a0_work_calc(2);
    pl_w->em_timer = a0_read(2);
    a0_work_calc(2);
    if (pl_w->em_read_buff2 < pl_w->em_target_dist) {
        next_read(pl_w);
    } else {
        pl_w->em_routine_2 = 0;
        pl_w->em_routine_3 = 12;
        em_read0_sub(pl_w);
    }
}

/* 10: until the opponent can be thrown, and is not kept from it */
static void read010(PLW *pl_w)
{
    if (em_catch_ck2(pl_w)) {
        next_read(pl_w);
        return;
    }
    pl_w->em_routine_2 = 0;
    pl_w->em_routine_3 = 13;
    em_read0_sub(pl_w);
}

/* 11: an attack by the opponent's distance and height */
static void read011(PLW *pl_w)
{
    if (pl0f_auto_atck(pl_w) == 0) {
        next_read(pl_w);
        return;
    }
    em_atck_start(pl_w);
}

/* 12: until its attack's hit lets it go */
static void read012(PLW *pl_w)
{
    pl_w->hit_flag = 0;
    pl_w->em_routine_2 = 0;
    pl_w->em_routine_3 = 5;
    em_read0_sub(pl_w);
}

/* Group 1: the walks and dashes. */
static void em_read1(PLW *pl_w)
{
    static void (*em_read1_tbl[13])(PLW *) = {
        read10, read11, read12, read13, read14, read15, read16, read17, read18, read19, read1a, read1b, read1c,
    };
    unsigned short work;

    work = (unsigned char)pl_w->em_read_buff0;
    if (work >= 13) {
        error_to_taiki(pl_w, 3);
        em_err_w2[pl_w->pl_id] = work;
    } else {
        em_read1_tbl[work](pl_w);
    }
}

/* 10: walking in to the distance read */
static void read10(PLW *pl_w)
{
    pl_w->em_read_buff2 = a0_read(2);
    a0_work_calc(2);
    if (pl_w->em_read_buff2 >= pl_w->em_target_dist) {
        next_read(pl_w);
        return;
    }
    pl_w->em_routine_2 = 1;
    pl_w->em_routine_3 = 0;
    pl_w->routine_0 = 1;
    pl_w->routine_1 = 0;
    pl_w->routine_2 = 2;
    pl_w->routine_3 = 0;
    pl_w->dir = 0;
    pl_w->em_dir = 0;
}

/* 11: walking back out to it */
static void read11(PLW *pl_w)
{
    pl_w->em_read_buff2 = a0_read(2);
    a0_work_calc(2);
    if (pl_w->em_read_buff2 < pl_w->em_target_dist) {
        next_read(pl_w);
        return;
    }
    pl_w->em_routine_2 = 1;
    pl_w->em_routine_3 = 1;
    pl_w->routine_0 = 1;
    pl_w->routine_1 = 0;
    pl_w->routine_2 = 2;
    pl_w->routine_3 = 0;
    pl_w->dir = 1;
    pl_w->em_dir = 1;
}

/* 12: walking in or out to it */
static void read12(PLW *pl_w)
{
    short dist;

    pl_w->em_read_buff2 = a0_read(2);
    a0_work_calc(2);
    dist = pl_w->em_read_buff2;
    dist -= pl_w->em_target_dist;
    if (dist < 0) {
        dist = -dist;
    }
    dist += 3;
    if (dist < 6) {
        next_read(pl_w);
    } else {
        pl_w->em_routine_2 = 1;
        pl_w->em_routine_3 = 2;
        pl_w->routine_0 = 1;
        pl_w->routine_1 = 0;
        pl_w->routine_2 = 2;
        pl_w->routine_3 = 0;
        if (pl_w->em_target_dist > pl_w->em_read_buff2) {
            pl_w->dir = 0;
            pl_w->em_dir = 0;
        } else {
            pl_w->dir = 1;
            pl_w->em_dir = 1;
        }
    }
}

/* 13: walking in for the frames read */
static void read13(PLW *pl_w)
{
    pl_w->em_timer = a0_read(2);
    a0_work_calc(2);
    pl_w->em_routine_2 = 1;
    pl_w->em_routine_3 = 3;
    pl_w->routine_0 = 1;
    pl_w->routine_1 = 0;
    pl_w->routine_2 = 2;
    pl_w->routine_3 = 0;
    pl_w->dir = 0;
    pl_w->em_dir = 0;
}

/* 14: walking back for them */
static void read14(PLW *pl_w)
{
    pl_w->em_timer = a0_read(2);
    a0_work_calc(2);
    pl_w->em_routine_2 = 1;
    pl_w->em_routine_3 = 4;
    pl_w->routine_0 = 1;
    pl_w->routine_1 = 0;
    pl_w->routine_2 = 2;
    pl_w->routine_3 = 0;
    pl_w->dir = 1;
    pl_w->em_dir = 1;
}

/* 15: walking in to the distance, for no more than the frames */
static void read15(PLW *pl_w)
{
    pl_w->em_read_buff2 = a0_read(2);
    a0_work_calc(2);
    pl_w->em_timer = a0_read(2);
    a0_work_calc(2);
    if (pl_w->em_read_buff2 >= pl_w->em_target_dist) {
        next_read(pl_w);
        return;
    }
    pl_w->em_routine_2 = 1;
    pl_w->em_routine_3 = 5;
    pl_w->routine_0 = 1;
    pl_w->routine_1 = 0;
    pl_w->routine_2 = 2;
    pl_w->routine_3 = 0;
    pl_w->dir = 0;
    pl_w->em_dir = 0;
}

/* 16: walking back out to it, the same */
static void read16(PLW *pl_w)
{
    pl_w->em_read_buff2 = a0_read(2);
    a0_work_calc(2);
    pl_w->em_timer = a0_read(2);
    a0_work_calc(2);
    if (pl_w->em_read_buff2 < pl_w->em_target_dist) {
        next_read(pl_w);
        return;
    }
    pl_w->em_routine_2 = 1;
    pl_w->em_routine_3 = 6;
    pl_w->routine_0 = 1;
    pl_w->routine_1 = 0;
    pl_w->routine_2 = 2;
    pl_w->routine_3 = 0;
    pl_w->dir = 1;
    pl_w->em_dir = 1;
}

/* 17: walking in or out to it, the same */
static void read17(PLW *pl_w)
{
    short dist;

    pl_w->em_read_buff2 = a0_read(2);
    a0_work_calc(2);
    pl_w->em_timer = a0_read(2);
    a0_work_calc(2);
    dist = pl_w->em_read_buff2;
    dist -= pl_w->em_target_dist;
    if (dist < 0) {
        dist = -dist;
    }
    dist += 3;
    if (dist < 6) {
        next_read(pl_w);
    } else {
        pl_w->em_routine_2 = 1;
        pl_w->em_routine_3 = 7;
        pl_w->routine_0 = 1;
        pl_w->routine_1 = 0;
        pl_w->routine_2 = 2;
        pl_w->routine_3 = 0;
        if (pl_w->em_target_dist > pl_w->em_read_buff2) {
            pl_w->dir = 0;
            pl_w->em_dir = 0;
        } else {
            pl_w->dir = 1;
            pl_w->em_dir = 1;
        }
    }
}

/* 18: a roll, if the fighter has one */
static void read18(PLW *pl_w)
{
    if (pl_w->roll_flag) {
        pl_w->em_routine_2 = 1;
        pl_w->em_routine_3 = 8;
        pl_escape_set(pl_w);
    } else {
        next_read(pl_w);
    }
}

/* 19: a dash forward, if the fighter dashes */
static void read19(PLW *pl_w)
{
    if (pl_w->run_dash_flag == 1) {
        pl_w->em_routine_2 = 1;
        pl_w->em_routine_3 = 8;
        pl_w->routine_0 = 1;
        pl_w->routine_1 = 0;
        pl_w->routine_2 = 9;
        pl_w->routine_3 = 0;
        pl_w->pl_stand_flag = 0;
        ef_smoke_dash_set(pl_w, pl_w->chr_dir);
        pl_w->dir = 1;
        pl_char_set(pl_w, 0, 32);
        pl_w->em_dir = 1;
    } else {
        next_read(pl_w);
    }
}

/* 1a: a dash back */
static void read1a(PLW *pl_w)
{
    if (pl_w->run_dash_flag) {
        pl_w->em_routine_2 = 1;
        pl_w->em_routine_3 = 8;
        pl_w->routine_0 = 1;
        pl_w->routine_1 = 0;
        pl_w->routine_2 = 9;
        pl_w->routine_3 = 0;
        pl_w->pl_stand_flag = 0;
        ef_smoke_dash_set(pl_w, pl_w->chr_dir);
        pl_w->dir = -1;
        pl_char_set(pl_w, 0, 33);
        pl_w->em_dir = -1;
    } else {
        next_read(pl_w);
    }
}

/* 1b: a run for the frames read, if the fighter runs */
static void read1b(PLW *pl_w)
{
    if (pl_w->run_dash_flag == -1) {
        pl_w->em_timer = a0_read(2);
        a0_work_calc(2);
        pl_w->em_routine_2 = 1;
        pl_w->em_routine_3 = 9;
        pl_w->routine_0 = 1;
        pl_w->routine_1 = 0;
        pl_w->routine_2 = 9;
        pl_w->routine_3 = 0;
        pl_w->pl_stand_flag = 0;
        ef_smoke_dash_set(pl_w, pl_w->chr_dir);
        pl_w->dir = 1;
        pl_w->em_dir = 1;
        pl_char_set(pl_w, 0, 37);
        pl_w->atck_lever = KEY_FORWARD;
    } else {
        a0_work_calc(2);
        next_read(pl_w);
    }
}

/* 1c: a run in to the distance read */
static void read1c(PLW *pl_w)
{
    if (pl_w->run_dash_flag == -1) {
        pl_w->em_read_buff2 = a0_read(2);
        a0_work_calc(2);
        if (pl_w->em_read_buff2 >= pl_w->em_target_dist) {
            next_read(pl_w);
        } else {
            pl_w->em_routine_2 = 1;
            pl_w->em_routine_3 = 10;
            pl_w->routine_0 = 1;
            pl_w->routine_1 = 0;
            pl_w->routine_2 = 9;
            pl_w->routine_3 = 0;
            ef_smoke_dash_set(pl_w, pl_w->chr_dir);
            pl_w->dir = 1;
            pl_w->em_dir = 1;
            pl_char_set(pl_w, 0, 37);
            pl_w->atck_lever = KEY_FORWARD;
        }
    } else {
        a0_work_calc(2);
        next_read(pl_w);
    }
}

/* Group 2: the jumps. */
static void em_read2(PLW *pl_w)
{
    static void (*em_read2_tbl[4])(PLW *) = {
        read20,
        read20,
        read22,
        read23,
    };
    unsigned short work;

    work = (unsigned char)pl_w->em_read_buff0;
    if (work >= 4) {
        error_to_taiki(pl_w, 4);
        em_err_w2[pl_w->pl_id] = work;
    } else {
        em_read2_tbl[work](pl_w);
    }
}

/* 20, 21: a jump with the attack read, made as the next word says */
static void read20(PLW *pl_w)
{
    pl_w->em_routine_2 = 2;
    pl_w->em_routine_3 = 0;
    pl_w->routine_0 = 1;
    pl_w->routine_1 = 0;
    pl_w->routine_2 = 3;
    pl_w->routine_3 = 7;
    if (pl_w->high_jump_flag == 1 && !(Rnd() & 3)) {
        pl_w->routine_3 = 10;
    }
    pl_w->em_read_buff2 = a0_read(2);
    a0_work_calc(2);
    pl_w->em_read_buff4 = a0_read(2);
    a0_work_calc(2);
    pl_w->em_read_buff6 = a0_read(2);
    a0_work_calc(2);
    em_atck_read(pl_w, pl_w->em_read_buff2);
    pl_w->em_dir = pl_w->em_read_buff4 >> 8;
    pl_w->em_atck_req = pl_w->em_read_buff4 & 0x7F;
    switch (pl_w->em_read_buff4 & 0x7F) {
    case 0:
    case 1:
    case 3:
        break;
    case 2:
        pl_w->em_timer = pl_w->em_read_buff6;
        break;
    default:
        error_to_taiki(pl_w, 5);
        break;
    }
}

/* 22: none: its words passed over */
static void read22(PLW *pl_w)
{
    a0_work_calc(6);
    pl_w->em_read_buff4 &= 0xFF00;
    next_read(pl_w);
}

/* 23: a jump with a throw in the air */
static void read23(PLW *pl_w)
{
    pl_w->em_routine_2 = 2;
    pl_w->em_routine_3 = 0;
    pl_w->routine_0 = 1;
    pl_w->routine_1 = 0;
    pl_w->routine_2 = 3;
    pl_w->routine_3 = 7;
    pl_w->em_nage_req = 1;
    pl_w->em_read_buff2 = a0_read(2);
    a0_work_calc(2);
    pl_w->em_read_buff4 = a0_read(2);
    a0_work_calc(2);
    pl_w->em_read_buff6 = a0_read(2);
    a0_work_calc(2);
    pl_w->nage_status = pl_w->em_read_buff2 >> 8;
    pl_w->atck_status = pl_w->em_read_buff2;
    pl_w->em_dir = pl_w->em_read_buff4 >> 8;
    pl_w->em_atck_req = pl_w->em_read_buff4 & 0x7F;
    switch (pl_w->em_read_buff4 & 0xF) {
    case 0:
    case 1:
    case 3:
        break;
    case 2:
        pl_w->em_timer = pl_w->em_read_buff6;
        break;
    default:
        error_to_taiki(pl_w, 6);
        break;
    }
}

/* Group 3: the attacks. */
static void em_read3(PLW *pl_w)
{
    static void (*em_read3_tbl[4])(PLW *) = {
        read30,
        read31,
        read32,
        read33,
    };
    unsigned short work;

    work = (unsigned char)pl_w->em_read_buff0;
    if (work >= 4) {
        error_to_taiki(pl_w, 7);
        em_err_w2[pl_w->pl_id] = work;
    } else {
        em_read3_tbl[work](pl_w);
    }
}

/* 30: the attack read */
static void read30(PLW *pl_w)
{
    pl_w->em_routine_2 = 3;
    pl_w->em_routine_3 = 0;
    pl_w->routine_0 = 1;
    pl_w->routine_1 = 0;
    pl_w->routine_2 = 5;
    pl_w->routine_3 = 0;
    cancel_time_set(pl_w);
    pl_w->pl_atck_flag = 1;
    pl_w->chr_dir = pl_w->pl_chr_dir;
    pl_w->hit_flag = 0;
    pl_w->em_read_buff2 = a0_read(2);
    a0_work_calc(2);
    em_atck_read(pl_w, pl_w->em_read_buff2);
}

/* 31: the same, as a combo */
static void read31(PLW *pl_w)
{
    pl_w->em_routine_2 = 3;
    pl_w->em_routine_3 = 1;
    pl_w->routine_0 = 1;
    pl_w->routine_1 = 0;
    pl_w->routine_2 = 5;
    pl_w->routine_3 = 0;
    cancel_time_set(pl_w);
    pl_w->pl_atck_flag = 1;
    pl_w->em_comb_flag = 1;
    pl_w->chr_dir = pl_w->pl_chr_dir;
    pl_w->hit_flag = 0;
    pl_w->em_read_buff2 = a0_read(2);
    a0_work_calc(2);
    em_atck_read(pl_w, pl_w->em_read_buff2);
}

/* 32: none: its word passed over */
static void read32(PLW *pl_w)
{
    a0_work_calc(2);
    next_read(pl_w);
}

/* 33: the gauge charged, in the grooves that charge it */
static void read33(PLW *pl_w)
{
    a0_work_calc(2);
    if (pl_w->gauge_type == 4) {
        if (pl_w->war_level < 5 && pl_w->sp_gauge >= 90) {
            pl_w->em_routine_2 = 3;
            pl_w->em_routine_3 = 3;
            pl_w->routine_0 = 1;
            pl_w->routine_1 = 0;
            pl_w->routine_2 = 14;
            pl_w->routine_3 = 0;
            pl_w->pl_stand_flag = 0;
            pl_w->pl_oshi_prio = 1;
            pl_w->dir = 1;
            pl_char_set(pl_w, 0, 69);
        }
        return;
    }
    next_read(pl_w);
}

/* whether the character's own routine lets the special move read start */
static inline int em_special_ck(PLW *pl_w)
{
    return em_sp_ck_jmp[pl_w->pl_type](pl_w);
}

/* Group 4: the special move read, if the character can make it. */
static void em_read4(PLW *pl_w)
{
    pl_w->em_read_buff2 = a0_read(2);
    a0_work_calc(2);
    em_atck_read(pl_w, pl_w->em_read_buff2);
    if (em_special_ck(pl_w) == 0) {
        next_read(pl_w);
        return;
    }
    if (pl_w->reversal_ok == 1) {
        pl_w->reversal_flag = 1;
    }
    pl_w->em_routine_2 = 4;
    pl_w->em_routine_3 = 0;
    pl_w->routine_0 = 1;
    pl_w->routine_1 = 0;
    pl_w->routine_2 = 7;
    pl_w->routine_3 = 0;
    pl_w->pl_atck_flag = 1;
    pl_w->chr_dir = pl_w->pl_chr_dir;
    pl_w->hit_flag = 0;
    pl_w->pl_stand_flag = 0;
}

/* Group 5: the super combos. */
static void em_read5(PLW *pl_w)
{
    static void (*em_read5_tbl[2])(PLW *) = {
        em_read50,
        em_read51,
    };
    unsigned short work;

    work = pl_w->em_read_buff0 & 0xF;
    if (work >= 2) {
        error_to_taiki(pl_w, 8);
        em_err_w2[pl_w->pl_id] = work;
    } else {
        em_read5_tbl[work](pl_w);
    }
}

/* 50: the super combo read, if the character can make it */
static void em_read50(PLW *pl_w)
{
    pl_w->em_read_buff2 = a0_read(2);
    a0_work_calc(2);
    em_atck_read(pl_w, pl_w->em_read_buff2);
    if (em_special_ck(pl_w) == 0) {
        next_read(pl_w);
        return;
    }
    if (pl_w->reversal_ok == 1) {
        pl_w->reversal_flag = 1;
    }
    pl_w->em_routine_2 = 5;
    pl_w->em_routine_3 = 0;
    pl_w->routine_0 = 1;
    pl_w->routine_1 = 0;
    pl_w->routine_2 = 8;
    pl_w->routine_3 = 0;
    pl_w->pl_atck_flag = 1;
    pl_w->chr_dir = pl_w->pl_chr_dir;
    pl_w->hit_flag = 0;
    pl_w->pl_stand_flag = 0;
}

/* 51: a custom combo, in the groove that has them */
static void em_read51(PLW *pl_w)
{
    pl_w->em_read_buff2 = a0_read(2);
    a0_work_calc(2);
    if (pl_w->gauge_type == 1 && pl_w->sp_gauge >= 85 && oricom_ok_ck(pl_w) == 1) {
        pl_w->em_routine_2 = 5;
        pl_w->em_routine_3 = 1;
        pl_w->routine_0 = 1;
        pl_w->routine_1 = 0;
        pl_w->routine_2 = 8;
        pl_w->routine_3 = 0;
        pl_w->pl_atck_flag = 1;
        pl_w->reversal_flag = 1;
        pl_w->chr_dir = pl_w->pl_chr_dir;
        pl_w->hit_flag = 0;
        return;
    }
    next_read(pl_w);
}

/* Group 6: if, else and its end. */
static void em_read6(PLW *pl_w)
{
    static void (*em_read6_tbl[3])(PLW *) = {
        em_read60,
        em_read61,
        em_read62,
    };
    unsigned short work;

    work = pl_w->em_read_buff0 & 0xF;
    if (work >= 3) {
        em_err_w2[pl_w->pl_id] = work;
        error_to_taiki(pl_w, 9);
    } else {
        em_read6_tbl[work](pl_w);
    }
}

/* 60: the condition read: the commands after it run if it holds, else those after its else */
static void em_read60(PLW *pl_w)
{
    unsigned short work;

    pl_w->em_if_cnt++;
    pl_w->em_read_buff2 = a0_read(2);
    a0_work_calc(2);
    work = (unsigned char)pl_w->em_read_buff2;
    if (work >= 44) {
        em_err_w2[pl_w->pl_id] = work;
        error_to_taiki(pl_w, 10);
    } else {
        em_read60_tbl[work](pl_w);
    }
}

/* 00: the opponent within the distance read */
static void em_read600(PLW *pl_w)
{
    pl_w->em_read_buff4 = a0_read(2);
    a0_work_calc(2);
    if (pl_w->em_read_buff4 >= pl_w->em_target_dist) {
        next_read(pl_w);
    } else {
        em_read61(pl_w);
    }
}

/* 01: no nearer than it */
static void em_read601(PLW *pl_w)
{
    pl_w->em_read_buff4 = a0_read(2);
    a0_work_calc(2);
    if (pl_w->em_read_buff4 <= pl_w->em_target_dist) {
        next_read(pl_w);
    } else {
        em_read61(pl_w);
    }
}

/* 02: one time in two */
static void em_read602(PLW *pl_w)
{
    if (Rnd() & 1) {
        next_read(pl_w);
    } else {
        em_read61(pl_w);
    }
}

/* 03: a super combo's worth of gauge, for the levels read */
static void em_read603(PLW *pl_w)
{
    short gauge;

    gauge = a0_read(2);
    a0_work_calc(2);
    switch (gauge) {
    case 48:
    case 96:
    case 144:
        if (super_ck(pl_w)) {
            next_read(pl_w);
        } else {
            em_read61(pl_w);
        }
        break;
    default:
        em_read61(pl_w);
        break;
    }
}

/* 04: the opponent in the air */
static void em_read604(PLW *pl_w)
{
    if (pl_w->vs_player->jump_flag) {
        next_read(pl_w);
    } else {
        em_read61(pl_w);
    }
}

/* 05: the opponent standing */
static void em_read605(PLW *pl_w)
{
    if (pl_w->vs_player->pl_stand_flag) {
        next_read(pl_w);
    } else {
        em_read61(pl_w);
    }
}

/* 06: the opponent down, or thrown */
static void em_read606(PLW *pl_w)
{
    PLW *vs = pl_w->vs_player;

    if (vs->pl_down_flag || vs->jump_flag == -1
        || (vs->routine_0 == 1 && vs->routine_1 == 1 && vs->routine_2 == 1 && vs->damage_r_no == 4
            && vs->routine_3 < 3)) {
        next_read(pl_w);
    } else {
        em_read61(pl_w);
    }
}

/* 07: the opponent's shot out */
static void em_read607(PLW *pl_w)
{
    HITW *sh;
    PLW *vs;

    vs = pl_w->vs_player;
    sh = vs->pl_shl_adrs;
    if (!vs->pl_shl_cnt) {
        em_read61(pl_w);
    } else if (!sh) {
        em_read61(pl_w);
    } else if (sh->routine_0 != 1) {
        em_read61(pl_w);
    } else {
        next_read(pl_w);
    }
}

/* 08: and farther than the distance read */
static void em_read608(PLW *pl_w)
{
    HITW *sh;
    PLW *vs;

    vs = pl_w->vs_player;
    sh = vs->pl_shl_adrs;
    pl_w->em_read_buff4 = a0_read(2);
    a0_work_calc(2);
    if (!vs->pl_shl_cnt) {
        em_read61(pl_w);
    } else if (!sh) {
        em_read61(pl_w);
    } else if (!sh->routine_0) {
        em_read61(pl_w);
    } else if (atck_dist_calc(pl_w, sh) > pl_w->em_read_buff4) {
        next_read(pl_w);
    } else {
        em_read61(pl_w);
    }
}

/* 09: no shot of the opponent's farther than it */
static void em_read609(PLW *pl_w)
{
    HITW *sh;
    PLW *vs;

    vs = pl_w->vs_player;
    sh = vs->pl_shl_adrs;
    pl_w->em_read_buff4 = a0_read(2);
    a0_work_calc(2);
    if (!vs->pl_shl_cnt) {
        next_read(pl_w);
    } else if (!sh) {
        next_read(pl_w);
    } else if (!sh->routine_0) {
        next_read(pl_w);
    } else if (atck_dist_calc(pl_w, sh) <= pl_w->em_read_buff4) {
        next_read(pl_w);
    } else {
        em_read61(pl_w);
    }
}

/* 0a: the opponent attacking */
static void em_read60a(PLW *pl_w)
{
    if (em_guard_ck(pl_w)) {
        next_read(pl_w);
    } else {
        em_read61(pl_w);
    }
}

/* 0b: the opponent jumping back */
static void em_read60b(PLW *pl_w)
{
    PLW *vs = pl_w->vs_player;

    if (vs->jump_flag != 1) {
        em_read61(pl_w);
    } else if (vs->dir != 1) {
        em_read61(pl_w);
    } else {
        next_read(pl_w);
    }
}

/* 0c: straight up */
static void em_read60c(PLW *pl_w)
{
    PLW *vs = pl_w->vs_player;

    if (vs->jump_flag != 1) {
        em_read61(pl_w);
    } else if (vs->dir) {
        em_read61(pl_w);
    } else {
        next_read(pl_w);
    }
}

/* 0d: forward */
static void em_read60d(PLW *pl_w)
{
    PLW *vs = pl_w->vs_player;

    if (vs->jump_flag != 1) {
        em_read61(pl_w);
    } else if (vs->dir != -1) {
        em_read61(pl_w);
    } else {
        next_read(pl_w);
    }
}

/* 0e: the opponent can be thrown */
static void em_read60e(PLW *pl_w)
{
    if (em_catch_ck(pl_w)) {
        next_read(pl_w);
    } else {
        em_read61(pl_w);
    }
}

/* 0f: its difficulty no higher than the one read */
static void em_read60f(PLW *pl_w)
{
    unsigned char level;

    pl_w->em_read_buff4 = a0_read(2);
    a0_work_calc(2);
    level = pl_w->em_read_buff4 & 0x1F;
    if (level >= pl_w->pl_nando) {
        next_read(pl_w);
    } else {
        em_read61(pl_w);
    }
}

/* 10: no lower */
static void em_read610(PLW *pl_w)
{
    unsigned char level;

    pl_w->em_read_buff4 = a0_read(2);
    a0_work_calc(2);
    level = pl_w->em_read_buff4 & 0x1F;
    if (level <= pl_w->pl_nando) {
        next_read(pl_w);
    } else {
        em_read61(pl_w);
    }
}

/* 11: no shot of its own out */
static void em_read611(PLW *pl_w)
{
    if (pl_w->pl_shl_cnt) {
        em_read61(pl_w);
    } else if (pl_w->pl_shl_adrs) {
        em_read61(pl_w);
    } else {
        next_read(pl_w);
    }
}

/* 12: the opponent's vitality below the one read */
static void em_read612(PLW *pl_w)
{
    PLW *vs = pl_w->vs_player;
    short life;

    life = a0_read(2);
    a0_work_calc(2);
    if (vs->damage_new < life) {
        next_read(pl_w);
    } else {
        em_read61(pl_w);
    }
}

/* 13: below its own */
static void em_read613(PLW *pl_w)
{
    PLW *vs = pl_w->vs_player;

    if (vs->damage_new < pl_w->damage_new) {
        next_read(pl_w);
    } else {
        em_read61(pl_w);
    }
}

/* 14: the opponent rising in a jump */
static void em_read614(PLW *pl_w)
{
    PLW *vs = pl_w->vs_player;

    if (vs->jump_flag != 1) {
        em_read61(pl_w);
    } else if (vs->rate_y < 0) {
        em_read61(pl_w);
    } else {
        next_read(pl_w);
    }
}

/* 15: falling */
static void em_read615(PLW *pl_w)
{
    PLW *vs = pl_w->vs_player;

    if (vs->jump_flag != 1) {
        em_read61(pl_w);
    } else if (vs->rate_y >= 0) {
        em_read61(pl_w);
    } else {
        next_read(pl_w);
    }
}

/* 16: the opponent no higher than the height read, over its ground */
static void em_read616(PLW *pl_w)
{
    short height;
    PLW *vs = pl_w->vs_player;

    height = a0_read(2);
    a0_work_calc(2);
    height += vs->land_pos;
    if (vs->disp_pos.yy.w.h <= height) {
        next_read(pl_w);
    } else {
        em_read61(pl_w);
    }
}

/* 17: no lower */
static void em_read617(PLW *pl_w)
{
    short height;
    PLW *vs = pl_w->vs_player;

    height = a0_read(2);
    a0_work_calc(2);
    height += vs->land_pos;
    if (vs->disp_pos.yy.w.h >= height) {
        next_read(pl_w);
    } else {
        em_read61(pl_w);
    }
}

/* 18: never */
static void em_read618(PLW *pl_w)
{
    em_read61(pl_w);
}

/* 19: never */
static void em_read619(PLW *pl_w)
{
    em_read61(pl_w);
}

/* 1a: its vitality below the one read */
static void em_read61a(PLW *pl_w)
{
    unsigned short life;

    life = a0_read(2);
    a0_work_calc(2);
    if (pl_w->damage_new < life) {
        next_read(pl_w);
    } else {
        em_read61(pl_w);
    }
}

/* 1b: one time in four */
static void em_read61b(PLW *pl_w)
{
    if ((Rnd() & 3) == 0) {
        next_read(pl_w);
    } else {
        em_read61(pl_w);
    }
}

/* 1c: the opponent the character read */
static void em_read61c(PLW *pl_w)
{
    unsigned char no;

    no = a0_read(2);
    a0_work_calc(2);
    if (pl_w->vs_player->pl_type == no) {
        next_read(pl_w);
    } else {
        em_read61(pl_w);
    }
}

/* 1d: itself the character read */
static void em_read61d(PLW *pl_w)
{
    unsigned char no;

    no = a0_read(2);
    a0_work_calc(2);
    if (pl_w->pl_type == no) {
        next_read(pl_w);
    } else {
        em_read61(pl_w);
    }
}

/* 1e, 25: its attack has hit */
static void em_read61e(PLW *pl_w)
{
    if (pl_w->hit_flag) {
        next_read(pl_w);
    } else {
        em_read61(pl_w);
    }
}

/* 26: in a custom combo */
static void em_read626(PLW *pl_w)
{
    if (pl_w->oricom_flag) {
        next_read(pl_w);
    } else {
        em_read61(pl_w);
    }
}

/* 27: never */
static void em_read627(PLW *pl_w)
{
    em_read61(pl_w);
}

/* 28: its groove the one read */
static void em_read628(PLW *pl_w)
{
    unsigned char no;

    no = a0_read(2);
    a0_work_calc(2);
    if (pl_w->pl_ism_flag == no) {
        next_read(pl_w);
    } else {
        em_read61(pl_w);
    }
}

/* 29: by the chance read, in 32 */
static void em_read629(PLW *pl_w)
{
    unsigned char chance;

    chance = a0_read(2);
    a0_work_calc(2);
    if (chance >= (Rnd() & 0x1F)) {
        next_read(pl_w);
    } else {
        em_read61(pl_w);
    }
}

/* 2a: its gauge powered up */
static void em_read62a(PLW *pl_w)
{
    if (pl_w->power_up_flag) {
        next_read(pl_w);
    } else {
        em_read61(pl_w);
    }
}

/* 2b: by its difficulty's attacking chance */
static void em_read62b(PLW *pl_w)
{
    if (kakuritu_sub(pl_w, atck_ritu_tbl)) {
        next_read(pl_w);
    } else {
        em_read61(pl_w);
    }
}

/* 1f-24: unused */
static void em_read6_dm(PLW *pl_w)
{
    em_read61(pl_w);
}

/* 61: else, and a condition that fails: the commands up to the else or the end passed over */
static void em_read61(PLW *pl_w)
{
    d6_w = pl_w->em_if_cnt;
    if_read_sub(pl_w);
    next_read(pl_w);
}

/* 62: the end of an if */
static void em_read62(PLW *pl_w)
{
    pl_w->em_if_cnt--;
    next_read(pl_w);
}

/* A command passed over, and those after it to the else or the end. */
static void if_read_sub(PLW *pl_w)
{
    static void (*em_if_read_tbl[13])(PLW *) = {
        if_read0, if_read1, if_read2, if_read3, if_read3, if_read3, if_read6,
        if_read7, if_read7, if_read9, if_reada, if_read3, if_readc,
    };
    unsigned short work;

    work = a0_read(1);
    a0_work_calc(1);
    if (work >= 13) {
        em_err_w2[pl_w->pl_id] = work;
        error_to_taiki(pl_w, 11);
    } else {
        em_if_read_tbl[work](pl_w);
    }
}

/* group 0's, by the words each takes */
static void if_read0(PLW *pl_w)
{
    static void (*em_if_read0_tbl[19])() = {
        param1_read, no_read, no_read, no_read, param1_read, no_read, param1_read,
        param1_read, no_read, no_read, no_read, no_read, no_read, param1_read,
        param2_read, param2_read, no_read, no_read, no_read,
    };
    unsigned short work;

    work = a0_read(1);
    a0_work_calc(1);
    if (work >= 19) {
        em_err_w2[pl_w->pl_id] = work;
        error_to_taiki(pl_w, 12);
    } else {
        em_if_read0_tbl[work](pl_w);
        if_read_sub(pl_w);
    }
}

/* group 1's */
static void if_read1(PLW *pl_w)
{
    static void (*em_if_read1_tbl[13])() = {
        param1_read, param1_read, param1_read, param1_read, param1_read, param2_read, param2_read,
        param2_read, no_read, no_read, no_read, param1_read, param1_read,
    };
    unsigned short work;

    work = a0_read(1);
    a0_work_calc(1);
    if (work >= 13) {
        em_err_w2[pl_w->pl_id] = work;
        error_to_taiki(pl_w, 13);
    } else {
        em_if_read1_tbl[work](pl_w);
        if_read_sub(pl_w);
    }
}

/* group 2's: three words */
static void if_read2(PLW *pl_w)
{
    a0_work_calc(1);
    a0_work_calc(6);
    if_read_sub(pl_w);
}

/* groups 3, 4, 5 and 11: a word */
static void if_read3(PLW *pl_w)
{
    a0_work_calc(1);
    param1_read();
    if_read_sub(pl_w);
}

/* group 6's: an if inside is passed over whole */
static void if_read6(PLW *pl_w)
{
    static void (*em_if_read6_tbl[3])(PLW *) = {
        if_read60,
        if_read61,
        if_read62,
    };
    unsigned short work;

    work = a0_read(1);
    a0_work_calc(1);
    if (work >= 3) {
        em_err_w2[pl_w->pl_id] = work;
        error_to_taiki(pl_w, 14);
    } else {
        em_if_read6_tbl[work](pl_w);
    }
}

static void if_read60(PLW *pl_w)
{
    unsigned short work;

    pl_w->em_if_cnt++;
    work = a0_read(2);
    a0_work_calc(2);
    if (work >= 44) {
        em_err_w2[pl_w->pl_id] = work;
        error_to_taiki(pl_w, 15);
    } else {
        es_read60_tbl[work](pl_w);
        if_read_sub(pl_w);
    }
}

/* the else of the if being passed over stops it */
static void if_read61(PLW *pl_w)
{
    if (pl_w->em_if_cnt != d6_w) {
        if_read_sub(pl_w);
    }
}

/* and its end */
static void if_read62(PLW *pl_w)
{
    pl_w->em_if_cnt--;
    d5_w = d6_w;
    d5_w -= pl_w->em_if_cnt;
    if (d5_w != 1) {
        if_read_sub(pl_w);
    }
}

/* groups 7 and 8: no words */
static void if_read7(PLW *pl_w)
{
    a0_work_calc(1);
    if_read_sub(pl_w);
}

/* group 9's */
static void if_read9(PLW *pl_w)
{
    static void (*em_if_read9_tbl[4])() = {
        param2_read,
        param2_read,
        no_read,
        no_read,
    };
    unsigned short work;

    work = a0_read(1);
    a0_work_calc(1);
    if (work >= 4) {
        em_err_w2[pl_w->pl_id] = work;
        error_to_taiki(pl_w, 16);
    } else {
        em_if_read9_tbl[work](pl_w);
        if_read_sub(pl_w);
    }
}

/* group 10's */
static void if_reada(PLW *pl_w)
{
    static void (*em_if_reada_tbl[5])(PLW *) = {
        if_reada0, if_reada0, if_reada2, if_reada2, if_reada2,
    };
    unsigned short work;

    work = a0_read(1);
    a0_work_calc(1);
    if (work >= 5) {
        em_err_w2[pl_w->pl_id] = work;
        error_to_taiki(pl_w, 17);
    } else {
        em_if_reada_tbl[work](pl_w);
    }
}

static void if_reada0(PLW *pl_w)
{
    unsigned short work;

    work = a0_read(2);
    a0_work_calc(2);
    if (work >= 44) {
        em_err_w2[pl_w->pl_id] = work;
        error_to_taiki(pl_w, 18);
    } else {
        es_read60_tbl[work](pl_w);
        if_read_sub(pl_w);
    }
}

static void if_reada2(PLW *pl_w)
{
    if_read_sub(pl_w);
}

/* group 12's: a word after a 0 */
static void if_readc(PLW *pl_w)
{
    unsigned short work;

    work = a0_read(1);
    a0_work_calc(1);
    if (work == 0) {
        param1_read();
    }
    if_read_sub(pl_w);
}

/* Group 7: a new attacking script. */
static void em_read7(PLW *pl_w)
{
    static void (*em_read7_tbl[2])(PLW *) = {
        em_read70,
        em_read71,
    };
    unsigned short work;

    work = (unsigned char)pl_w->em_read_buff0;
    if (work >= 2) {
        em_err_w2[pl_w->pl_id] = work;
        error_to_taiki(pl_w, 19);
    } else {
        em_read7_tbl[work](pl_w);
    }
}

/* 70: the attacking script picked now, this one kept to go back to */
static void em_read70(PLW *pl_w)
{
    pl_w->em_tbl_keep = pl_w->em_tbl_status;
    pl_w->em_status = 1;
    pl_w->em_taiki_ptr = a0_adrs_ret();
    atck_reset(pl_w);
    next_read(pl_w);
}

/* 71: the same, by its difficulty's attacking chance */
static void em_read71(PLW *pl_w)
{
    if (kakuritu_sub(pl_w, atck_ritu_tbl)) {
        em_read70(pl_w);
    } else {
        next_read(pl_w);
    }
}

/* Group 8: a guard, while the opponent attacks. */
static void em_read8(PLW *pl_w)
{
    if (em_guard_ck(pl_w)) {
        pl_w->em_routine_2 = 6;
        pl_w->em_routine_3 = 0;
        pl_w->routine_0 = 1;
        pl_w->routine_1 = 0;
        pl_w->routine_2 = 6;
        pl_w->routine_3 = 4;
    } else {
        next_read(pl_w);
    }
}

/* Group 9: the answers em_eye_ck may pick, and dodging allowed or not. */
static void em_read9(PLW *pl_w)
{
    static void (*em_read9_tbl[4])(PLW *) = {
        em_read90,
        em_read91,
        em_read92,
        em_read93,
    };
    unsigned short work;

    work = (unsigned char)pl_w->em_read_buff0;
    if (work >= 4) {
        em_err_w2[pl_w->pl_id] = work;
        error_to_taiki(pl_w, 20);
    } else {
        em_read9_tbl[work](pl_w);
    }
}

/* 90: answers allowed, above the difficulty read */
static void em_read90(PLW *pl_w)
{
    unsigned short level;
    unsigned short flag;

    level = a0_read(2);
    a0_work_calc(2);
    flag = a0_read(2);
    a0_work_calc(2);
    if (pl_w->pl_nando > level) {
        pl_w->em_eye_flag |= flag;
    }
    next_read(pl_w);
}

/* 91: or taken away */
static void em_read91(PLW *pl_w)
{
    unsigned short level;
    unsigned short flag;

    level = a0_read(2);
    a0_work_calc(2);
    flag = a0_read(2);
    a0_work_calc(2);
    flag ^= 0xFFFF;
    if (pl_w->pl_nando > level) {
        pl_w->em_eye_flag &= flag;
    }
    next_read(pl_w);
}

static void em_read92(PLW *pl_w)
{
    pl_w->yoke_nai_flag = 0;
    next_read(pl_w);
}

static void em_read93(PLW *pl_w)
{
    pl_w->yoke_nai_flag = 1;
    next_read(pl_w);
}

/* Group 10: a switch, whose first case that holds runs. */
static void em_reada(PLW *pl_w)
{
    static void (*em_reada_tbl[5])(PLW *) = {
        em_reada0,
        em_reada1,
        em_reada2,
        em_reada3,
        em_reada4,
    };
    unsigned short work;

    work = (unsigned char)pl_w->em_read_buff0;
    if (work >= 5) {
        em_err_w2[pl_w->pl_id] = work;
        error_to_taiki(pl_w, 21);
    } else {
        em_reada_tbl[work](pl_w);
    }
}

/* a0: the switch's start, with its first case */
static void em_reada0(PLW *pl_w)
{
    pl_w->em_sw_cnt++;
    em_reada1(pl_w);
}

/* a1: a case: its condition read */
static void em_reada1(PLW *pl_w)
{
    static void (*em_reada1_tbl[31])(PLW *) = {
        em_reada00, em_reada01, em_reada02, em_reada03, em_reada04, em_reada05, em_reada06, em_reada07,
        em_reada08, em_reada09, em_reada0a, em_reada0b, em_reada0c, em_reada0d, em_reada0e, em_reada0f,
        em_reada10, em_reada11, em_reada12, em_reada13, em_reada14, em_reada15, em_reada16, em_reada17,
        em_reada18, em_reada19, em_reada1a, em_reada1b, em_reada1c, em_reada1d, em_reada1e,
    };
    unsigned short work;

    work = a0_read(2);
    a0_work_calc(2);
    if (work >= 31) {
        em_err_w2[pl_w->pl_id] = work;
        error_to_taiki(pl_w, 22);
    } else {
        em_reada1_tbl[work](pl_w);
    }
}

/* The cases' conditions, as group 6's; one that fails passes over to the next case. */
/* 00 */
static void em_reada00(PLW *pl_w)
{
    pl_w->em_read_buff4 = a0_read(2);
    a0_work_calc(2);
    if (pl_w->em_read_buff4 >= pl_w->em_target_dist) {
        next_read(pl_w);
    } else {
        sw_case_seek(pl_w);
    }
}

/* 01 */
static void em_reada01(PLW *pl_w)
{
    pl_w->em_read_buff4 = a0_read(2);
    a0_work_calc(2);
    if (pl_w->em_read_buff4 <= pl_w->em_target_dist) {
        next_read(pl_w);
    } else {
        sw_case_seek(pl_w);
    }
}

/* 02 */
static void em_reada02(PLW *pl_w)
{
    if (Rnd() & 1) {
        sw_case_seek(pl_w);
    } else {
        next_read(pl_w);
    }
}

/* 03: with level 3 told apart */
static void em_reada03(PLW *pl_w)
{
    short gauge;

    gauge = a0_read(2);
    a0_work_calc(2);
    switch (gauge) {
    case 48:
    case 96:
        if (super_ck(pl_w)) {
            next_read(pl_w);
        } else {
            sw_case_seek(pl_w);
        }
        break;
    case 144:
        if (super3_ck(pl_w)) {
            next_read(pl_w);
        } else {
            sw_case_seek(pl_w);
        }
        break;
    default:
        sw_case_seek(pl_w);
        break;
    }
}

/* 04 */
static void em_reada04(PLW *pl_w)
{
    if (pl_w->vs_player->jump_flag) {
        next_read(pl_w);
    } else {
        sw_case_seek(pl_w);
    }
}

/* 05 */
static void em_reada05(PLW *pl_w)
{
    if (pl_w->vs_player->pl_stand_flag) {
        next_read(pl_w);
    } else {
        sw_case_seek(pl_w);
    }
}

/* 06: the opponent down */
static void em_reada06(PLW *pl_w)
{
    if (pl_w->vs_player->pl_down_flag) {
        next_read(pl_w);
    } else {
        sw_case_seek(pl_w);
    }
}

/* 07 */
static void em_reada07(PLW *pl_w)
{
    PLW *vs = pl_w->vs_player;
    HITW *sh = vs->pl_shl_adrs;

    if (!vs->pl_shl_cnt || !sh || sh->routine_0 != 1) {
        sw_case_seek(pl_w);
    } else {
        next_read(pl_w);
    }
}

/* 08: the opponent's shot no farther than the distance read */
static void em_reada08(PLW *pl_w)
{
    PLW *vs = pl_w->vs_player;
    HITW *sh = vs->pl_shl_adrs;

    pl_w->em_read_buff4 = a0_read(2);
    a0_work_calc(2);
    if (vs->pl_shl_cnt && sh && sh->routine_0 && atck_dist_calc(pl_w, sh) <= pl_w->em_read_buff4) {
        next_read(pl_w);
    } else {
        sw_case_seek(pl_w);
    }
}

/* 09: none no farther */
static void em_reada09(PLW *pl_w)
{
    PLW *vs = pl_w->vs_player;
    HITW *sh = vs->pl_shl_adrs;

    pl_w->em_read_buff4 = a0_read(2);
    a0_work_calc(2);
    if (vs->pl_shl_cnt && sh && sh->routine_0 && atck_dist_calc(pl_w, sh) >= pl_w->em_read_buff4) {
        sw_case_seek(pl_w);
    } else {
        next_read(pl_w);
    }
}

/* 0a */
static void em_reada0a(PLW *pl_w)
{
    if (em_guard_ck(pl_w)) {
        next_read(pl_w);
    } else {
        sw_case_seek(pl_w);
    }
}

/* 0b-0d: the opponent jumping, and its own facing */
static void em_reada0b(PLW *pl_w)
{
    if (pl_w->vs_player->jump_flag == 1 && pl_w->dir == 1) {
        next_read(pl_w);
    } else {
        sw_case_seek(pl_w);
    }
}

static void em_reada0c(PLW *pl_w)
{
    if (pl_w->vs_player->jump_flag == 1 && pl_w->dir == 0) {
        next_read(pl_w);
    } else {
        sw_case_seek(pl_w);
    }
}

static void em_reada0d(PLW *pl_w)
{
    if (pl_w->vs_player->jump_flag == 1 && pl_w->dir == -1) {
        next_read(pl_w);
    } else {
        sw_case_seek(pl_w);
    }
}

/* 0e */
static void em_reada0e(PLW *pl_w)
{
    if (em_catch_ck(pl_w)) {
        next_read(pl_w);
    } else {
        sw_case_seek(pl_w);
    }
}

/* 0f */
static void em_reada0f(PLW *pl_w)
{
    pl_w->em_read_buff4 = a0_read(2);
    a0_work_calc(2);
    pl_w->em_read_buff4 &= 0x1F;
    if (pl_w->em_read_buff4 >= pl_w->pl_nando) {
        next_read(pl_w);
    } else {
        sw_case_seek(pl_w);
    }
}

/* 10 */
static void em_reada10(PLW *pl_w)
{
    pl_w->em_read_buff4 = a0_read(2);
    a0_work_calc(2);
    pl_w->em_read_buff4 &= 0x1F;
    if (pl_w->em_read_buff4 <= pl_w->pl_nando) {
        next_read(pl_w);
    } else {
        sw_case_seek(pl_w);
    }
}

/* 11 */
static void em_reada11(PLW *pl_w)
{
    if (!pl_w->pl_shl_cnt && !pl_w->pl_shl_adrs) {
        next_read(pl_w);
    } else {
        sw_case_seek(pl_w);
    }
}

/* 12 */
static void em_reada12(PLW *pl_w)
{
    PLW *vs = pl_w->vs_player;
    short life;

    life = a0_read(2);
    a0_work_calc(2);
    if (vs->damage_new < life) {
        next_read(pl_w);
    } else {
        sw_case_seek(pl_w);
    }
}

/* 13 */
static void em_reada13(PLW *pl_w)
{
    PLW *vs = pl_w->vs_player;

    if (vs->damage_new < pl_w->damage_new) {
        next_read(pl_w);
    } else {
        sw_case_seek(pl_w);
    }
}

/* 14, 15: the opponent in the air, and itself rising or falling */
static void em_reada14(PLW *pl_w)
{
    if (pl_w->vs_player->jump_flag && pl_w->rate_y >= 0) {
        next_read(pl_w);
    } else {
        sw_case_seek(pl_w);
    }
}

static void em_reada15(PLW *pl_w)
{
    if (pl_w->vs_player->jump_flag && pl_w->rate_y < 0) {
        next_read(pl_w);
    } else {
        sw_case_seek(pl_w);
    }
}

/* 16, 17: the opponent's height, over its own ground */
static void em_reada16(PLW *pl_w)
{
    PLW *vs = pl_w->vs_player;
    short work2;

    work2 = a0_read(2);
    a0_work_calc(2);
    work2 += pl_w->land_pos;
    if (vs->disp_pos.yy.w.h <= work2) {
        next_read(pl_w);
    } else {
        sw_case_seek(pl_w);
    }
}

static void em_reada17(PLW *pl_w)
{
    PLW *vs = pl_w->vs_player;
    short work2;

    work2 = a0_read(2);
    a0_work_calc(2);
    work2 += pl_w->land_pos;
    if (vs->disp_pos.yy.w.h >= work2) {
        next_read(pl_w);
    } else {
        sw_case_seek(pl_w);
    }
}

/* 18, 19: never */
static void em_reada18(PLW *pl_w)
{
    sw_case_seek(pl_w);
}

static void em_reada19(PLW *pl_w)
{
    sw_case_seek(pl_w);
}

/* 1a */
static void em_reada1a(PLW *pl_w)
{
    short life;

    life = a0_read(2);
    a0_work_calc(2);
    if (pl_w->damage_new < life) {
        next_read(pl_w);
    } else {
        sw_case_seek(pl_w);
    }
}

/* 1b */
static void em_reada1b(PLW *pl_w)
{
    if (Rnd() & 3) {
        sw_case_seek(pl_w);
    } else {
        next_read(pl_w);
    }
}

/* 1c */
static void em_reada1c(PLW *pl_w)
{
    PLW *vs = pl_w->vs_player;
    short no;

    no = a0_read(2);
    a0_work_calc(2);
    if (vs->pl_type == no) {
        next_read(pl_w);
    } else {
        sw_case_seek(pl_w);
    }
}

/* 1d */
static void em_reada1d(PLW *pl_w)
{
    short no;

    no = a0_read(2);
    a0_work_calc(2);
    if (pl_w->pl_type == no) {
        next_read(pl_w);
    } else {
        sw_case_seek(pl_w);
    }
}

/* 1e */
static void em_reada1e(PLW *pl_w)
{
    if (pl_w->hit_flag) {
        next_read(pl_w);
    } else {
        sw_case_seek(pl_w);
    }
}

/* a2: the switch's default: its commands run */
static void em_reada2(PLW *pl_w)
{
    next_read(pl_w);
}

/* a3: a case's end: the rest of the switch passed over */
static void em_reada3(PLW *pl_w)
{
    sw_end_seek(pl_w);
}

/* a4: the switch's end */
static void em_reada4(PLW *pl_w)
{
    pl_w->em_sw_cnt--;
    next_read(pl_w);
}

/* Group 11: a throw, or if it can't be made, the attack read. */
static void em_readb(PLW *pl_w)
{
    if ((pl_w->em_read_buff0 & 0xFF) >= 1) {
        em_err_w2[pl_w->pl_id] = pl_w->em_read_buff0;
        error_to_taiki(pl_w, 23);
        return;
    }
    pl_w->em_read_buff2 = a0_read(2);
    a0_work_calc(2);
    pl_w->nage_status = pl_w->em_read_buff2 >> 8;
    pl_w->atck_status = pl_w->em_read_buff2;
    if (pl_nage_on(pl_w)) {
        pl_w->em_routine_2 = 7;
        pl_w->em_routine_3 = 0;
        pl_nage_set(pl_w);
    } else {
        pl_w->em_routine_2 = 3;
        pl_w->em_routine_3 = 0;
        pl_w->routine_0 = 1;
        pl_w->routine_1 = 0;
        pl_w->routine_2 = 5;
        pl_w->routine_3 = 0;
        cancel_time_set(pl_w);
        pl_w->pl_atck_flag = 1;
        pl_w->chr_dir = pl_w->pl_chr_dir;
        pl_w->hit_flag = 0;
        pl_w->atck_lever = KEY_BACK;
        pl_w->em_dir = 1;
        pl_w->atck_level = 1;
        pl_w->atck_kind = pl_w->em_read_buff2 >> 8;
        pl_w->atck_status = pl_w->em_read_buff2;
    }
}

static unsigned char emlib_limit_tbl[PL_MAX] = {
    28, 15, 20, 12, 8, 4, 4, 12, 15, 17, 18, 5, 4, 26, 13, 22,
    12, 4, 4, 5, 4, 21, 21, 21, 20, 19, 3, 18, 19, 22, 19, 18,
    3, 20, 19, 21, 22, 21, 20, 21, 12, 21, 14, 14, 21, 28, 23, 17,
};

/* Group 12: a library script of the character's, and the return from it. */
static void em_readc(PLW *pl_w)
{
    switch (pl_w->em_read_buff0 & 0xF) {
    case 0:
        pl_w->em_read_buff2 = a0_read(2);
        a0_work_calc(2);
        if (pl_w->em_read_buff2 >= emlib_limit_tbl[pl_w->pl_type]) {
            next_read(pl_w);
        } else {
            lib_ptr[pl_w->pl_id] = a0_adrs_ret();
            a0 = (unsigned short *)EM_BIN_TOP(pl_w->table_bin->bin_eml, pl_w->em_read_buff2);
            em_read_init();
            next_read(pl_w);
        }
        break;
    case 1:
        a0 = pl_w->em_read_ptr = lib_ptr[pl_w->pl_id];
        em_read_init();
        next_read(pl_w);
        break;
    }
}

/* A case that fails: the commands up to the next case passed over. */
static void sw_case_seek(PLW *pl_w)
{
    d6_w = pl_w->em_sw_cnt;
    sw_read_sub(pl_w);
    next_read(pl_w);
}

/* A case's end: the commands up to the switch's end passed over. */
static void sw_end_seek(PLW *pl_w)
{
    d6_w = pl_w->em_sw_cnt;
    es_read_sub(pl_w);
    next_read(pl_w);
}

/* A command passed over, and those after it to the next case. */
static void sw_read_sub(PLW *pl_w)
{
    static void (*sw_read_tbl[11])(PLW *) = {
        sw_read0, sw_read1, sw_read2, sw_read3, sw_read3, sw_read3,
        sw_read6, sw_read7, sw_read7, sw_read9, sw_reada,
    };
    short work;

    work = sw_a0_read(1);
    a0_work_calc(1);
    if (work < 0) {
        em_err_w2[pl_w->pl_id] = work;
        error_to_taiki(pl_w, 24);
    } else if (work >= 11) {
        em_err_w2[pl_w->pl_id] = work;
        error_to_taiki(pl_w, 24);
    } else {
        sw_read_tbl[work](pl_w);
    }
}

/* group 0's, by the words each takes */
static void sw_read0(PLW *pl_w)
{
    static void (*sw_read0_tbl[19])() = {
        param1_read, no_read, no_read, no_read, param1_read, no_read, param1_read,
        param1_read, no_read, no_read, no_read, no_read, no_read, param1_read,
        param2_read, param2_read, no_read, no_read, no_read,
    };
    unsigned short work;

    work = sw_a0_read(1);
    a0_work_calc(1);
    if (work >= 19) {
        em_err_w2[pl_w->pl_id] = work;
        error_to_taiki(pl_w, 25);
    } else {
        sw_read0_tbl[work](pl_w);
        sw_read_sub(pl_w);
    }
}

/* group 1's */
static void sw_read1(PLW *pl_w)
{
    static void (*sw_read1_tbl[13])() = {
        param1_read, param1_read, param1_read, param1_read, param1_read, param2_read, param2_read,
        param2_read, no_read, no_read, no_read, param1_read, param1_read,
    };
    unsigned short work;

    work = sw_a0_read(1);
    a0_work_calc(1);
    if (work >= 13) {
        em_err_w2[pl_w->pl_id] = work;
        error_to_taiki(pl_w, 26);
    } else {
        sw_read1_tbl[work](pl_w);
        sw_read_sub(pl_w);
    }
}

/* group 2's: three words */
static void sw_read2(PLW *pl_w)
{
    a0_work_calc(1);
    a0_work_calc(6);
    sw_read_sub(pl_w);
}

/* groups 3, 4 and 5: a word */
static void sw_read3(PLW *pl_w)
{
    a0_work_calc(1);
    param1_read();
    sw_read_sub(pl_w);
}

/* group 6's: an if inside is passed over whole */
static void sw_read6(PLW *pl_w)
{
    unsigned short work;

    work = sw_a0_read(1);
    a0_work_calc(1);
    switch (work) {
    case 0:
        work = sw_a0_read(2);
        a0_work_calc(2);
        if (work >= 44) {
            em_err_w2[pl_w->pl_id] = work;
            error_to_taiki(pl_w, 27);
        } else {
            es_read60_tbl[work](pl_w);
            sw_read_sub(pl_w);
        }
        break;
    case 1:
    case 2:
        sw_read_sub(pl_w);
        break;
    default:
        em_err_w2[pl_w->pl_id] = work;
        error_to_taiki(pl_w, 28);
        break;
    }
}

/* groups 7 and 8: no words */
static void sw_read7(PLW *pl_w)
{
    a0_work_calc(1);
    sw_read_sub(pl_w);
}

/* group 9's */
static void sw_read9(PLW *pl_w)
{
    static void (*sw_read9_tbl[4])() = {
        param2_read,
        param2_read,
        no_read,
        no_read,
    };
    unsigned short work;

    work = sw_a0_read(1);
    a0_work_calc(1);
    if (work >= 4) {
        em_err_w2[pl_w->pl_id] = work;
        error_to_taiki(pl_w, 29);
    } else {
        sw_read9_tbl[work](pl_w);
        sw_read_sub(pl_w);
    }
}

/* group 10's: a switch inside is passed over whole; this switch's own next case or default stops it */
static void sw_reada(PLW *pl_w)
{
    unsigned short work;
    short work2;

    work = sw_a0_read(1);
    a0_work_calc(1);
    switch (work) {
    case 0:
        pl_w->em_sw_cnt++;
        work2 = sw_a0_read(2);
        a0_work_calc(2);
        if (work2 >= 44) {
            em_err_w2[pl_w->pl_id] = work;
            error_to_taiki(pl_w, 30);
        } else {
            es_read60_tbl[work2](pl_w);
            sw_read_sub(pl_w);
        }
        break;
    case 1:
        if (pl_w->em_sw_cnt == d6_w) {
            a0_work_calc(-2);
            break;
        }
        work2 = sw_a0_read(2);
        a0_work_calc(2);
        if (work2 >= 44) {
            em_err_w2[pl_w->pl_id] = work;
            error_to_taiki(pl_w, 31);
        } else {
            es_read60_tbl[work2](pl_w);
            sw_read_sub(pl_w);
        }
        break;
    case 2:
        if (pl_w->em_sw_cnt != d6_w) {
            sw_read_sub(pl_w);
        } else {
            a0_work_calc(-2);
        }
        break;
    case 3:
        sw_read_sub(pl_w);
        break;
    case 4:
        pl_w->em_sw_cnt--;
        d5_w = d6_w;
        d5_w -= pl_w->em_sw_cnt;
        if (d5_w != 1) {
            sw_read_sub(pl_w);
        }
        break;
    }
}

/* A command passed over, and those after it to the switch's end. */
static void es_read_sub(PLW *pl_w)
{
    static void (*es_read_tbl[11])(PLW *) = {
        es_read0, es_read1, es_read2, es_read3, es_read3, es_read3,
        es_read6, es_read7, es_read7, es_read9, es_reada,
    };
    short work;

    work = sw_a0_read(1);
    a0_work_calc(1);
    if (work < 0) {
        em_err_w2[pl_w->pl_id] = work;
        error_to_taiki(pl_w, 32);
    } else if (work >= 11) {
        em_err_w2[pl_w->pl_id] = work;
        error_to_taiki(pl_w, 32);
    } else {
        es_read_tbl[work](pl_w);
    }
}

static void es_read0(PLW *pl_w)
{
    static void (*es_read0_tbl[19])() = {
        param1_read, no_read, no_read, no_read, param1_read, no_read, param1_read,
        param1_read, no_read, no_read, no_read, no_read, no_read, param1_read,
        param2_read, param2_read, no_read, no_read, no_read,
    };
    unsigned short work;

    work = sw_a0_read(1);
    a0_work_calc(1);
    if (work >= 19) {
        em_err_w2[pl_w->pl_id] = work;
        error_to_taiki(pl_w, 33);
    } else {
        es_read0_tbl[work](pl_w);
        es_read_sub(pl_w);
    }
}

static void es_read1(PLW *pl_w)
{
    static void (*es_read1_tbl[13])() = {
        param1_read, param1_read, param1_read, param1_read, param1_read, param2_read, param2_read,
        param2_read, no_read, no_read, no_read, param1_read, param1_read,
    };
    unsigned short work;

    work = sw_a0_read(1);
    a0_work_calc(1);
    if (work >= 13) {
        em_err_w2[pl_w->pl_id] = work;
        error_to_taiki(pl_w, 34);
    } else {
        es_read1_tbl[work](pl_w);
        es_read_sub(pl_w);
    }
}

static void es_read2(PLW *pl_w)
{
    a0_work_calc(1);
    a0_work_calc(6);
    es_read_sub(pl_w);
}

static void es_read3(PLW *pl_w)
{
    a0_work_calc(1);
    param1_read();
    es_read_sub(pl_w);
}

static void es_read6(PLW *pl_w)
{
    unsigned short work;
    short work2;

    work = sw_a0_read(1);
    a0_work_calc(1);
    switch (work) {
    case 0:
        work2 = sw_a0_read(2);
        a0_work_calc(2);
        if (work2 >= 44) {
            em_err_w2[pl_w->pl_id] = work;
            error_to_taiki(pl_w, 35);
        } else {
            es_read60_tbl[work2](pl_w);
            es_read_sub(pl_w);
        }
        break;
    case 1:
    case 2:
        es_read_sub(pl_w);
        break;
    default:
        em_err_w2[pl_w->pl_id] = work;
        error_to_taiki(pl_w, 36);
        break;
    }
}

static void es_read7(PLW *pl_w)
{
    a0_work_calc(1);
    es_read_sub(pl_w);
}

static void es_read9(PLW *pl_w)
{
    static void (*es_read9_tbl[4])() = {
        param2_read,
        param2_read,
        no_read,
        no_read,
    };
    unsigned short work;

    work = sw_a0_read(1);
    a0_work_calc(1);
    if (work >= 4) {
        em_err_w2[pl_w->pl_id] = work;
        error_to_taiki(pl_w, 37);
    } else {
        es_read9_tbl[work](pl_w);
        es_read_sub(pl_w);
    }
}

/* group 10's: a switch inside is passed over whole; this switch's own end stops it */
static void es_reada(PLW *pl_w)
{
    unsigned short work;
    short work2;

    work = sw_a0_read(1);
    a0_work_calc(1);
    switch (work) {
    case 0:
        pl_w->em_sw_cnt++;
    case 1:
        work2 = sw_a0_read(2);
        a0_work_calc(2);
        if (work2 >= 44) {
            em_err_w2[pl_w->pl_id] = work;
            error_to_taiki(pl_w, 38);
        } else {
            es_read60_tbl[work2](pl_w);
            es_read_sub(pl_w);
        }
        break;
    case 2:
    case 3:
        es_read_sub(pl_w);
        break;
    case 4:
        pl_w->em_sw_cnt--;
        d5_w = d6_w;
        d5_w -= pl_w->em_sw_cnt;
        if (d5_w != 1) {
            es_read_sub(pl_w);
        }
        break;
    default:
        em_err_w2[pl_w->pl_id] = work;
        error_to_taiki(pl_w, 39);
        break;
    }
}

/* The script's current move, by em_routine_2. */
static inline void em_move(PLW *pl_w)
{
    static void (*em_read_tbl[8])(PLW *) = {
        em_move0, em_move1, em_move2, em_move3, em_move4, em_move5, em_move6, em_move7,
    };

    em_read_tbl[pl_w->em_routine_2](pl_w);
}

/* Group 0's moves: a wait, by em_routine_3. */
static void em_move0(PLW *pl_w)
{
    static void (*em_read_tbl[14])(PLW *) = {
        em_move00, em_move01, em_move02, em_move03, em_move04, em_move05, em_move06,
        em_move07, em_move08, em_move09, em_move0a, em_move0b, em_move0c, em_move0d,
    };

    em_read_tbl[pl_w->em_routine_3](pl_w);
}

/* 00: for em_timer frames */
static void em_move00(PLW *pl_w)
{
    if (em_yoke_ck(pl_w, pl_w->vs_player)) {
        em_yoke_set(pl_w);
        return;
    }
    pl_w->em_timer--;
    if (pl_w->em_timer > 0) {
        return;
    }
    pl_w->em_timer = 0;
    em_move_exit(pl_w);
}

/* 01: until it stands */
static void em_move01(PLW *pl_w)
{
    if (em_yoke_ck(pl_w, pl_w->vs_player)) {
        em_yoke_set(pl_w);
    } else if (!pl_w->routine_2 || pl_w->pl_stand_flag) {
        em_move_exit(pl_w);
    }
}

/* 02: until it crouches */
static void em_move02(PLW *pl_w)
{
    if (em_yoke_ck(pl_w, pl_w->vs_player)) {
        em_yoke_set(pl_w);
    } else if (!pl_w->routine_2 || !pl_w->pl_stand_flag) {
        em_move_exit(pl_w);
    }
}

/* 03: while the opponent jumps */
static void em_move03(PLW *pl_w)
{
    if (em_yoke_ck(pl_w, pl_w->vs_player)) {
        em_yoke_set(pl_w);
    } else if (pl_w->vs_player->jump_flag != 1) {
        em_move_exit(pl_w);
    }
}

/* 04: until the opponent falls to the height read */
static void em_move04(PLW *pl_w)
{
    PLW *vs = pl_w->vs_player;

    if (em_yoke_ck(pl_w, vs)) {
        em_yoke_set(pl_w);
    } else if (vs->jump_flag != 1) {
        em_move_exit(pl_w);
    } else if (vs->disp_pos.yy.w.h <= pl_w->em_read_buff2 + vs->land_pos && vs->rate_y < 0) {
        em_move_exit(pl_w);
    }
}

/* 05: none */
static void em_move05(PLW *pl_w)
{
    em_move_exit(pl_w);
}

/* 06: for em_timer frames, attacking when it can */
static void em_move06(PLW *pl_w)
{
    if (em_yoke_ck(pl_w, pl_w->vs_player)) {
        em_yoke_set(pl_w);
    } else {
        pl_w->em_timer--;
        if (pl_w->em_timer <= 0) {
            pl_w->em_timer = 0;
            em_move_exit(pl_w);
        } else if (auto_atck_set(pl_w)) {
            em_atck_start(pl_w);
        }
    }
}

/* 07: while the opponent's shot is farther than the distance read */
static void em_move07(PLW *pl_w)
{
    PLW *vs = pl_w->vs_player;
    HITW *sh = vs->pl_shl_adrs;

    if (em_yoke_ck(pl_w, vs)) {
        em_yoke_set(pl_w);
    } else if (!vs->pl_shl_cnt || !sh || !sh->routine_0) {
        em_move_exit(pl_w);
    } else if (atck_dist_calc(pl_w, sh) <= pl_w->em_read_buff2) {
        em_move_exit(pl_w);
    }
}

/* 08: for em_timer frames, whatever comes */
static void em_move08(PLW *pl_w)
{
    pl_w->em_timer--;
    if (pl_w->em_timer <= 0) {
        pl_w->em_timer = 0;
        em_move_exit(pl_w);
        return;
    }
}

/* 09: while its own shot is out */
static void em_move09(PLW *pl_w)
{
    if (em_yoke_ck(pl_w, pl_w->vs_player)) {
        em_yoke_set(pl_w);
        return;
    }
    if (!pl_w->pl_shl_cnt) {
        em_move_exit(pl_w);
        return;
    }
    if (pl_w->pl_shl_adrs) {
        return;
    }
    em_move_exit(pl_w);
}

/* 0a: until the opponent can be thrown */
static void em_move0a(PLW *pl_w)
{
    if (em_yoke_ck(pl_w, pl_w->vs_player)) {
        em_yoke_set(pl_w);
        return;
    }
    if (em_catch_ck(pl_w)) {
        em_move_exit(pl_w);
    }
}

/* 0b: for em_timer frames, or until the opponent is within the distance read */
static void em_move0b(PLW *pl_w)
{
    if (em_yoke_ck(pl_w, pl_w->vs_player)) {
        em_yoke_set(pl_w);
        return;
    }
    pl_w->em_timer--;
    if (pl_w->em_timer > 0 && pl_w->em_target_dist > pl_w->em_read_buff2) {
        return;
    }
    pl_w->em_timer = 0;
    em_move_exit(pl_w);
}

/* 0c: or until it is farther */
static void em_move0c(PLW *pl_w)
{
    if (em_yoke_ck(pl_w, pl_w->vs_player)) {
        em_yoke_set(pl_w);
        return;
    }
    pl_w->em_timer--;
    if (pl_w->em_timer > 0 && pl_w->em_target_dist <= pl_w->em_read_buff2) {
        return;
    }
    pl_w->em_timer = 0;
    em_move_exit(pl_w);
}

/* 0d: until the opponent can be thrown, and isn't kept from it */
static void em_move0d(PLW *pl_w)
{
    if (em_yoke_ck(pl_w, pl_w->vs_player)) {
        em_yoke_set(pl_w);
        return;
    }
    if (em_catch_ck2(pl_w)) {
        em_move_exit(pl_w);
    }
}

/* Group 1's moves: a walk, by em_routine_3. */
static void em_move1(PLW *pl_w)
{
    static void (*em_move1_tbl[11])(PLW *) = {
        em_move10, em_move11, em_move12, em_move13, em_move13, em_move15,
        em_move16, em_move17, em_move18, em_move19, em_move1a,
    };

    em_move1_tbl[pl_w->em_routine_3](pl_w);
}

/* walking into the screen's edge */
static int walk_stop_check(PLW *pl_w)
{
    if ((!pl_w->chr_dir && pl_w->dir == 0 && pl_w->pl_kabe_flag == 1)
        || (pl_w->chr_dir && pl_w->dir == 0 && pl_w->pl_kabe_flag == 2)
        || (!pl_w->chr_dir && pl_w->dir && pl_w->pl_kabe_flag == 2)
        || (pl_w->chr_dir && pl_w->dir && pl_w->pl_kabe_flag == 1)) {
        return 1;
    }
    return 0;
}

/* 10: until the opponent is within the distance read */
static void em_move10(PLW *pl_w)
{
    if (em_yoke_ck(pl_w, pl_w->vs_player)) {
        em_yoke_set(pl_w);
        return;
    }
    if (!pl_w->routine_2) {
        em_move_exit(pl_w);
    } else if (pl_w->em_target_dist <= pl_w->em_read_buff2) {
        em_move_exit(pl_w);
    } else if (walk_stop_check(pl_w)) {
        em_move_exit(pl_w);
    }
}

/* 11: until it is farther */
static void em_move11(PLW *pl_w)
{
    if (em_yoke_ck(pl_w, pl_w->vs_player)) {
        em_yoke_set(pl_w);
        return;
    }
    if (!pl_w->routine_2) {
        em_move_exit(pl_w);
    } else if (pl_w->em_target_dist > pl_w->em_read_buff2) {
        em_move_exit(pl_w);
    } else if (walk_stop_check(pl_w)) {
        em_move_exit(pl_w);
    }
}

/* 12: to the distance read, either way */
static void em_move12(PLW *pl_w)
{
    short work;

    if (em_yoke_ck(pl_w, pl_w->vs_player)) {
        em_yoke_set(pl_w);
        return;
    }
    if (!pl_w->routine_2) {
        em_move_exit(pl_w);
    } else if (pl_w->pl_kabe_flag) {
        em_move_exit(pl_w);
    } else {
        work = pl_w->em_read_buff2 - pl_w->em_target_dist;
        if (work < 0) {
            work = -work;
        }
        work += 3;
        if (work < 6) {
            em_move_exit(pl_w);
        } else {
            if (pl_w->em_target_dist > pl_w->em_read_buff2) {
                pl_w->em_dir = 0;
            } else {
                pl_w->em_dir = 1;
            }
            if (walk_stop_check(pl_w)) {
                em_move_exit(pl_w);
            }
        }
    }
}

/* 13, 14: for em_timer frames */
static void em_move13(PLW *pl_w)
{
    if (em_yoke_ck(pl_w, pl_w->vs_player)) {
        em_yoke_set(pl_w);
        return;
    }
    if (!pl_w->routine_2) {
        em_move_exit(pl_w);
    } else {
        pl_w->em_timer--;
        if (pl_w->em_timer <= 0) {
            pl_w->em_timer = 0;
            em_move_exit(pl_w);
        } else if (pl_w->dir && walk_stop_check(pl_w)) {
            em_move_exit(pl_w);
        }
    }
}

/* 15-17: as 10-12, for em_timer frames at most */
static void em_move15(PLW *pl_w)
{
    if (em_yoke_ck(pl_w, pl_w->vs_player)) {
        em_yoke_set(pl_w);
        return;
    }
    if (!pl_w->routine_2) {
        em_move_exit(pl_w);
    } else {
        pl_w->em_timer--;
        if (pl_w->em_timer <= 0) {
            pl_w->em_timer = 0;
            em_move_exit(pl_w);
        } else if (pl_w->em_target_dist <= pl_w->em_read_buff2) {
            em_move_exit(pl_w);
        } else if (walk_stop_check(pl_w)) {
            em_move_exit(pl_w);
        }
    }
}

static void em_move16(PLW *pl_w)
{
    if (em_yoke_ck(pl_w, pl_w->vs_player)) {
        em_yoke_set(pl_w);
        return;
    }
    if (!pl_w->routine_2) {
        em_move_exit(pl_w);
    } else {
        pl_w->em_timer--;
        if (pl_w->em_timer <= 0) {
            pl_w->em_timer = 0;
            em_move_exit(pl_w);
        } else if (pl_w->em_target_dist > pl_w->em_read_buff2) {
            em_move_exit(pl_w);
        } else if (walk_stop_check(pl_w)) {
            em_move_exit(pl_w);
        }
    }
}

static void em_move17(PLW *pl_w)
{
    short work;

    if (em_yoke_ck(pl_w, pl_w->vs_player)) {
        em_yoke_set(pl_w);
        return;
    }
    if (!pl_w->routine_2) {
        em_move_exit(pl_w);
    } else {
        pl_w->em_timer--;
        if (pl_w->em_timer <= 0) {
            pl_w->em_timer = 0;
            em_move_exit(pl_w);
        } else if (pl_w->pl_kabe_flag - pl_w->chr_dir == 1) {
            em_move_exit(pl_w);
        } else {
            work = pl_w->em_read_buff2 - pl_w->em_target_dist;
            if (work < 0) {
                work = -work;
            }
            work += 3;
            if (work < 6) {
                em_move_exit(pl_w);
            } else {
                if (pl_w->em_target_dist > pl_w->em_read_buff2) {
                    pl_w->em_dir = 0;
                } else {
                    pl_w->em_dir = 1;
                }
                if (walk_stop_check(pl_w)) {
                    em_move_exit(pl_w);
                }
            }
        }
    }
}

/* 18: while it moves */
static void em_move18(PLW *pl_w)
{
    if (!pl_w->routine_2) {
        em_move_exit(pl_w);
        return;
    }
}

/* 19: for em_timer frames or to the screen's edge; each way out lets go of the stick */
static void em_move19(PLW *pl_w)
{
    if (em_yoke_ck(pl_w, pl_w->vs_player)) {
        em_yoke_set(pl_w);
        pl_w->atck_lever = 0;
        return;
    }
    if (!pl_w->routine_2) {
        em_move_exit(pl_w);
        pl_w->atck_lever = 0;
        return;
    }
    if (pl_w->em_timer <= 0) {
        em_move_exit(pl_w);
        pl_w->atck_lever = 0;
        return;
    }
    pl_w->em_timer--;
    if ((pl_w->dir == 0 && pl_w->pl_kabe_flag == 2) || (pl_w->dir == 1 && pl_w->pl_kabe_flag == 1)) {
        em_move_exit(pl_w);
        pl_w->atck_lever = 0;
    }
}

/* 1a: until the opponent is within the distance read, or to the screen's edge */
static void em_move1a(PLW *pl_w)
{
    if (em_yoke_ck(pl_w, pl_w->vs_player)) {
        em_yoke_set(pl_w);
        pl_w->atck_lever = 0;
        return;
    }
    if (!pl_w->routine_2) {
        em_move_exit(pl_w);
        pl_w->atck_lever = 0;
        return;
    }
    if (pl_w->em_target_dist <= pl_w->em_read_buff2) {
        em_move_exit(pl_w);
        pl_w->atck_lever = 0;
        return;
    }
    if ((pl_w->dir == 0 && pl_w->pl_kabe_flag == 2) || (pl_w->dir == 1 && pl_w->pl_kabe_flag == 1)) {
        em_move_exit(pl_w);
        pl_w->atck_lever = 0;
    }
}

/* Group 2's move: a jump. */
static void em_move2(PLW *pl_w)
{
    if (!pl_w->routine_2) {
        em_move_exit(pl_w);
    }
}

/* Group 3's moves: an attack, by em_routine_3. */
static void em_move3(PLW *pl_w)
{
    static void (*em_move3_tbl[4])(PLW *) = {
        em_move30,
        em_move31,
        em_move32,
        em_move33,
    };

    em_move3_tbl[pl_w->em_routine_3](pl_w);
}

static void em_move30(PLW *pl_w)
{
    if (!pl_w->routine_2) {
        em_move_exit(pl_w);
    }
}

/* 31: a combo: done once the hit lets the script's next attack follow */
static void em_move31(PLW *pl_w)
{
    if (!pl_w->routine_2) {
        em_move_exit(pl_w);
    } else if (pl_w->hit_flag) {
        if (pl_w->em_comb_flag) {
            pl_w->em_comb_flag = 0;
        }
        if (em_supercom_ck(pl_w)) {
            em_move_exit(pl_w);
        }
    }
}

/* 32: the gauge charged, for em_timer frames */
static void em_move32(PLW *pl_w)
{
    if (!pl_w->routine_2) {
        pl_w->em_timer = 0;
        em_move_exit(pl_w);
        pl_vc_stop(pl_w);
        pl_kiai_off_sd(pl_w);
        pl_char_set(pl_w, 0, 40);
    } else if (pl_w->em_timer <= 0) {
        pl_w->em_timer = 0;
        em_move_exit(pl_w);
        pl_vc_stop(pl_w);
        pl_kiai_off_sd(pl_w);
        pl_char_set(pl_w, 0, 40);
    } else {
        pl_w->pl_sw_buff.new |= KEY_HP | KEY_HK;
        pl_w->em_timer--;
    }
}

static void em_move33(PLW *pl_w)
{
    if (!pl_w->routine_2) {
        em_move_exit(pl_w);
    }
}

/* Group 4's move: a special move. */
static void em_move4(PLW *pl_w)
{
    if (!pl_w->routine_2) {
        em_move_exit(pl_w);
    }
}

/* Group 5's: a super combo. */
static void em_move5(PLW *pl_w)
{
    if (!pl_w->routine_2) {
        em_move_exit(pl_w);
    }
}

/* Group 6's: a guard, until it stands free again. */
static void em_move6(PLW *pl_w)
{
    if (pl_w->routine_0 == 1 && pl_w->routine_1 == 0 && pl_w->routine_2 == 0) {
        em_move_exit(pl_w);
    }
}

/* Group 7's: a throw. */
static void em_move7(PLW *pl_w)
{
    if (!pl_w->routine_2) {
        em_move_exit(pl_w);
    }
}

/* Whether the script's next command may follow the attack now: a combo's next attack, a shot, or a super combo. */
static int em_supercom_ck(PLW *pl_w)
{
    unsigned short work;

    if (pl_w->vs_player->damage_new < 0) {
        return 0;
    }
    a0 = pl_w->em_read_ptr;
    em_read_init();
    work = *a0;
    work >>= 8;
    switch (work) {
    case 3:
        pl_w->chain_flag = 1;
        return 1;
    case 4:
        if (!pl_w->cancel_cnt) {
            return 0;
        }
        if (pl_w->pl_shl_cnt) {
            return 0;
        }
        if (pl_w->pl_shl_adrs == 0) {
            return 1;
        } else {
            return 0;
        }
    case 5:
        if (!pl_w->cancel_cnt) {
            return 0;
        }
        return super_ck(pl_w);
    }
    return 0;
}

/* The move done: the script goes on. */
static inline void em_move_exit(PLW *pl_w)
{
    pl_w->em_routine_1 = 0;
    pl_w->em_routine_2 = 0;
    pl_w->em_routine_3 = 0;
}

/* Whether pl_w dodges vs's attack, by the move and the dodging chance. */
static inline int em_yoke_ck(PLW *pl_w, PLW *vs)
{
    if (pl_w->yoke_nai_flag) {
        return 0;
    }
    if (!vs->pl_shl_cnt && !vs->pl_atck_flag) {
        return 0;
    }
    if (vs->zip_adrs->zip3 < 0) {
        return 0;
    }
    if (eye_routine_ck(pl_w) == 0) {
        return 0;
    }
    return kakuritu_sub(pl_w, (unsigned int *)pl_w->table_bin->bin_emr);
}

/* The dodging script started at once. */
static inline void em_yoke_set(PLW *pl_w)
{
    pl_w->em_status = 2;
    pl_w->em_routine_0 = 0;
    pl_w->em_routine_1 = 0;
    pl_w->em_routine_2 = 0;
    pl_w->em_routine_3 = 0;
    enemy_read(pl_w);
}

/* The wait before an answer, by difficulty and chance. */
static inline void hansya_set(PLW *pl_w)
{
    static short em_nando_adj[32] = {
        -4, -3, -3, -3, -2, -2, -2, -2, -1, -1, -1, -1, -1, -1, -1, -1,
        0,  0,  0,  0,  0,  0,  0,  0,  1,  1,  1,  2,  2,  3,  3,  4,
    };
    static short em_hansya[32] = {
        36, 36, 35, 35, 34, 34, 33, 33, 32, 30, 28, 26, 24, 22, 20, 18,
        16, 14, 13, 12, 10, 8,  6,  4,  3,  2,  1,  1,  0,  0,  0,  0,
    };

    pl_w->em_timer = em_hansya[pl_w->pl_nando];
    pl_w->em_timer += em_nando_adj[Rnd() & 0x1F];
    if (pl_w->em_timer < 0) {
        pl_w->em_timer = 0;
    }
}

/* em_catch_ck, unless the opponent is kept from being thrown */
static inline int em_catch_ck2(PLW *pl_w)
{
    PLW *vs = pl_w->vs_player;

    if (vs->no_catch_cnt) {
        return 0;
    }
    return em_catch_ck(pl_w);
}

/* 1 if the opponent can be thrown now */
static int em_catch_ck(PLW *pl_w)
{
    PLW *vs = pl_w->vs_player;

    if (vs->routine_0 == 1 && vs->routine_1 == 1) {
        return vs->damage_r_no == 6;
    }
    if (vs->routine_0 == 1 && vs->routine_1 == 0) {
        if (vs->muteki_timer) {
            return 0;
        }
        if (vs->code_ptr->hit_no == 0) {
            return 0;
        }
        if (vs->jump_flag) {
            return 0;
        }
        return 1;
    }
    return 0;
}

/* An attack's word: its stick and buttons, then its special move or its throw. */
static void em_atck_read(PLW *pl_w, unsigned short val)
{
    pl_w->atck_lever = val & 0xF;
    pl_w->em_dir = (val & 8) ? 1 : 0;
    if (val & 0x1800) {
        val >>= 4;
        pl_w->pl_sp_kind = val & 0x3F;
        val >>= 6;
        pl_w->atck_kind = val & 1;
        val >>= 3;
        pl_w->atck_level = val & 7;
    } else {
        pl_w->em_nage_req = val & 0xF0;
        val >>= 8;
        pl_w->atck_status = val & 3;
        val >>= 2;
        pl_w->atck_kind = val & 1;
        val >>= 3;
        pl_w->atck_level = val & 7;
    }
}

/* A condition's two words passed over. */
static inline void param2_read(void)
{
    a0_work_calc(2);
    a0_work_calc(2);
}

/* A condition's word passed over. */
static inline void param1_read(void)
{
    a0_work_calc(2);
}

/* A condition with no words. */
static void no_read(void)
{
}

/* Back on its feet: the script goes on, starts again, or either by chance, by em_tbl_status. */
void enemy_reset(PLW *pl_w)
{
    static void (*em_read_tbl[3])(PLW *) = {
        em_reset0,
        em_reset1,
        em_reset2,
    };

    if (pl_w->em_tbl_status >= 3) {
        pl_w->em_tbl_status = 1;
    }
    em_read_tbl[pl_w->em_tbl_status](pl_w);
}

/* the script goes on (inlined in em_reset2) */
#pragma auto_inline on
static void em_reset0(PLW *pl_w)
{
    em_move_exit(pl_w);
}

#pragma auto_inline reset

/* the waiting script starts again */
static void em_reset1(PLW *pl_w)
{
    pl_w->em_status = 0;
    pl_w->em_if_cnt = 0;
    pl_w->em_sw_cnt = 0;
    pl_w->em_tbl_status = pl_w->em_tbl_keep;
    pl_w->em_status = 0;
    a0 = pl_w->em_read_ptr = pl_w->em_taiki_ptr;
    em_read_init();
    pl_w->em_read_buff0 = a0_read(2);
    a0_work_calc(2);
    if ((pl_w->em_read_buff0 & 0xFF00) == 0xFF00) {
        taiki_reset(pl_w);
        next_read_sub(pl_w);
    }
}

/* either, by its difficulty's chance */
static void em_reset2(PLW *pl_w)
{
    if (kakuritu_sub(pl_w, reset_ritu_tbl)) {
        em_reset0(pl_w);
    } else {
        em_reset1(pl_w);
    }
}

/* Starts the special move read, or the super combo if the word asks and the gauge holds one; 1 if it started. */
int em_special_set(PLW *pl_w)
{
    if (pl_w->em_read_buff2 & 0x1000) {
        if (super_ck(pl_w) == 0) {
            return 0;
        }
        if (em_special_ck(pl_w) == 0) {
            return 0;
        }
        pl_w->em_routine_2 = 5;
        pl_w->routine_2 = 8;
    } else {
        if (em_special_ck(pl_w) == 0) {
            return 0;
        }
        pl_w->em_routine_2 = 4;
        pl_w->routine_2 = 7;
    }
    pl_w->em_routine_3 = 0;
    pl_w->routine_0 = 1;
    pl_w->routine_1 = 0;
    pl_w->routine_3 = 0;
    pl_w->pl_atck_flag = 1;
    if (!pl_w->jump_flag) {
        pl_w->chr_dir = pl_w->pl_chr_dir;
    }
    pl_w->hit_flag = 0;
    pl_w->pl_stand_flag = 0;
    return 1;
}

void em_init_yu(void)
{
    em_err_w[0] = 0;
    em_err_w[1] = 0;
}
