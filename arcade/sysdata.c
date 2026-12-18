/* The arcade's system data: the switches, the coin slots and credits, the settings, and the system data saved to
   the board's backup memory. */
#include "boot.h"
#include "n246jvio.h"
#include "string.h"
#include "sysdata.h"
#include "testmenu.h"

static const char sys_maker[] = "CAPCOM CO.,LTD";
static const char sys_title[] = "CAPCOM FIGHTING JAM";
static const char sys_version[] = "Ver.0.02A";

SYS_DATA sys_data;
int io_board_num;
unsigned char coin_board[2];
unsigned char coin_slot[2];
unsigned short pl_sw[2];
unsigned char test_sw;
unsigned char sys_sw;
unsigned char sys_sw_old;
unsigned char sys_sw_trg;
COIN_WORK coin_work[2];
int sys_save_flag;
void (*sys_save_func)(void);

/* the coin settings' defaults: free play, a chute each, a credit's price, a continue's, the counter, the mech */
static int coin_set_def[8] = { 0, 0, 1, 1, 0, 1, 0, 0 };

static int paid_credit_use(int pl, int num, int price);
static int paid_credit_num(int pl, int price);
static int credit_pay(int pl, int num, int price);
static int credit_count(int pl, int price);
static void monitor_default_set(int type);
static int sys_data_init(void);

int test_sw_ck(void)
{
    if (sys_sw_trg & SYS_SW_DIP1) {
        return 1;
    } else if (test_sw) {
        return 1;
    }
    return 0;
}

int boot_wait_ck(void)
{
    return (sys_sw & SYS_SW_DIP3) != 0;
}

void coin_clear(void)
{
    int i;
    int j;

    for (i = 0; i < 2; i++) {
        paid_credit_use(i, credit_stock(i), 1);
    }
    for (i = 0; i < 2; i++) {
        paid_credit_use(i, sys_coin_num(i), 1);
    }
    for (j = 0; j < 2; j++) {
        memset(&coin_work[j], 0, sizeof(COIN_WORK));
    }
}

/* Takes num credits, at price coins each, from side pl's credits and then its coins (from either side's coins when
   the sides share a chute), stepping the I/O boards' counts down to match: 0 when there aren't enough. */
static int paid_credit_use(int pl, int num, int price)
{
    int i;
    int board;
    int slot;
    int n;
    COIN_WORK *cw;
    COIN_WORK *cwp;
    unsigned char *boardp;
    unsigned char *slotp;

    if (paid_credit_num(pl, price) < num) {
        return 0;
    }
    if (io_board_num >= 2 && coin_chute_each() == 1) {
        cw = &coin_work[pl];
        board = coin_board[pl];
        slot = coin_slot[pl];
    } else {
        cw = &coin_work[0];
        board = coin_board[0];
        slot = coin_slot[0];
    }
    n = cw->credit;
    if (n != 0) {
        n = (n >= num) ? num : n;
        cw->credit -= n;
        num -= n;
        if (n246JvioCreditDec(board, slot, n)) {
            cw->credit_dec = n;
        }
    }
    if (num == 0) {
        return 1;
    }
    num *= price;
    if (coin_chute_each() == 0) {
        for (i = 0, cwp = coin_work, boardp = coin_board, slotp = coin_slot; i < 2; i++, cwp++, boardp++, slotp++) {
            board = *boardp;
            slot = *slotp;
            n = cwp->coin;
            n = (n >= num) ? num : n;
            cwp->coin -= n;
            num -= n;
            if (n246JvioCoinDec(board, slot, n)) {
                cwp->coin_dec = n;
            }
            if (num == 0) {
                return 1;
            }
        }
    } else {
        cw = &coin_work[pl];
        n = cw->coin;
        board = coin_board[pl];
        slot = coin_slot[pl];
        if (n >= num) {
            n = num;
            num = 0;
        } else {
            num -= n;
        }
        if (n246JvioCoinDec(board, slot, n)) {
            cw->coin_dec = n;
        }
        if (num == 0) {
            return 1;
        }
    }
    return 0;
}

