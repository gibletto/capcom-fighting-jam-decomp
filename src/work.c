/* The work areas objects run in: free lists, chains of objects in use, and the stacks of objects to draw. */
#include "work.h"
#include "player.h"
#include "stddef.h"
#include "string.h"
#include "sysdemo.h"

static void Pull_work_next(WORK *m_work, WORK *work, unsigned char chain_no);
static void Pull_work_prev(WORK *m_work, WORK *work, unsigned char chain_no);
static void Pull_work_end(WORK *m_work, WORK *work, unsigned char chain_no);
static void Pull_work_top(WORK *m_work, WORK *work, unsigned char chain_no);
static void Pull_hitck_next(HITW *m_work, HITW *work, unsigned char chain_no);
static void Pull_hitck_prev(HITW *m_work, HITW *work, unsigned char chain_no);
static void Pull_hitck_end(HITW *m_work, HITW *work, unsigned char chain_no);
static void Pull_hitck_top(HITW *m_work, HITW *work, unsigned char chain_no);

/* Empties chains 0 to 9 and the hit chain, and resets both fighters and the draw stacks. */
void Work_init_all(void)
{
    Work_chain_init(0);
    Work_chain_init(1);
    Work_chain_init(2);
    Work_chain_init(3);
    Work_chain_init(4);
    Work_chain_init(5);
    Work_chain_init(6);
    Work_chain_init(7);
    Work_chain_init(8);
    Work_chain_init(9);
    Hitck_init();

    Player_work_init(0);
    Player_work_init(1);

    WorkStackClear();
}

/* Sets up every work and hit work, both fighters and the draw stacks. */
void Work_init_all_all(void)
{
    Work_init();
    Hitck_init();

    Player_work_init(0);
    Player_work_init(1);

    WorkStackClear();
}

/* what a fighter's work takes from its settings once cleared */
static inline void player_work_set(PLW *pl)
{
    pl->pl_type = pl->pl_type_buff;
    pl->pl_color = pl->pl_color_buff;
    pl->chain_no = 0xFF; /* in no chain */
    pl->table_bin = &pl_table_bin[pl->pl_id];
    pl->obj_color = pl->pl_id ? 8 : 0;
    pl->vs_player = &player_work[1 - pl->pl_id];
}

/* Clears fighter id's whole work. */
void Player_work_init_sys(int id)
{
    PLW *pl = &player_work[id];

    memset(pl, 0, sizeof(PLW));
    pl->pl_id = id;
    player_work_set(pl);
}

/* Inlined in Work_init_all and Work_init_all_all. */
#pragma auto_inline on
/* Clears fighter id's work up to pl_r_no_0, keeping what it was set up with. */
void Player_work_init(int id)
{
    PLW *pl = &player_work[id];

    memset(pl, 0, offsetof(PLW, pl_r_no_0));
    player_work_set(pl);
}
#pragma auto_inline reset

/* Clears every work and links them all into the free list. */
void Work_init(void)
{
    int i;

    Work_free_top = &Global_work[0];
    Work_free_end = &Global_work[WORK_MAX - 1];
    for (i = 0; i < WORK_MAX; i++) {
        memset(&Global_work[i], 0, sizeof(WORK));
        if (i + 1 != WORK_MAX) {
            Global_work[i].work_prev = &Global_work[i + 1];
        }
    }
    for (i = 0; i < WORK_CHAIN_MAX; i++) {
        Work_chain_end[i] = Work_chain_top[i] = 0;
        Work_chain_ctr[i] = 0;
    }
    Work_free_ctr = WORK_MAX;
}

/* Inlined in Work_init_all. */
#pragma auto_inline on
/* Frees every work in a chain. */
void Work_chain_init(unsigned char chain_no)
{
    WORK *work = Work_chain_top[chain_no];

    while (work) {
        Push_work(work);
        work = work->work_next;
    }
    Work_chain_top[chain_no] = 0;
    Work_chain_end[chain_no] = 0;
    Work_chain_ctr[chain_no] = 0;
}
#pragma auto_inline reset

