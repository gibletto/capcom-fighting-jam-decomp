/*
 * menu.c  The in-game menu on tabs: CONTROLS (each player's controls), SETTINGS and DISPLAY (the platform's rows, in
 * groups). A newer release shows at the top on every tab, and its note can open over the rest. Drawn in
 * menu_look.c's look at full size (640 by 448 and up) or half; no allocation, nothing read or written but through
 * the hooks and cfj.cfg's table
 */

#include <stdio.h>
#include <string.h>

#include "front.h"
#include "menu.h"
#include "menu_font.h"
#include "menu_look.h"

enum { ROWS_MOST = 48, LIST_MOST = 64 };

static const MENU_HOOKS *hk;
static uint32_t *dst;
static int dst_w, dst_h;
static int k = 2; /* the look's size: 2 full, 1 half */
static int line_h;

#define CW (6 * k)
#define CH (9 * k)
#define LEFT (16 * k)
#define TOP (8 * k)
#define BOX_LEFT (LEFT - 5 * k)
#define HALF(n) ((n) * k / 2)
enum { VALUE = 14 };

static void draw_text(int col, int line, const char *s, uint32_t color)
{
    int x = LEFT + col * CW;

    for (; *s != 0 && x + CW <= dst_w - LEFT / 2; s++, x += CW) {
        char c[2] = { *s, 0 };

        menu_text(dst, dst_w, dst_h, x, TOP + line * line_h, c, color, k);
    }
}

/* ---- the rows: CONTROLS' are 0 to actions (DEFAULT CONTROLS); the others index hk->rows ---- */

static int open_, page, player, row, capturing;
static int news_on; /* the newer release at the top chosen */
static int box;     /* the update's note over the menu */
static int box_pick;
static int ask;

static const MENU_ROW *R(int a)
{
    return &hk->rows[a];
}

static int shown(int a)
{
    return hk->visible == NULL || hk->visible(R(a)->id);
}

static int row_off(int a)
{
    return page != MENU_PAGE_CONTROLS && hk->off != NULL && hk->off(R(a)->id);
}

/* a row the cursor passes over: one that's off, or only shown */
static int passed(int a)
{
    return row_off(a) || (page != MENU_PAGE_CONTROLS && (R(a)->flags & MENU_SHOWN));
}

/* a page's rows that are shown, in order */
static int page_list(int p, int *list)
{
    int a, n = 0;

    if (p == MENU_PAGE_CONTROLS) {
        for (a = 0; a <= hk->actions && n < LIST_MOST; a++) {
            list[n++] = a;
        }
        return n;
    }
    for (a = 0; a < hk->rows_n && n < LIST_MOST; a++) {
        if (R(a)->page == p && shown(a)) {
            list[n++] = a;
        }
    }
    return n;
}

/* the line a row is on: CONTROLS' controls, then DEFAULT CONTROLS; the others in groups, each after a gap and its
   name. -1: past a page's last, the line after it */
/* the row that names a row's group (the group goes on with the first row shown) */
static int group_head(int a)
{
    for (; a > 0 && R(a)->group == NULL; a--) {
    }
    return a;
}

static const char *group_name(int a)
{
    return R(group_head(a))->group != NULL ? R(group_head(a))->group : "";
}

/* the i'th row shown begins its group */
static int begins(const int *list, int i)
{
    return i == 0 || group_head(list[i]) != group_head(list[i - 1]);
}

static int row_line_on(int p, int a)
{
    int list[LIST_MOST], n = page_list(p, list), i, line = 1;

    if (p == MENU_PAGE_CONTROLS) {
        return a < hk->actions ? 4 + a : 5 + hk->actions;
    }
    for (i = 0; i < n; i++) {
        if (begins(list, i)) {
            line += group_name(list[i])[0] != 0 ? 2 : 1;
        }
        if (list[i] == a) {
            return line;
        }
        line++;
    }
    return line;
}

static int row_line(int a)
{
    return row_line_on(page, a);
}

/* a page with a tab: CONTROLS, and those with rows shown */
static int page_used(int p)
{
    int list[LIST_MOST];

    return p == MENU_PAGE_CONTROLS || page_list(p, list) > 0;
}

/* ---- the settings ---- */

static const char *started[ROWS_MOST]; /* the MENU_NEXT_START keys' words as they started */