static int paid_credit_num(int pl, int price)
{
    int num = 0;
    int coin;
    int i;

    if (io_board_num >= 2 && coin_chute_each() == 1) {
        num += coin_work[pl].credit;
    } else {
        num += coin_work[0].credit;
    }
    if (coin_chute_each() == 0) {
        coin = 0;
        for (i = 0; i < 2; i++) {
            coin += coin_work[i].coin;
        }
    } else {
        coin = coin_work[pl].coin;
    }
    if (coin) {
        num += coin / price;
    }
    return num;
}

void coin_mech_set(void)
{
    int i;

    for (i = 0; i < 2; i++) {
        n246JvioCoinMechSet(coin_board[i], coin_slot[i], sys_set.coin_mech[i]);
    }
}

int free_play_ck(void)
{
    return sys_set.free_play;
}

/* Inlined throughout. */
#pragma auto_inline on
int coin_chute_each(void)
{
    if (n246JvioJammaMode() == 0 && io_board_num >= 2) {
        return 1;
    }
    return sys_set.coin_chute_each;
}

int sys_coin_num(int pl)
{
    int num = 0;
    int i;

    if (coin_chute_each() == 0) {
        for (i = 0; i < 2; i++) {
            num += coin_work[i].coin;
        }
    } else {
        num = coin_work[pl].coin;
    }
    return num;
}
#pragma auto_inline reset

int sys_coin_price(void)
{
    return sys_set.coin_price;
}

/* Inlined in credit_count and the like. */
#pragma auto_inline on
int credit_stock(int pl)
{
    COIN_WORK *cw;

    if (io_board_num >= 2 && coin_chute_each() == 1) {
        cw = &coin_work[pl];
    } else {
        cw = &coin_work[0];
    }
    return cw->credit;
}
#pragma auto_inline reset

int sys_credit_num(int pl)
{
    return credit_count(pl, sys_set.coin_price);
}

static int credit_count(int pl, int price)
{
    int num = 0;
    int coin;
    int i;

    if (sys_set.free_play == 1) {
        return 1;
    }
    if (io_board_num >= 2 && coin_chute_each() == 1) {
        num += coin_work[pl].credit;
    } else {
        num += coin_work[0].credit;
    }
    if (coin_chute_each() == 0) {
        coin = 0;
        for (i = 0; i < 2; i++) {
            coin += coin_work[i].coin;
        }
    } else {
        coin = coin_work[pl].coin;
    }
    if (coin) {
        num += coin / price;
    }
    return num;
}

int cont_credit_num(int pl)
{
    return credit_count(pl, sys_set.cont_price);
}

void credit_use(int pl)
{
    credit_pay(pl, 1, sys_set.coin_price);
}

/* paid_credit_use, but in free play it counts a free game (outside the test menu) and takes nothing. */
static int credit_pay(int pl, int num, int price)
{
    int i;
    int board;
    int slot;
    int n;
    COIN_WORK *cw;
    COIN_WORK *cwp;
    unsigned char *boardp;
    unsigned char *slotp;

    if (sys_set.free_play == 1) {
        if (testmenu_active() == 0) {
            bookkeep.free++;
            bookkeep_total.free++;
        }
        return 1;
    }
    if (credit_count(pl, price) < num) {
        return 0;
    }
    if (io_board_num >= 2 && coin_chute_each() == 1) {
        cw = &coin_work[pl];
        board = coin_board[pl];
        slot = coin_slot[pl];
    } else {
        cw = &coin_work[0];
        board = coin_board[0];
        slot = coin_slot[0];
    }
    n = cw->credit;
    if (n != 0) {
        n = (n >= num) ? num : n;
        cw->credit -= n;
        num -= n;
        if (n246JvioCreditDec(board, slot, n)) {
            cw->credit_dec = n;
        }
    }
    if (num == 0) {
        return 1;
    }
    num *= price;
    if (coin_chute_each() == 0) {
        for (i = 0, cwp = coin_work, boardp = coin_board, slotp = coin_slot; i < 2; i++, cwp++, boardp++, slotp++) {
            board = *boardp;
            slot = *slotp;
            n = cwp->coin;
            n = (n >= num) ? num : n;
            cwp->coin -= n;
            num -= n;
            if (n246JvioCoinDec(board, slot, n)) {
                cwp->coin_dec = n;
            }
            if (num == 0) {
                return 1;
            }
        }
    } else {
        cw = &coin_work[pl];
        n = cw->coin;
        board = coin_board[pl];
        slot = coin_slot[pl];
        if (n >= num) {
            n = num;
            num = 0;
        } else {
            num -= n;
        }
        if (n246JvioCoinDec(board, slot, n)) {
            cw->coin_dec = n;
        }
        if (num == 0) {
            return 1;
        }
    }
    return 0;
}

