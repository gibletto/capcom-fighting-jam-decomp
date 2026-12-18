/* Afterimages: two copies that trail a fighter through some moves, replaying its recorded positions a few frames
   late, until the move ends. */
#include "player.h"
#include "set05.h"
#include "string.h"
#include "work.h"

/* each type's delay: the nearer copy trails the fighter by fm frames and the farther by twice that; trs holds the
   farther copy's alpha, then the nearer's */
typedef struct {
    int fm;
    float trs[2];
} ZANZO_DATA;

static void ef_get_pl_data(WORK *wp);
static void ef_zanzo_ers(WORK *wp);
static void ef_zanzo_die(WORK *wp);
static void ef_zanzo_mov(WORK *wp);
static void ef_zanzo_mov0B(WORK *wp);
static void ef_zanzo_mov0A(WORK *wp);
static void ef_zanzo_mov09(WORK *wp);
static void ef_zanzo_mov08(WORK *wp);
static void ef_zanzo_mov07(WORK *wp);
static void ef_zanzo_mov06(WORK *wp);
static void ef_zanzo_mov05(WORK *wp);
static void ef_zanzo_mov04(WORK *wp);
static void ef_zanzo_mov03(WORK *wp);
static void ef_zanzo_mov02(WORK *wp);
static void ef_zanzo_mov01(WORK *wp);
static void ef_zanzo_mov00(WORK *wp);
static void ef_zanzo_int(WORK *wp);
static void ef_zanzo_int08(WORK *wp);
static void ef_zanzo_int06(WORK *wp);
static void ef_zanzo_int05(WORK *wp);
static void ef_zanzo_int01(WORK *wp);
static void ef_zanzo_int00(WORK *wp);
static void ef_zanzo_move0B(WORK *wp);
static void ef_zanzo_move0A(WORK *wp);
static void ef_zanzo_move09(WORK *wp);
static void ef_zanzo_move08(WORK *wp);
static void ef_zanzo_move07(WORK *wp);
static void ef_zanzo_move06(WORK *wp);
static void ef_zanzo_move05(WORK *wp);
static void ef_zanzo_move04(WORK *wp);
static void ef_zanzo_move03(WORK *wp);
static void ef_zanzo_move02(WORK *wp);
static void ef_zanzo_move01(WORK *wp);
static void ef_zanzo_move00(WORK *wp);

static const ZANZO_DATA dt_tbl[12] = {
    { 12, { 0.5f, 0.7f } }, { 6, { 0.5f, 0.7f } }, { 6, { 0.5f, 0.7f } }, { 12, { 0.5f, 0.7f } },
    { 6, { 0.5f, 0.7f } },  { 12, { 0.5f, 0.7f } }, { 6, { 0.5f, 0.7f } }, { 3, { 0.5f, 0.7f } },
    { 6, { 0.5f, 0.7f } },  { 6, { 0.5f, 0.7f } },  { 6, { 0.5f, 0.7f } }, { 6, { 0.5f, 0.7f } },
};

/* the tints of types 0 and 8 (the third is unused), as 0xAARRGGBB */
static const unsigned int level_col_tbl[3] = { 0xFF999999, 0xFF6060FF, 0xFFFF2020 };

/* Starts a fighter's two afterimages of this type. */
void ef_zanzo_set(PLW *pl_w, int type)
{
    static void (*add_tbl[12])(WORK *) = {
        ef_zanzo_move00, ef_zanzo_move01, ef_zanzo_move02, ef_zanzo_move03, ef_zanzo_move04, ef_zanzo_move05,
        ef_zanzo_move06, ef_zanzo_move07, ef_zanzo_move08, ef_zanzo_move09, ef_zanzo_move0A, ef_zanzo_move0B,
    };
    WORK *wp;
    int i;

    if (pl_w->oricom_flag) {
        return;
    }
    if (pl_w->sp_chain_flag == 1) {
        return;
    }
    for (i = 0; i < 2; i++) {
        if ((wp = Pull_work(0, 0, 0)) == 0) {
            return;
        }
        wp->jmp_addr = add_tbl[type];
        wp->master_add = (WORK *)pl_w;
        wp->pl_type = pl_w->pl_type;
        wp->pl_no = pl_w->pl_id;
        wp->square_flag = pl_w->square_flag;
        wp->in_screen = 0;
        wp->draw_type = 0;
        wp->id = i;
        wp->type = type;
        wp->utimer = pl_w->atck_level;
        switch (GAUGE(pl_w->gauge_type)) {
        case GAUGE(0):
        case GAUGE(1):
        case GAUGE(2):
        case GAUGE(3):
        case GAUGE(4):
        case GAUGE(5):
            wp->type0 = 0;
            break;
        case GAUGE(-1):
            wp->type0 = 1;
            break;
        }
        wp->src_mode = 4;
        wp->dst_mode = 5;
        wp->obj_prio = pl_w->obj_prio;
        wp->prio_level = 1;
    }
}