void menu_init(const MENU_HOOKS *hooks)
{
    int a;

    hk = hooks;
    for (a = 0; a < hk->rows_n && a < ROWS_MOST; a++) {
        if ((R(a)->flags & MENU_NEXT_START) && R(a)->key != NULL) {
            started[a] = config_word(R(a)->key, R(a)->words, R(a)->words_n);
        }
    }
}

static int row_new(int a)
{
    if (!(R(a)->flags & MENU_NEXT_START)) {
        return 0;
    }
    if (R(a)->key != NULL) {
        return a < ROWS_MOST && config_word(R(a)->key, R(a)->words, R(a)->words_n) != started[a];
    }
    return hk->is_new != NULL && hk->is_new(R(a)->id);
}

static int has_value(int a)
{
    return !(R(a)->flags & (MENU_DO | MENU_SHOWN));
}

int menu_changes_waiting(void)
{
    int a;

    for (a = 0; a < hk->rows_n; a++) {
        if (shown(a) && row_new(a)) {
            return 1;
        }
    }
    return 0;
}

/* a row's value, in capitals and cut to the frame's width; a MENU_DO row's note, or "" */
static const char *setting(int a, char *buf, size_t size)
{
    const char *v = hk->value != NULL ? hk->value(R(a)->id, buf, size) : NULL;
    int fit = (dst_w - LEFT - LEFT / 2) / CW - VALUE - 4;
    size_t i;

    if (v == NULL) {
        snprintf(buf, size, "%s",
                 R(a)->key != NULL && has_value(a) ? config_word(R(a)->key, R(a)->words, R(a)->words_n) : "");
    } else if (v != buf) {
        snprintf(buf, size, "%s", v);
    }
    for (i = 0; buf[i] != 0; i++) {
        buf[i] = buf[i] >= 'a' && buf[i] <= 'z' ? buf[i] - 'a' + 'A' : buf[i];
    }
    if (has_value(a) && fit >= 3 && (size_t)fit < size && strlen(buf) > (size_t)fit) {
        strcpy(buf + fit - 2, "..");
    }
    return buf;
}

static const char *row_name(int a)
{
    const char *n = hk->name != NULL ? hk->name(R(a)->id) : NULL;

    return n != NULL ? n : R(a)->name;
}

static void turn(int a, int way)
{
    if (R(a)->key != NULL) {
        config_turn(R(a)->key, R(a)->words, R(a)->words_n, way);
    } else if (hk->turn != NULL) {
        hk->turn(R(a)->id, way);
    }
    if (hk->changed != NULL) {
        hk->changed(R(a)->id);
    }
}

int menu_active(void)
{
    return open_;
}

int menu_capturing(void)
{
    return open_ && capturing;
}

/* ---- the drawing: each group in a box of its colour, its name in the box's top line ---- */

static const char *const page_names[MENU_PAGES] = { "CONTROLS", "SETTINGS", "DISPLAY", "NETPLAY" };
static const uint32_t page_accents[MENU_PAGES] = { LOOK_CONTROLS, LOOK_SOUND, LOOK_SCREEN, LOOK_NETPLAY };
static int tab_left[MENU_PAGES], tab_right[MENU_PAGES];
static int news_left = -1, news_right;

static int line_y(int line)
{
    return TOP + line * line_h;
}

static int line_mid(int line)
{
    return TOP + line * line_h + line_h / 2 - 2 * k;
}

static int box_right(void)
{
    return dst_w - 5 * k;
}

static void row_bar(int line, uint32_t accent)
{
    int top = line_y(line) - (line_h - 7 * k) / 2, bottom = top + line_h - 1;

    look_fill(dst, dst_w, dst_h, BOX_LEFT + 2 * k, top, box_right() - 2 * k, bottom, accent & 0xFFFFFFu, 96);
    look_fill(dst, dst_w, dst_h, BOX_LEFT + 2 * k, top, BOX_LEFT + 3 * k, bottom, accent & 0xFFFFFFu, 255);
}

/* a value between its arrows, the chosen row's in LOOK_PICK; the column past it */
static int draw_value(int line, const char *v, int chosen)
{
    int col = VALUE + 3 + (int)strlen(v);

    draw_text(VALUE, line, "<", LOOK_ARROW);
    draw_text(VALUE + 2, line, v, chosen ? LOOK_PICK : LOOK_VALUE);
    draw_text(col, line, ">", LOOK_ARROW);
    return col + 1;
}