void cont_credit_use(int pl)
{
    credit_pay(pl, 1, sys_set.cont_price);
}

void sys_save_func_set(void (*func)(void))
{
    sys_save_func = func;
}

void sys_save_req(void)
{
    sys_save_flag = 1;
}

/* 1 when the saved data's maker, title and version are this game's */
static inline int sys_data_ck(void)
{
    if (strcmp(sys_data.maker, sys_maker) != 0) {
        return 0;
    }
    if (strcmp(sys_data.title, sys_title) != 0) {
        return 0;
    }
    if (strcmp(sys_data.version, sys_version) != 0) {
        return 0;
    }
    return 1;
}

/* Sets the defaults (the coin settings from coin_set_def), then reads the saved data: 1 when it is this game's
   and was loaded, 0 when it was reset to the defaults. */
int sys_data_load(void)
{
    int ok;
    int *def;

    if (n246JvioJammaMode() != 0) {
        monitor_default_set(0);
        sys_set_def.monitor[0] = 0;
    } else {
        monitor_default_set(1);
        sys_set_def.monitor[0] = 1;
    }
    sys_set_def.sound_type = 0;
    def = coin_set_def;
    sys_set_def.free_play = *def++;
    sys_set_def.coin_chute_each = *def++;
    sys_set_def.coin_price = *def++;
    sys_set_def.cont_price = *def++;
    sys_set_def.coin_counter = *def++;
    sys_set_def.coin_mech[0] = *def;
    sys_set_def.coin_mech[1] = *def;
    bookkeep_clear();
    bookkeep_total_clear();
    game_set_def.demo_sound = 0;
    game_set_def.continue_off = 0;
    game_set_def.nando = 2;
    game_set_def.damage_level = 1;
    game_set_def.timer_level = 1;
    game_set_def.turbo_mode = 2;
    game_set_def.round_1p = 1;
    game_set_def.round_vs = 1;
    game_set_def.event_off = 1;
    game_set_def.here_disable = 0;
    if (n246JvioJammaMode() != 0) {
        if (sys_sw & SYS_SW_DIP2) {
            monitor_default_set(1);
        } else {
            monitor_default_set(0);
        }
    }
    if (sys_sw & SYS_SW_DIP2) {
        sys_set_def.monitor_sw = 1;
    } else {
        sys_set_def.monitor_sw = 0;
    }
    sys_data_read(0);
    if (sys_data_ck() == 1) {
        sys_set_copy(0);
        if (sys_set_def.monitor[0] != sys_set.monitor[0] || sys_set_def.monitor_sw != sys_set.monitor_sw) {
            sys_set.monitor[0] = sys_set_def.monitor[0];
            sys_set.monitor[1] = sys_set_def.monitor[1];
            sys_set.monitor[2] = sys_set_def.monitor[2];
            sys_set.monitor[3] = sys_set_def.monitor[3];
            sys_set.monitor[4] = sys_set_def.monitor[4];
            sys_set.monitor_sw = sys_set_def.monitor_sw;
        }
        bookkeep_copy(0);
        bookkeep_total_copy(0);
        game_set_copy(0);
        ok = 1;
    } else {
        sys_data_init();
        ok = 0;
    }
    sys_set_apply();
    return ok;
}