static void ef_zanzo_move00(WORK *wp)
{
    static void (*ef_zanzo_jmp_tbl[4])(WORK *) = { ef_zanzo_int00, ef_zanzo_mov00, ef_zanzo_die, ef_zanzo_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_work(wp);
        return;
    }
    ef_zanzo_jmp_tbl[wp->routine_0](wp);
}

static void ef_zanzo_move01(WORK *wp)
{
    static void (*ef_zanzo_jmp_tbl[4])(WORK *) = { ef_zanzo_int01, ef_zanzo_mov01, ef_zanzo_die, ef_zanzo_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_work(wp);
        return;
    }
    ef_zanzo_jmp_tbl[wp->routine_0](wp);
}

static void ef_zanzo_move02(WORK *wp)
{
    static void (*ef_zanzo_jmp_tbl[4])(WORK *) = { ef_zanzo_int01, ef_zanzo_mov02, ef_zanzo_die, ef_zanzo_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_work(wp);
        return;
    }
    ef_zanzo_jmp_tbl[wp->routine_0](wp);
}

static void ef_zanzo_move03(WORK *wp)
{
    static void (*ef_zanzo_jmp_tbl[4])(WORK *) = { ef_zanzo_int01, ef_zanzo_mov03, ef_zanzo_die, ef_zanzo_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_work(wp);
        return;
    }
    ef_zanzo_jmp_tbl[wp->routine_0](wp);
}

static void ef_zanzo_move04(WORK *wp)
{
    static void (*ef_zanzo_jmp_tbl[4])(WORK *) = { ef_zanzo_int01, ef_zanzo_mov04, ef_zanzo_die, ef_zanzo_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_work(wp);
        return;
    }
    ef_zanzo_jmp_tbl[wp->routine_0](wp);
}

static void ef_zanzo_move05(WORK *wp)
{
    static void (*ef_zanzo_jmp_tbl[4])(WORK *) = { ef_zanzo_int05, ef_zanzo_mov05, ef_zanzo_die, ef_zanzo_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_work(wp);
        return;
    }
    ef_zanzo_jmp_tbl[wp->routine_0](wp);
}

static void ef_zanzo_move06(WORK *wp)
{
    static void (*ef_zanzo_jmp_tbl[4])(WORK *) = { ef_zanzo_int06, ef_zanzo_mov06, ef_zanzo_die, ef_zanzo_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_work(wp);
        return;
    }
    ef_zanzo_jmp_tbl[wp->routine_0](wp);
}

static void ef_zanzo_move07(WORK *wp)
{
    static void (*ef_zanzo_jmp_tbl[4])(WORK *) = { ef_zanzo_int01, ef_zanzo_mov07, ef_zanzo_die, ef_zanzo_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_work(wp);
        return;
    }
    ef_zanzo_jmp_tbl[wp->routine_0](wp);
}

static void ef_zanzo_move08(WORK *wp)
{
    static void (*ef_zanzo_jmp_tbl[4])(WORK *) = { ef_zanzo_int08, ef_zanzo_mov08, ef_zanzo_die, ef_zanzo_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_work(wp);
        return;
    }
    ef_zanzo_jmp_tbl[wp->routine_0](wp);
}

static void ef_zanzo_move09(WORK *wp)
{
    static void (*ef_zanzo_jmp_tbl[4])(WORK *) = { ef_zanzo_int01, ef_zanzo_mov09, ef_zanzo_die, ef_zanzo_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_work(wp);
        return;
    }
    ef_zanzo_jmp_tbl[wp->routine_0](wp);
}