static const char *newer(void)
{
    return hk->newer != NULL ? hk->newer() : NULL;
}

static void get_it(void)
{
    if (hk->get != NULL) {
        hk->get();
    }
}

/* this build's version, small and dim at the top right; a newer release's under it, which up from a tab's top row
   (or the pointer) chooses */
static void draw_news(void)
{
    char text[40];
    const char *mine = hk->mine != NULL ? hk->mine() : "";
    int left, top = line_y(1) - k, bottom = line_y(1) + HALF(15);

    menu_text(dst, dst_w, dst_h, dst_w - 6 * k - (int)strlen(mine) * 6, TOP + 2 * k, mine, LOOK_ARROW, 1);
    news_left = -1;
    if (newer() == NULL) {
        news_on = 0;
        return;
    }
    snprintf(text, sizeof text, "%s IS OUT: GET IT", newer());
    left = dst_w - 8 * k - (int)strlen(text) * CW;
    news_left = left - 3 * k;
    news_right = dst_w - 5 * k;
    look_fill(dst, dst_w, dst_h, news_left, top, news_right, bottom, (news_on ? LOOK_VALUE : LOOK_PICK) & 0xFFFFFFu,
              255);
    menu_text(dst, dst_w, dst_h, left, line_y(1), text, LOOK_TINT, k);
}

/* ---- the update's note at the start: GET IT (the releases page), LATER, DON'T REMIND ME ---- */

enum { BUTTONS = 3 };
static int button_left[BUTTONS], button_right[BUTTONS], button_y;

static void draw_box(void)
{
    static const char *const names[BUTTONS] = { "GET IT", "LATER", "DON'T REMIND ME" };
    char text[200];
    int i, x, width = 0, x0 = 30 * k, x1 = dst_w - x0, y0 = dst_h / 2 - 42 * k, y1 = y0 + 86 * k;

    look_fill(dst, dst_w, dst_h, x0, y0, x1, y1, LOOK_TINT & 0xFFFFFFu, 255);
    look_box(dst, dst_w, dst_h, x0, y0, x1, y1, LOOK_UPDATE, "UPDATE");
    snprintf(text, sizeof text, "%s IS OUT. YOU HAVE %s.", newer() != NULL ? newer() : "",
             hk->mine != NULL ? hk->mine() : "");
    menu_text(dst, dst_w, dst_h, x0 + 10 * k, y0 + 13 * k, text, LOOK_VALUE, k);
    menu_text(dst, dst_w, dst_h, x0 + 10 * k, y0 + 28 * k, "GET IT OPENS THE RELEASES PAGE.", LOOK_WORD, k);
    for (i = 0; i < BUTTONS; i++) {
        width += (int)strlen(names[i]) * CW + 6 * k + (i > 0 ? 8 * k : 0);
    }
    button_y = y1 - 20 * k;
    for (i = 0, x = (dst_w - width) / 2; i < BUTTONS; i++) {
        int right = x + (int)strlen(names[i]) * CW + 6 * k;

        look_fill(dst, dst_w, dst_h, x, button_y - 2 * k, right, button_y + HALF(17), LOOK_UPDATE & 0xFFFFFFu,
                  i == box_pick ? 255 : 48);
        menu_text(dst, dst_w, dst_h, x + 3 * k, button_y, names[i], i == box_pick ? LOOK_TINT : LOOK_LABEL, k);
        button_left[i] = x;
        button_right[i] = right;
        x = right + 8 * k;
    }
}

static void box_act(int way, int enter, int back)
{
    if (way != 0) {
        box_pick = (box_pick + way + BUTTONS) % BUTTONS;
    } else if (enter || back) {
        int pick = back ? 1 : box_pick;

        if (pick == 0) {
            get_it();
        } else if (pick == 2 && hk->remind_off != NULL) {
            hk->remind_off();
        }
        box = 0;
        menu_close();
    }
}

/* a group's box, from its first row shown to the line of its last */
static void group_box(int first, int last_line)
{
    if (first >= 0 && last_line >= 0 && group_name(first)[0] != 0) {
        look_box(dst, dst_w, dst_h, BOX_LEFT, line_mid(row_line(first) - 1), box_right(), line_mid(last_line + 1),
                 R(group_head(first))->accent, group_name(first));
    }
}