/* Inlined in sys_data_load and sys_data_init. */
#pragma auto_inline on
void sys_set_apply(void)
{
    sys_set_update();
    coin_mech_set();
    n246JvioCounterSet(sys_set.coin_counter + 1);
}

void sys_set_update(void)
{
    monitor_set(sys_set.monitor[0], sys_set.monitor[1], sys_set.monitor[2], sys_set.monitor[2], sys_set.monitor[2],
                sys_set.monitor[5], sys_set.monitor[6], sys_set.monitor[7]);
}

void sys_set_default(void)
{
    memcpy(&sys_set, &sys_set_def, sizeof(SYS_SET));
    memcpy(&game_set, &game_set_def, sizeof(GAME_SET));
}

void bookkeep_clear(void)
{
    bookkeep.coin = 0;
    bookkeep.credit = 0;
    bookkeep.free = 0;
}

void bookkeep_total_clear(void)
{
    bookkeep_total.coin = 0;
    bookkeep_total.credit = 0;
    bookkeep_total.free = 0;
}

void sys_set_copy(int save)
{
    SYS_SET *data = &sys_data.sys.set;

    if (save == 0) {
        memcpy(&sys_set, data, sizeof(SYS_SET));
    } else {
        memcpy(data, &sys_set, sizeof(SYS_SET));
    }
}

void bookkeep_copy(int save)
{
    BOOKKEEP *data = &sys_data.book.bk;

    if (save == 0) {
        memcpy(&bookkeep, data, sizeof(BOOKKEEP));
    } else {
        memcpy(data, &bookkeep, sizeof(BOOKKEEP));
    }
}

void bookkeep_total_copy(int save)
{
    BOOKKEEP *data = &sys_data.book_total.bk;

    if (save == 0) {
        memcpy(&bookkeep_total, data, sizeof(BOOKKEEP));
    } else {
        memcpy(data, &bookkeep_total, sizeof(BOOKKEEP));
    }
}

void game_set_copy(int save)
{
    GAME_SET *data = &sys_data.game.set;

    if (save == 0) {
        memcpy(&game_set, data, sizeof(GAME_SET));
    } else {
        memcpy(data, &game_set, sizeof(GAME_SET));
    }
}
#pragma auto_inline reset

/* the monitor settings' defaults, of the two types */
static void monitor_default_set(int type)
{
    if (type == 0) {
        sys_set_def.monitor[1] = 150;
        sys_set_def.monitor[2] = 100;
        sys_set_def.monitor[3] = 100;
        sys_set_def.monitor[4] = 100;
        sys_set_def.monitor[5] = 255;
        sys_set_def.monitor[6] = 255;
        sys_set_def.monitor[7] = 255;
    } else {
        sys_set_def.monitor[1] = 80;
        sys_set_def.monitor[2] = 80;
        sys_set_def.monitor[3] = 80;
        sys_set_def.monitor[4] = 80;
        sys_set_def.monitor[5] = 255;
        sys_set_def.monitor[6] = 255;
        sys_set_def.monitor[7] = 255;
    }
}

/* the system data made afresh from the defaults, and saved */
static int sys_data_init(void)
{
    memset(&sys_data, 0, sizeof(sys_data));
    strcpy(sys_data.maker, sys_maker);
    strcpy(sys_data.title, sys_title);
    strcpy(sys_data.version, sys_version);
    sys_set_default();
    sys_set_copy(1);
    bookkeep_clear();
    bookkeep_copy(1);
    bookkeep_total_clear();
    bookkeep_total_copy(1);
    game_set_copy(1);
    sys_data_write(0);
    return 1;
}