static void ef_zanzo_move0A(WORK *wp)
{
    static void (*ef_zanzo_jmp_tbl[4])(WORK *) = { ef_zanzo_int01, ef_zanzo_mov0A, ef_zanzo_die, ef_zanzo_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_work(wp);
        return;
    }
    ef_zanzo_jmp_tbl[wp->routine_0](wp);
}

static void ef_zanzo_move0B(WORK *wp)
{
    static void (*ef_zanzo_jmp_tbl[4])(WORK *) = { ef_zanzo_int01, ef_zanzo_mov0B, ef_zanzo_die, ef_zanzo_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_work(wp);
        return;
    }
    ef_zanzo_jmp_tbl[wp->routine_0](wp);
}

static void ef_zanzo_int00(WORK *wp)
{
    ef_zanzo_int(wp);
    wp->draw_type |= 0x400;
    wp->argb.r = ((level_col_tbl[0] >> 16) & 0xFF) / 255.0f;
    wp->argb.g = ((level_col_tbl[0] >> 8) & 0xFF) / 255.0f;
    wp->argb.b = (level_col_tbl[0] & 0xFF) / 255.0f;
}

static void ef_zanzo_int01(WORK *wp)
{
    ef_zanzo_int(wp);
}

static void ef_zanzo_int05(WORK *wp)
{
    ef_zanzo_int(wp);
    wp->draw_type |= 0x400;
    wp->argb.r = 0.0f;
    wp->argb.g = 173.0f / 255.0f;
    wp->argb.b = 1.0f;
}

static void ef_zanzo_int06(WORK *wp)
{
    wp->timer0 = 30;
    ef_zanzo_int(wp);
}

static void ef_zanzo_int08(WORK *wp)
{
    ef_zanzo_int(wp);
    wp->draw_type |= 0x400;
    wp->argb.r = ((level_col_tbl[1] >> 16) & 0xFF) / 255.0f;
    wp->argb.g = ((level_col_tbl[1] >> 8) & 0xFF) / 255.0f;
    wp->argb.b = (level_col_tbl[1] & 0xFF) / 255.0f;
}

/* Clears this player's ring and links it for type's delay: the first copy starts reading at its top, the second
   fm frames later. */
static inline void pl_bak_init(unsigned short pl_id, int type)
{
    int i;
    int fm;
    unsigned int j;

    memset(pl_bak_tbl[pl_id], 0, sizeof(pl_bak_tbl[pl_id]));
    fm = dt_tbl[type].fm;
    for (i = 0; i < fm * 2 - 1; i++) {
        pl_bak_tbl[pl_id][i].next = &pl_bak_tbl[pl_id][i + 1];
    }
    pl_bak_tbl[pl_id][fm * 2 - 1].next = &pl_bak_tbl[pl_id][0];
    for (j = 0; j < 2; j++) {
        pl_bak_ptr[pl_id][j] = &pl_bak_tbl[pl_id][fm * j];
    }
}

static void ef_zanzo_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->routine_1 = 0;
    wp->table_bin = pw->table_bin;
    wp->code_ptr = pw->code_ptr;
    wp->trans.pno = pw->trans.pno;
    wp->disp_pos = pw->disp_pos;
    wp->draw_type = 32;
    wp->argb.a = dt_tbl[wp->type].trs[wp->id];
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->trans.chr_cnt = dt_tbl[wp->type].fm * (2 - wp->id);
    wp->in_screen = 0;
    pl_bak_init(pw->pl_id, wp->type);
}

static void ef_zanzo_mov00(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pw->routine_0 != 1 || pw->routine_1 != 0 || pw->routine_2 != 8) {
        wp->routine_0++;
        wp->in_screen = 0;
    } else {
        ef_zanzo_mov(wp);
    }
}

static void ef_zanzo_mov01(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pw->routine_0 != 1 || pw->routine_1 != 0 || pw->routine_2 != 3 || pw->routine_3 != 1) {
        wp->routine_0++;
        wp->in_screen = 0;
    } else {
        ef_zanzo_mov(wp);
    }
}

static void ef_zanzo_mov02(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pw->routine_0 != 1 || pw->routine_1 != 0 || pw->routine_2 != 10) {
        wp->routine_0++;
        wp->in_screen = 0;
    } else {
        ef_zanzo_mov(wp);
    }
}