/* Runs each work in a chain. */
void Work_move(unsigned char chain_no)
{
    WORK *work;

    for (work = Work_chain_top[chain_no]; work; work = work->work_next) {
        work->jmp_addr(work);
    }
}

/* Takes a work from the free list, cleared, and puts it in a chain: flag 0 at the top, 1 at the end, 2 after m_work
   and 3 before it. */
WORK *Pull_work(WORK *m_work, unsigned char chain_no, unsigned char flag)
{
    static void (*Pull_work_jmp[4])(WORK *, WORK *, unsigned char) = {
        Pull_work_top,
        Pull_work_end,
        Pull_work_next,
        Pull_work_prev,
    };
    WORK *work;

    if (Work_free_ctr == 0) {
        return 0;
    }
    work = Work_free_top;
    Work_free_top = work->work_prev;
    if (--Work_free_ctr == 0) {
        Work_free_end = 0;
    }
    Work_chain_ctr[chain_no]++;
    memset(work, 0, sizeof(WORK));
    work->chain_no = chain_no;
    Pull_work_jmp[flag](m_work, work, chain_no);
    return work;
}

static void Pull_work_top(WORK *m_work, WORK *work, unsigned char chain_no)
{
    if (Work_chain_top[chain_no] == 0 && Work_chain_end[chain_no] == 0) {
        Work_chain_end[chain_no] = work;
        Work_chain_top[chain_no] = work;
    } else {
        work->work_prev = 0;
        work->work_next = Work_chain_top[chain_no];
        Work_chain_top[chain_no]->work_prev = work;
        Work_chain_top[chain_no] = work;
    }
}

static void Pull_work_end(WORK *m_work, WORK *work, unsigned char chain_no)
{
    if (Work_chain_top[chain_no] == 0 && Work_chain_end[chain_no] == 0) {
        Work_chain_end[chain_no] = work;
        Work_chain_top[chain_no] = work;
    } else {
        work->work_next = 0;
        work->work_prev = Work_chain_end[chain_no];
        Work_chain_end[chain_no]->work_next = work;
        Work_chain_end[chain_no] = work;
    }
}

static void Pull_work_prev(WORK *m_work, WORK *work, unsigned char chain_no)
{
    if (m_work->work_prev == 0) {
        work->work_prev = 0;
        work->work_next = m_work;
        m_work->work_prev = work;
        Work_chain_top[chain_no] = work;
    } else {
        work->work_prev = m_work->work_prev;
        work->work_next = m_work;
        m_work->work_prev->work_next = work;
        m_work->work_prev = work;
    }
}

static void Pull_work_next(WORK *m_work, WORK *work, unsigned char chain_no)
{
    if (m_work->work_next == 0) {
        work->work_next = 0;
        work->work_prev = m_work;
        m_work->work_next = work;
        Work_chain_end[chain_no] = work;
    } else {
        work->work_prev = m_work;
        work->work_next = m_work->work_next;
        m_work->work_next->work_prev = work;
        m_work->work_next = work;
    }
}

/* Takes a work out of its chain and puts it at the end of the free list. */
void Push_work(WORK *work)
{
    WORK *work1 = work->work_prev;

    if (work1 == 0) {
        work1 = work->work_next;
        Work_chain_top[work->chain_no] = work1;
        if (work1 == 0) {
            Work_chain_end[work->chain_no] = 0;
        } else {
            work1->work_prev = 0;
        }
    } else if (work->work_next == 0) {
        Work_chain_end[work->chain_no] = work1;
        work1->work_next = 0;
    } else {
        work1->work_next = work->work_next;
        work->work_next->work_prev = work->work_prev;
    }
    Work_chain_ctr[work->chain_no]--;
    if (Work_free_end) {
        Work_free_end->work_prev = work;
    } else {
        Work_free_top = work;
    }
    work->work_prev = 0;
    Work_free_end = work;
    Work_free_ctr++;
}

