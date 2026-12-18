/* Animations stepped and started for the fighters and their effects, and the fighters hidden for a round's end. */
#include "demo.h"
#include "draw.h"
#include "o_sub2.h"
#include "player.h"
#include "q_sound.h"
#include "sound.h"
#include "system.h"
#include "trans.h"
#include "work.h"

void cpsprsyc(void)
{
}

/* An effect's animation moved on a frame; its sign bit once it has ended. */
char shell_char_move(HITW *wk)
{
    if ((wk->code_ptr->seq_type & SEQ_END) != SEQ_END) {
        if (--wk->trans.chr_cnt == 0) {
            wk->code_ptr++;
            if (wk->trans.seq_type & SEQ_LOOP) {
                wk->code_ptr = CODE_LOOP(wk->table_bin, wk->code_ptr);
                wk->trans.chr00 = wk->code_ptr->chr_type0;
                wk->trans.chr01 = wk->code_ptr->chr_type1;
                wk->trans.chr_cnt = wk->code_ptr->chr_cnt;
                wk->trans.seq_type = wk->code_ptr->seq_type;
                wk->trans.pno = wk->code_ptr->pno;
                wk->pat_tbl_ptr = &wk->pat_tbl_top[wk->code_ptr->hit_no];
            } else if ((wk->code_ptr->seq_type & SEQ_END) == SEQ_END) {
                wk->trans.chr00 = wk->code_ptr->chr_type0;
                wk->trans.chr01 = wk->code_ptr->chr_type1;
                wk->trans.chr_cnt = wk->code_ptr->chr_cnt;
                wk->trans.seq_type = -1;
                wk->trans.pno = wk->code_ptr->pno;
                wk->pat_tbl_ptr = &wk->pat_tbl_top[wk->code_ptr->hit_no];
            } else {
                wk->trans.chr00 = wk->code_ptr->chr_type0;
                wk->trans.chr01 = wk->code_ptr->chr_type1;
                wk->trans.chr_cnt = wk->code_ptr->chr_cnt;
                wk->trans.seq_type = wk->code_ptr->seq_type;
                wk->trans.pno = wk->code_ptr->pno;
                wk->pat_tbl_ptr = &wk->pat_tbl_top[wk->code_ptr->hit_no];
            }
            if ((short)wk->code_ptr->snd_req != -1) {
                wk_chr_tbl_sd((WORK *)wk, wk->code_ptr->snd_req);
            }
        }
    } else {
        wk->trans.seq_type = -1;
    }
    return wk->trans.seq_type & 0x80;
}

/* The same for an effect whose steps are short. */
char ef_char_move(WORK *wk)
{
    EF_CODE *ptr = (EF_CODE *)wk->code_ptr;

    if ((ptr->seq_type & SEQ_END) != SEQ_END) {
        if (--wk->trans.chr_cnt == 0) {
            ptr++;
            if (wk->trans.seq_type & SEQ_LOOP) {
                ptr = CODE_LOOP(wk->table_bin, ptr);
                wk->trans.chr00 = ptr->chr_type0;
                wk->trans.chr01 = ptr->chr_type1;
                wk->trans.chr_cnt = ptr->chr_cnt;
                wk->trans.seq_type = ptr->seq_type;
                wk->trans.pno = ptr->pno;
            } else if ((ptr->seq_type & SEQ_END) == SEQ_END) {
                wk->trans.chr00 = ptr->chr_type0;
                wk->trans.chr01 = ptr->chr_type1;
                wk->trans.chr_cnt = ptr->chr_cnt;
                wk->trans.seq_type = -1;
                wk->trans.pno = ptr->pno;
            } else {
                wk->trans.chr00 = ptr->chr_type0;
                wk->trans.chr01 = ptr->chr_type1;
                wk->trans.chr_cnt = ptr->chr_cnt;
                wk->trans.seq_type = ptr->seq_type;
                wk->trans.pno = ptr->pno;
            }
            wk->code_ptr = (CODE_TBL *)ptr;
            if ((short)wk->code_ptr->snd_req != -1) {
                wk_chr_tbl_sd(wk, wk->code_ptr->snd_req);
            }
        }
    } else {
        wk->trans.seq_type = -1;
    }
    return wk->trans.seq_type & 0x80;
}

/* The fighter's animation moved on while its step's zip1 has bit 1. */
char hs_char_move(PLW *pl_w)
{
    if (pl_w->zip_adrs->zip1 & 1) {
        pl_char_move(pl_w);
    }
    return pl_w->trans.seq_type & 0x80;
}

/* The same with bit 2. */
char hs_char_move2(PLW *pl_w)
{
    if (pl_w->zip_adrs->zip1 & 2) {
        pl_char_move(pl_w);
    }
    return pl_w->trans.seq_type & 0x80;
}

/* The fighter's step set to code: its boxes, its zip, its picture and timer, and its sound. */
static inline void pl_code_set(PLW *pl_w, CODE_TBL *code)
{
    pl_w->code_ptr = code;
    pl_w->pat_tbl_ptr = &pl_w->pat_tbl_top[pl_w->code_ptr->hit_no];
    pl_w->zip_adrs = &pl_w->zip_adrs_top[pl_w->code_ptr->zip_no];
    pl_w->trans.chr00 = pl_w->code_ptr->chr_type0;
    pl_w->trans.chr01 = pl_w->code_ptr->chr_type1;
    pl_w->trans.chr_cnt = pl_w->code_ptr->chr_cnt;
    pl_w->trans.seq_type = pl_w->code_ptr->seq_type;
    pl_w->trans.pno = pl_w->code_ptr->pno;
    pl_w->trans.fm_no = pl_w->code_ptr->fm_no;
    pl_w->trans.pl_free = pl_w->code_ptr->pl_free;
    if ((short)pl_w->code_ptr->snd_req != -1) {
        pl_chr_tbl_sd(pl_w, pl_w->code_ptr->snd_req);
    }
}