static void ef_zanzo_mov03(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pw->routine_0 != 1 || pw->routine_1 != 0 || pw->routine_2 != 7) {
        wp->routine_0++;
        wp->in_screen = 0;
    } else {
        ef_zanzo_mov(wp);
    }
}

static void ef_zanzo_mov04(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pw->damage_r_no != 4 || pw->routine_3 < 3 || pw->routine_3 > 5
        || (pw->routine_0 == 1 && pw->routine_1 == 1 && pw->routine_2 == 2 && pw->routine_3 == 0)) {
        wp->routine_0++;
        wp->in_screen = 0;
    } else {
        ef_zanzo_mov(wp);
    }
}

static void ef_zanzo_mov05(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pw->oricom_flag == 0) {
        wp->routine_0++;
        wp->in_screen = 0;
    } else {
        ef_zanzo_mov(wp);
    }
}

static void ef_zanzo_mov06(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pw->routine_0 != 1 || pw->routine_1 != 0 || pw->routine_2 != 7) {
        wp->routine_0++;
        wp->in_screen = 0;
    } else {
        ef_zanzo_mov(wp);
    }
}

static void ef_zanzo_mov07(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pw->routine_0 != 1 || pw->routine_1 != 0 || pw->routine_2 != 9) {
        wp->routine_0++;
        wp->in_screen = 0;
    } else {
        ef_zanzo_mov(wp);
    }
}

static void ef_zanzo_mov08(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pw->routine_0 != 1 || pw->routine_1 != 0 || pw->routine_2 != 7 || wp->trans.pno == pw->timer1
        || pw->timer1 == 0 || pw->oricom_flag != 0) {
        wp->routine_0++;
        wp->in_screen = 0;
    } else {
        ef_zanzo_mov(wp);
    }
}

static void ef_zanzo_mov09(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pw->routine_0 != 1 || pw->routine_1 != 0 || pw->routine_2 != 9) {
        wp->routine_0++;
        wp->in_screen = 0;
    } else {
        ef_zanzo_mov(wp);
    }
}

static void ef_zanzo_mov0A(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pw->routine_0 != 1 || pw->routine_1 != 0 || pw->routine_2 != 19) {
        wp->routine_0++;
        wp->in_screen = 0;
    } else {
        ef_zanzo_mov(wp);
    }
}

static void ef_zanzo_mov0B(WORK *wp)
{
    if (wp->master_add->pl_type != PL_PYRON) {
        wp->routine_0++;
        wp->in_screen = 0;
    } else {
        ef_zanzo_mov(wp);
    }
}

/* Shows the copy once its delay has run out, at the recorded frame. */
static void ef_zanzo_mov(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (--wp->trans.chr_cnt < 0) {
        wp->in_screen = pw->in_screen;
        wp->trans.chr_cnt = -1;
    }
    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level + 1;
    wp->scale = pw->scale;
    ef_get_pl_data(wp);
}

static void ef_zanzo_die(WORK *wp)
{
    wp->in_screen = 0;
    wp->routine_0++;
}

static void ef_zanzo_ers(WORK *wp)
{
    Push_work(wp);
}

/* The first copy records the fighter's frame; each copy then steps its ring pointer and takes that frame. */
static void ef_get_pl_data(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned short pl_id = pw->pl_id;

    if (wp->id == 0) {
        pl_bak_ptr[pl_id][wp->id]->pos_x = pw->disp_pos.xx.w.h;
        pl_bak_ptr[pl_id][wp->id]->pos_y = pw->disp_pos.yy.w.h;
        pl_bak_ptr[pl_id][wp->id]->pno = pw->trans.pno;
        pl_bak_ptr[pl_id][wp->id]->chr_dir = pw->chr_dir;
        pl_bak_ptr[pl_id][wp->id]->turnang = pw->turnang;
    }
    pl_bak_ptr[pl_id][wp->id] = pl_bak_ptr[pl_id][wp->id]->next;
    wp->disp_pos.xx.w.h = pl_bak_ptr[pl_id][wp->id]->pos_x;
    wp->disp_pos.yy.w.h = pl_bak_ptr[pl_id][wp->id]->pos_y;
    wp->trans.pno = pl_bak_ptr[pl_id][wp->id]->pno;
    wp->chr_dir = pl_bak_ptr[pl_id][wp->id]->chr_dir;
    wp->turnang = pl_bak_ptr[pl_id][wp->id]->turnang;
}