/* Clears every hit work and links them all into the free list. */
void Hitck_init(void)
{
    int i;

    Hitck_free_top = &Hitck_work[0];
    Hitck_free_end = &Hitck_work[HITCK_MAX - 1];
    for (i = 0; i < HITCK_MAX; i++) {
        memset(&Hitck_work[i], 0, sizeof(HITW));
        if (i + 1 != HITCK_MAX) {
            Hitck_work[i].work_prev = &Hitck_work[i + 1];
        }
    }
    for (i = 0; i < HITCK_CHAIN_MAX; i++) {
        Hitck_chain_top[i] = 0;
        Hitck_chain_end[i] = 0;
        Hitck_chain_ctr[i] = 0;
    }
    Hitck_free_ctr = HITCK_MAX;
}

/* Runs each hit work in a chain. */
void Hitck_move(unsigned char chain_no)
{
    HITW *work = Hitck_chain_top[HITCK_CHAIN(chain_no)];

    while (work) {
        work->jmp_addr(work);
        work = work->work_next;
    }
}

/* As Pull_work, for a hit work. */
HITW *Pull_hitck(HITW *m_work, unsigned char chain_no, unsigned char flag)
{
    static void (*Pull_hitck_jmp[4])(HITW *, HITW *, unsigned char) = {
        Pull_hitck_top,
        Pull_hitck_end,
        Pull_hitck_next,
        Pull_hitck_prev,
    };
    HITW *work;

    if (Hitck_free_ctr == 0) {
        return 0;
    }
    work = Hitck_free_top;
    Hitck_free_top = work->work_prev;
    if (--Hitck_free_ctr == 0) {
        Hitck_free_end = 0;
    }
    Hitck_chain_ctr[HITCK_CHAIN(chain_no)]++;
    memset(work, 0, sizeof(HITW));
    work->chain_no = chain_no;
    Pull_hitck_jmp[flag](m_work, work, HITCK_CHAIN(chain_no));
    return work;
}

static void Pull_hitck_top(HITW *m_work, HITW *work, unsigned char chain_no)
{
    if (Hitck_chain_top[chain_no] == 0 && Hitck_chain_end[chain_no] == 0) {
        Hitck_chain_end[chain_no] = work;
        Hitck_chain_top[chain_no] = work;
    } else {
        work->work_prev = 0;
        work->work_next = Hitck_chain_top[chain_no];
        Hitck_chain_top[chain_no]->work_prev = work;
        Hitck_chain_top[chain_no] = work;
    }
}

static void Pull_hitck_end(HITW *m_work, HITW *work, unsigned char chain_no)
{
    if (Hitck_chain_top[chain_no] == 0 && Hitck_chain_end[chain_no] == 0) {
        Hitck_chain_end[chain_no] = work;
        Hitck_chain_top[chain_no] = work;
    } else {
        work->work_next = 0;
        work->work_prev = Hitck_chain_end[chain_no];
        Hitck_chain_end[chain_no]->work_next = work;
        Hitck_chain_end[chain_no] = work;
    }
}

static void Pull_hitck_prev(HITW *m_work, HITW *work, unsigned char chain_no)
{
    if (m_work->work_prev == 0) {
        work->work_prev = 0;
        work->work_next = m_work;
        m_work->work_prev = work;
        Hitck_chain_top[chain_no] = work;
    } else {
        work->work_prev = m_work->work_prev;
        work->work_next = m_work;
        m_work->work_prev->work_next = work;
        m_work->work_prev = work;
    }
}

static void Pull_hitck_next(HITW *m_work, HITW *work, unsigned char chain_no)
{
    if (m_work->work_next == 0) {
        work->work_next = 0;
        work->work_prev = m_work;
        m_work->work_next = work;
        Hitck_chain_end[chain_no] = work;
    } else {
        work->work_prev = m_work;
        work->work_next = m_work->work_next;
        m_work->work_next->work_prev = work;
        m_work->work_next = work;
    }
}