/* a pair of the hooks' hints on the last two lines */
static void hints(int n, int first)
{
    int i;

    for (i = 0; i < 2; i++) {
        if (hk->hints[first + i] != NULL) {
            look_hint(dst, dst_w, dst_h, LEFT, line_y(n - 1 + i), hk->hints[first + i], k);
        }
    }
}

static void draw_settings(int n)
{
    char one[80];
    int list[LIST_MOST], count = page_list(page, list), i, star = 0, first = -1, last = -1;

    for (i = 0; i < count; i++) {
        int a = list[i], chosen = a == row && !news_on;

        if (begins(list, i)) {
            group_box(first, last);
            first = a;
            last = -1;
        }
        last = row_line(a);
        star |= R(a)->flags & MENU_NEXT_START;
        if (chosen) {
            row_bar(last, group_name(a)[0] != 0 ? R(group_head(a))->accent : LOOK_PICK);
        }
        draw_text(1, last, row_name(a), row_off(a) ? LOOK_OFF : chosen ? LOOK_VALUE : LOOK_LABEL);
        if (!has_value(a)) {
            if (setting(a, one, sizeof one)[0] != 0) {
                draw_text(VALUE, last, one,
                          row_off(a) ? LOOK_OFF : (R(a)->flags & MENU_SHOWN) ? LOOK_VALUE : LOOK_ARROW);
            }
        } else {
            int col = draw_value(last, setting(a, one, sizeof one), chosen);

            if (row_new(a)) {
                draw_text(col + 1, last, "(NEW)", LOOK_PICK);
            }
            if ((R(a)->flags & MENU_METER) && hk->level != NULL) {
                int level = hk->level(R(a)->id);

                look_meter(dst, dst_w, dst_h, LEFT + (col + 1) * CW, line_y(last) + 1, 20, level);
                if (level == 0) {
                    draw_text(col + 22, last, "OFF", LOOK_WORD);
                }
            }
            if (R(a)->note != NULL) {
                draw_text(col + 1, last, R(a)->note, LOOK_WORD);
            }
        }
    }
    group_box(first, last);
    if (star) {
        draw_text(0, n - 2, "* FROM THE NEXT START", LOOK_WORD);
    }
    hints(n, 0);
}

static void draw_controls(int n)
{
    char line[200], one[120];
    const char *pad = hk->pad != NULL ? hk->pad(player) : NULL;
    int a;

    snprintf(line, sizeof line, "PLAYER %d", player + 1);
    if (hk->players > 1) {
        draw_text(0, 2, "<", LOOK_ARROW);
        draw_text(11, 2, ">", LOOK_ARROW);
    }
    draw_text(2, 2, line, LOOK_VALUE);
    draw_text(13, 2, pad != NULL ? pad : "NO CONTROLLER", LOOK_WORD);
    look_box(dst, dst_w, dst_h, BOX_LEFT, line_mid(row_line(0) - 1), box_right(),
             line_mid(row_line(hk->actions - 1) + 1), LOOK_CONTROLS, "KEYS AND BUTTONS");
    for (a = 0; a <= hk->actions; a++) {
        int l = row_line(a), chosen = a == row && !news_on;

        if (chosen) {
            row_bar(l, a < hk->actions ? LOOK_CONTROLS : LOOK_PICK);
        }
        if (a == hk->actions) {
            draw_text(0, l, "DEFAULT CONTROLS", chosen ? LOOK_PICK : LOOK_LABEL);
            continue;
        }
        draw_text(1, l, hk->label(a), chosen ? LOOK_VALUE : LOOK_LABEL);
        if (capturing && a == row) {
            draw_text(VALUE, l, hk->capture_text != NULL ? hk->capture_text() : "PRESS A BUTTON", LOOK_PICK);
            continue;
        }
        hk->bound(player, a, one, sizeof one);
        draw_text(VALUE, l, one[0] != 0 ? one : "-", chosen ? LOOK_PICK : LOOK_VALUE);
    }
    hints(n, capturing ? 4 : 2);
}