/* The fighter's animation moved on a frame; its sign bit once it has ended. */
char pl_char_move(PLW *pl_w)
{
    if ((pl_w->code_ptr->seq_type & SEQ_END) != SEQ_END) {
        if (--pl_w->trans.chr_cnt == 0) {
            pl_w->code_ptr++;
            if (pl_w->trans.seq_type & SEQ_LOOP) {
                pl_code_set(pl_w, CODE_LOOP(pl_w->table_bin, pl_w->code_ptr));
            } else if ((pl_w->code_ptr->seq_type & SEQ_END) == SEQ_END) {
                pl_code_set(pl_w, pl_w->code_ptr);
                pl_w->trans.seq_type = -1;
            } else {
                pl_code_set(pl_w, pl_w->code_ptr);
            }
        }
    } else {
        pl_w->trans.seq_type = -1;
    }
    return pl_w->trans.seq_type & 0x80;
}

/* Animation tblofst of the fighter's table tblno started. */
void pl_char_set(PLW *pl_w, int tblno, int tblofst)
{
    unsigned int *chr_ptr;

    pl_w->chrno = tblno;
    pl_w->tblno = tblofst;
    chr_ptr = (unsigned int *)pl_w->char_tbl;
    chr_ptr = TBL_BIN_AT(pl_w->table_bin, chr_ptr[tblno]);
    pl_code_set(pl_w, TBL_BIN_AT(pl_w->table_bin, chr_ptr[tblofst]));
}

/* An effect's animation tblno started, from the table char_top. */
void shell_char_set(HITW *wk, unsigned int *char_top, int tblno)
{
    wk->code_ptr = TBL_BIN_AT(wk->table_bin, char_top[tblno]);
    wk->trans.chr00 = wk->code_ptr->chr_type0;
    wk->trans.chr01 = wk->code_ptr->chr_type1;
    wk->trans.chr_cnt = wk->code_ptr->chr_cnt;
    wk->trans.seq_type = wk->code_ptr->seq_type;
    wk->trans.pno = wk->code_ptr->pno;
    wk->pat_tbl_ptr = &wk->pat_tbl_top[wk->code_ptr->hit_no];
    if ((short)wk->code_ptr->snd_req != -1) {
        wk_chr_tbl_sd((WORK *)wk, wk->code_ptr->snd_req);
    }
}

/* The same for an effect without boxes. */
void ef_char_set(WORK *wk, unsigned int *char_top, int tblno)
{
    wk->code_ptr = TBL_BIN_AT(wk->table_bin, char_top[tblno]);
    wk->trans.chr00 = wk->code_ptr->chr_type0;
    wk->trans.chr01 = wk->code_ptr->chr_type1;
    wk->trans.chr_cnt = wk->code_ptr->chr_cnt;
    wk->trans.seq_type = wk->code_ptr->seq_type;
    wk->trans.pno = wk->code_ptr->pno;
    if ((short)wk->code_ptr->snd_req != -1) {
        wk_chr_tbl_sd(wk, wk->code_ptr->snd_req);
    }
}

/* The fighter's caught animation started at step tblofst. */
void catch_char_set(PLW *pl_w, int tblofst)
{
    unsigned int *chr_ptr;

    pl_w->chrno = 1;
    pl_w->tblno = tblofst;
    chr_ptr = (unsigned int *)pl_w->char_tbl;
    chr_ptr = TBL_BIN_AT(pl_w->table_bin, chr_ptr[1]);
    pl_w->code_ptr = TBL_BIN_AT(pl_w->table_bin, chr_ptr[0]);
    pl_code_set(pl_w, pl_w->code_ptr + tblofst);
}

/* Both fighters hidden. */
void gouki_mp_on(void)
{
    Sys->akebono_timer = -1;
    player_work[0].in_screen = 0;
    player_work[1].in_screen = 0;
}

/* Both fighters shown again, and the round's end let go on unless em is being hit. */
void gouki_mp_off(PLW *em)
{
    if (Sys->akebono_timer <= -1 && em->damage_new >= 0) {
        Sys->akebono_timer = 0;
    }
    player_work[0].in_screen = 1;
    player_work[1].in_screen = 1;
}

/* The round's end: its sounds, by how it ended, and the wait before the next. */
void akebono_pull(void)
{
    if (Sys->round_clr_flag
        && Sys->akebono_type
        && Sys->win_player != -1
        && Sys->akebono_timer <= 0) {
        Sys->akebono_timer = 110;
        switch (Sys->akebono_type) {
        case 0:
        default:
            Sys->akebono_timer = 0;
            break;
        case 2:
        case 1:
        case 4:
            akebono_set();
            CpSnd_cm_sd_Req(105, 8);
            CpSnd_cm_sd_Req(104, 8);
            break;
        case 3:
            CpSnd_cm_sd_Req(108, 8);
            CpSnd_cm_sd_Req(119, 8);
            sdStrVolumeSetN(0);
            break;
        }
    }
}

/* The round's end's frame: the music faded back in when the wait ends; the frames left. */
int akebono_move(void)
{
    if (Sys->akebono_timer > 0) {
        Sys->akebono_timer--;
        if (!Sys->akebono_timer) {
            sdStreamFadeInN(120);
        }
    }
    Work_move(9);
    GameTransSet(draw_here);
    return Sys->akebono_timer;
}