/* As Push_work, for a hit work. */
void Push_hitck(HITW *work)
{
    HITW *work1 = work->work_prev;

    if (work1 == 0) {
        work1 = work->work_next;
        Hitck_chain_top[HITCK_CHAIN(work->chain_no)] = work1;
        if (work1 == 0) {
            Hitck_chain_end[HITCK_CHAIN(work->chain_no)] = 0;
        } else {
            work1->work_prev = 0;
        }
    } else if (work->work_next == 0) {
        Hitck_chain_end[HITCK_CHAIN(work->chain_no)] = work1;
        work1->work_next = 0;
    } else {
        work1->work_next = work->work_next;
        work->work_next->work_prev = work->work_prev;
    }
    Hitck_chain_ctr[HITCK_CHAIN(work->chain_no)]--;
    if (Hitck_free_end) {
        Hitck_free_end->work_prev = work;
    } else {
        Hitck_free_top = work;
    }
    work->work_prev = 0;
    Hitck_free_end = work;
    Hitck_free_ctr++;
}

/* Inlined in Work_init_all and Work_init_all_all. */
#pragma auto_inline on
/* Empties the draw stacks. */
void WorkStackClear(void)
{
    Trans_stk_ctr[0] = 0;
    Trans_stk_ctr[1] = 0;
    Trans_stk_ctr[2] = 0;
    Trans_stk_ctr[3] = 0;
    Trans_stk_ctr[4] = 0;
    Trans_stk_ctr[5] = 0;
    Trans_stk_ctr[6] = 0;
    Trans_stk_ctr[7] = 0;
}
#pragma auto_inline reset

/* Sorts each draw stack by prio_level, highest first. */
void WorkStackSort(void)
{
    int lp0;
    int lp1;
    int lp2;
    WORK *w1;
    WORK *w2;

    for (lp0 = 0; lp0 < TRANS_PRIO_MAX; lp0++) {
        if (Trans_stk_ctr[lp0] < 2) {
            continue;
        }
        for (lp1 = 0; lp1 < Trans_stk_ctr[lp0] - 1; lp1++) {
            for (lp2 = lp1 + 1; lp2 < Trans_stk_ctr[lp0]; lp2++) {
                w1 = Trans_stk_ptr[lp0][lp1];
                w2 = Trans_stk_ptr[lp0][lp2];
                if (w1->prio_level < w2->prio_level) {
                    Trans_stk_ptr[lp0][lp1] = w2;
                    Trans_stk_ptr[lp0][lp2] = w1;
                }
            }
        }
    }
}

/* puts a work on its obj_prio's draw stack, if there's room */
static inline void trans_stk_push(WORK *work)
{
    if (Trans_stk_ctr[work->obj_prio] < TRANS_STK_MAX) {
        Trans_stk_ptr[work->obj_prio][Trans_stk_ctr[work->obj_prio]++] = work;
    }
}

/* Puts each fighter on screen on its draw stack. */
void Player_trans(void)
{
    int ctr;

    for (ctr = 0; ctr < 2; ctr++) {
        if (player_work[ctr].in_screen) {
            trans_stk_push((WORK *)&player_work[ctr]);
        }
    }
}

/* Puts each work on screen in a chain on its draw stack. */
void Work_trans(unsigned char chain_no)
{
    WORK *work = Work_chain_top[chain_no];

    while (work) {
        if (work->in_screen) {
            trans_stk_push(work);
        }
        work = work->work_next;
    }
}

/* As Work_trans, for a hit chain. */
void Hitck_trans(unsigned char chain_no)
{
    HITW *work = Hitck_chain_top[HITCK_CHAIN(chain_no)];

    while (work) {
        if (work->in_screen) {
            trans_stk_push((WORK *)work);
        }
        work = work->work_next;
    }
}