void menu_draw(uint32_t *frame, int w, int h)
{
    int p, x, n = row_line_on(MENU_PAGE_CONTROLS, hk->actions), room;

    dst = frame;
    dst_w = w;
    dst_h = h;
    k = w >= 640 && h >= 448 ? 2 : 1;
    look_scale(k);
    /* the last line, the hints' second, after the footnote: the same on every tab */
    for (p = MENU_PAGE_SETTINGS; p < MENU_PAGES; p++) {
        n = row_line_on(p, -1) > n ? row_line_on(p, -1) : n;
    }
    n += 3;
    room = (h - TOP - 7 * k) / n;
    line_h = room < CH ? room : CH;
    look_back(frame, w, h);
    if (box) {
        draw_box();
        return;
    }
    for (p = 0, x = LEFT; p < MENU_PAGES; p++) {
        if (!page_used(p)) {
            tab_left[p] = tab_right[p] = -1;
            continue;
        }
        tab_left[p] = x - 3 * k;
        tab_right[p] = look_tab(frame, w, h, x, TOP, page_names[p], page_accents[p], p == page);
        x = tab_right[p] + 9 * k;
    }
    draw_news();
    if (page == MENU_PAGE_CONTROLS) {
        draw_controls(n);
    } else {
        draw_settings(n);
    }
}

/* ---- the working ---- */

static void first_row(void)
{
    int list[LIST_MOST], n = page_list(page, list), i;

    row = n > 0 ? list[0] : 0;
    for (i = 0; i < n; i++) {
        if (!passed(list[i])) {
            row = list[i];
            break;
        }
    }
}

void menu_open(int pl)
{
    open_ = 1;
    page = MENU_PAGE_CONTROLS;
    player = pl >= 0 && pl < hk->players ? pl : 0;
    row = capturing = news_on = 0;
}

void menu_open_update(void)
{
    menu_open(0);
    box = 1;
    box_pick = 0;
}

void menu_close(void)
{
    open_ = 0;
    capturing = 0;
    if (hk->closed != NULL) {
        hk->closed();
    }
}

void menu_captured(void)
{
    if (row + 1 < hk->actions) {
        row++;
    } else {
        capturing = 0;
    }
}

void menu_capture_end(void)
{
    capturing = 0;
}

static void turn_page(int way)
{
    int tries;

    for (tries = 0; tries < MENU_PAGES; tries++) {
        page = (page + way + MENU_PAGES) % MENU_PAGES;
        if (page_used(page)) {
            break;
        }
        way = way < 0 ? -1 : 1;
    }
    news_on = 0;
    if (page == MENU_PAGE_CONTROLS) {
        row = 0;
    } else {
        first_row();
    }
}

/* up or down a row on this page, round, past the rows that are off */
static void move(int way)
{
    int list[LIST_MOST], n = page_list(page, list), i = 0, was, tries;

    if (n == 0) {
        return;
    }
    for (; i < n && list[i] != row; i++) {
    }
    i = i < n ? i : 0;
    was = i;
    for (tries = 0; tries < n; tries++) {
        i = (i + way + n) % n;
        if (!passed(list[i])) {
            break;
        }
    }
    if (way < 0 && i > was && newer() != NULL) {
        news_on = 1; /* up from the top row: the news */
        return;
    }
    row = list[i];
}

int menu_take_ask(void)
{
    int a = ask;

    ask = 0;
    return a;
}

static void act(int up, int down, int left, int right, int enter, int reset, int back)
{
    int a;

    if (box) {
        box_act(left || up ? -1 : right || down ? 1 : 0, enter, back);
        return;
    }
    if (news_on) {
        if (down) {
            news_on = 0;
            if (page != MENU_PAGE_CONTROLS) {
                first_row();
            }
        } else if (enter) {
            get_it();
        } else if (back) {
            menu_close();
        }
        return;
    }
    if (up || down) {
        move(up ? -1 : 1);
    } else if (back) {
        menu_close();
    } else if (page == MENU_PAGE_CONTROLS) {
        if (left || right) {
            player = (player + (left ? hk->players - 1 : 1)) % hk->players;
        } else if (enter && row == hk->actions) {
            for (a = 0; a < hk->actions; a++) {
                hk->defaults(player, a);
            }
        } else if (enter) {
            capturing = 1;
            if (hk->capture != NULL) {
                hk->capture(player, row);
            }
        } else if (reset && row < hk->actions) {
            hk->defaults(player, row);
        }
    } else if (passed(row)) {
    } else if (!(left || right || enter)) {
        if (reset && hk->reset != NULL) {
            hk->reset(R(row)->id);
        }
    } else if (has_value(row)) {
        if (!(enter && (R(row)->flags & MENU_METER))) {
            turn(row, left ? -1 : 1);
        }
    } else if (enter) {
        menu_close();
        ask = R(row)->ask;
    }
}

void menu_button(int b)
{
    if (!open_ || capturing) {
        return;
    }
    if (b == MENU_PAGE_BACK || b == MENU_PAGE_ON) {
        if (!box) {
            turn_page(b == MENU_PAGE_BACK ? -1 : 1);
        }
        return;
    }
    act(b == MENU_UP, b == MENU_DOWN, b == MENU_LEFT, b == MENU_RIGHT, b == MENU_OK, b == MENU_RESET, b == MENU_BACK);
}

/* ---- the pointer: the row under it chosen; a click on a tab opens it, on a row's "<" turns it back, elsewhere on
   the row turns it on or does it; the other button turns it back (on CONTROLS, puts the default back); the wheel
   turns the chosen row ---- */

static int row_at(int line)
{
    int list[LIST_MOST], n = page_list(page, list), i;

    for (i = 0; i < n; i++) {
        if (row_line(list[i]) == line) {
            return passed(list[i]) ? -1 : list[i];
        }
    }
    return -1;
}

static int value_end(int a)
{
    char one[80];

    if (page == MENU_PAGE_CONTROLS || !has_value(a)) {
        return -1;
    }
    return VALUE + 3 + (int)strlen(setting(a, one, sizeof one)) + 1;
}

void menu_wheel(int way)
{
    if (open_ && !capturing && page != MENU_PAGE_CONTROLS && way != 0 && row_at(row_line(row)) == row && !box &&
        !news_on) {
        act(0, 0, way < 0, way > 0, 0, 0, 0);
    }
}

void menu_point(int x, int y, int click)
{
    static int moved_x = -1, moved_y = -1;
    int line, a, p, col, end;

    if (!open_) {
        return;
    }
    if (!click) {
        if (x == moved_x && y == moved_y) {
            return; /* a pointer that stays mustn't take back a key's choice */
        }
        moved_x = x;
        moved_y = y;
    }
    line = y >= TOP - k ? (y - TOP + k) / line_h : -1;
    if (capturing) {
        capturing = click ? 0 : capturing;
        return;
    }
    if (box) {
        for (p = 0; p < BUTTONS; p++) {
            if (x >= button_left[p] && x <= button_right[p] && y >= button_y - 3 * k && y <= button_y + HALF(19)) {
                box_pick = p;
                if (click == 1) {
                    box_act(0, 1, 0);
                }
            }
        }
        return;
    }
    if (news_left >= 0 && x >= news_left && x <= news_right && line == 1) {
        news_on = 1;
        if (click == 1) {
            get_it();
        }
        return;
    }
    for (p = 0; p < MENU_PAGES; p++) {
        if (click == 1 && line == 0 && tab_left[p] >= 0 && x >= tab_left[p] && x <= tab_right[p]) {
            turn_page(p - page);
            return;
        }
    }
    if (page == MENU_PAGE_CONTROLS && line == 2) {
        if (click != 0) {
            act(0, 0, 0, 1, 0, 0, 0);
        }
        return;
    }
    if ((a = row_at(line)) < 0 || x < BOX_LEFT || x > box_right()) {
        return;
    }
    row = a;
    news_on = 0;
    col = x < LEFT ? -1 : (x - LEFT) / CW;
    end = value_end(a);
    if (click == 2) {
        act(0, 0, page != MENU_PAGE_CONTROLS, 0, 0, page == MENU_PAGE_CONTROLS && a < hk->actions, 0);
    } else if (click == 1) {
        if (end > 0 && col >= VALUE && col <= VALUE + 1) {
            act(0, 0, 1, 0, 0, 0, 0);
        } else if (end > 0) {
            act(0, 0, 0, 1, 0, 0, 0);
        } else {
            act(0, 0, 0, 0, 1, 0, 0);
        }
    }
}
