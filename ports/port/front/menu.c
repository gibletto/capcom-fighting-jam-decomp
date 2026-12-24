/*
 * menu.c  The in-game menu on tabs: CONTROLS (each player's controls), SETTINGS, DISPLAY and SOUND (the platform's rows, in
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
#include "menu_words.h"

enum { ROWS_MOST = 48, LIST_MOST = 64 };

static const MENU_HOOKS *hk;
static uint32_t *dst;
static int dst_w, dst_h;
static int k = 2; /* the look's size: 2 full, 1 half */
static int line_h;

#define CW (6 * k)
#define CH (9 * k)
#define TALL (11 * k) /* a line of Japanese */
#define LEFT (16 * k)
#define TOP (8 * k)
#define BOX_LEFT (LEFT - 5 * k)
#define HALF(n) ((n) * k / 2)
enum { VALUE = 14 };

static void draw_text(int col, int line, const char *s, uint32_t color)
{
    char fits[200];
    int x = LEFT + col * CW;

    snprintf(fits, sizeof fits, "%.*s", menu_clip(s, dst_w - LEFT / 2 - x, k), s);
    menu_text(dst, dst_w, dst_h, x, TOP + line * line_h, fits, color, k);
}

/* ---- the rows: CONTROLS' are 0 to actions (DEFAULT CONTROLS); the others index hk->rows ---- */

static int open_, page, player, row, capturing;
static int news_on; /* the newer release at the top chosen */
static int box;     /* the update's note over the menu: BOX_* */
static int box_menu; /* it closes to the menu, opened from there */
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
            line += i == 0 || group_name(list[i])[0] != 0 ? 2 : 1; /* (the first clear of the language's key) */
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
    int fit = dst_w - LEFT - LEFT / 2 - (VALUE + 4) * CW;
    size_t i, cut;

    if (v == NULL) {
        snprintf(buf, size, "%s",
                 R(a)->key != NULL && has_value(a) ? tr(config_word(R(a)->key, R(a)->words, R(a)->words_n)) : "");
    } else if (v != buf) {
        snprintf(buf, size, "%s", tr(v));
    }
    for (i = 0; buf[i] != 0; i++) {
        buf[i] = buf[i] >= 'a' && buf[i] <= 'z' ? buf[i] - 'a' + 'A' : buf[i];
    }
    if (has_value(a) && buf[menu_clip(buf, fit, k)] != 0) {
        cut = (size_t)menu_clip(buf, fit - 2 * CW, k);
        snprintf(buf + cut, size - cut, "..");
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

static const char *const page_names[MENU_PAGES] = { "CONTROLS", "SETTINGS", "DISPLAY", "SOUND", "NETPLAY" };
static const uint32_t page_accents[MENU_PAGES] = { LOOK_CONTROLS, LOOK_GAME, LOOK_SCREEN, LOOK_SOUND, LOOK_NETPLAY };
static int tab_left[MENU_PAGES], tab_right[MENU_PAGES];
static int news_left = -1, news_right, news_y;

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
    int col = VALUE + 3 + (menu_width(v, k) + CW - 1) / CW;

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

enum { BOX_NONE, BOX_ASK, BOX_GET };

/* the newer release put in: its download, or the box that says why it can't be; the page where the game never does */
static void update_now(int from_menu)
{
    if (hk->install == NULL) {
        get_it();
        return;
    }
    box = BOX_GET;
    box_pick = 0;
    box_menu = from_menu;
    news_on = 0;
    if (hk->cannot() == NULL) {
        hk->install();
    }
}

/* this build's version, small and dim at the top right; under it the way to the other language, and a newer release's,
   which up from a tab's top row (or the pointer) chooses: on CONTROLS, whose controller's name is there, by the
   last row */
static void draw_news(void)
{
    char text[80];
    const char *mine = hk->mine != NULL ? hk->mine() : "";
    int left, y = TOP + 21 * k / 2;

    menu_text(dst, dst_w, dst_h, dst_w - 6 * k - (int)strlen(mine) * 6, TOP + 2 * k, mine, LOOK_ARROW, 1);
    left = look_language(dst, dst_w, dst_h, dst_w - 7 * k, y);
    news_left = -1;
    if (newer() == NULL) {
        news_on = 0;
        return;
    }
    snprintf(text, sizeof text, tr("%s IS OUT: %s"), newer(), tr(hk->install != NULL ? "UPDATE NOW" : "GET IT"));
    if (page == MENU_PAGE_CONTROLS) {
        left = dst_w - 5 * k;
        y = line_y(row_line(hk->actions));
    }
    left -= 9 * k + menu_width(text, k);
    news_y = y;
    news_left = left - 3 * k;
    news_right = left + menu_width(text, k) + 2 * k;
    look_fill(dst, dst_w, dst_h, news_left, y - 2 * k, news_right, y + 17 * k / 2,
              (news_on ? LOOK_VALUE : LOOK_PICK) & 0xFFFFFFu, 255);
    menu_text(dst, dst_w, dst_h, left, y, text, LOOK_TINT, k);
}

/* ---- the update's box: the note at the start (UPDATE NOW, or GET IT where the page is opened; LATER; DON'T REMIND
   ME), then the download, and what went wrong ---- */

enum { BUTTONS = 3 };
static int button_left[BUTTONS], button_right[BUTTONS], button_y, buttons;

/* text broken between words to the box's width, from y: the line after it */
static int box_text(int y, const char *text, uint32_t colour)
{
    char line[200];

    while (*text != 0) {
        int cut = menu_fit(text, dst_w - 80 * k, k);

        snprintf(line, sizeof line, "%.*s", cut, text);
        menu_text(dst, dst_w, dst_h, 40 * k, y, line, colour, k);
        y += 11 * k;
        for (text += cut; *text == ' '; text++) {
        }
    }
    return y;
}

static void box_buttons(int n, const char *const *names)
{
    int i, x, width = 0;

    buttons = n;
    box_pick = box_pick < n ? box_pick : 0;
    for (i = 0; i < n; i++) {
        width += menu_width(tr(names[i]), k) + 6 * k + (i > 0 ? 8 * k : 0);
    }
    for (i = 0, x = (dst_w - width) / 2; i < n; i++) {
        int right = x + menu_width(tr(names[i]), k) + 6 * k;

        look_fill(dst, dst_w, dst_h, x, button_y - 2 * k, right, button_y + HALF(17), LOOK_UPDATE & 0xFFFFFFu,
                  i == box_pick ? 255 : 48);
        menu_text(dst, dst_w, dst_h, x + 3 * k, button_y, tr(names[i]), i == box_pick ? LOOK_TINT : LOOK_LABEL, k);
        button_left[i] = x;
        button_right[i] = right;
        x = right + 8 * k;
    }
}

static void upper(char *s)
{
    for (; *s != 0; s++) {
        *s = *s >= 'a' && *s <= 'z' ? (char)(*s - 'a' + 'A') : *s;
    }
}

static int install_status(int *percent, const char **why)
{
    *percent = 0;
    *why = "";
    return hk->install_status != NULL ? hk->install_status(percent, why) : MENU_UPDATE_IDLE;
}

static void draw_box(void)
{
    static const char *const ask[] = { "UPDATE NOW", "LATER", "DON'T REMIND ME" };
    static const char *const ask_page[] = { "GET IT", "LATER", "DON'T REMIND ME" };
    static const char *const page_or_not[] = { "OPEN THE PAGE", "CLOSE" };
    static const char *const getting[] = { "STOP" };
    const char *v = newer() != NULL ? newer() : "", *why, *no = hk->cannot != NULL ? hk->cannot() : NULL;
    char text[400];
    int pct, st = install_status(&pct, &why);
    int x0 = 30 * k, x1 = dst_w - x0, y0 = dst_h / 2 - 46 * k, y1 = y0 + 94 * k, y = y0 + 13 * k;

    look_fill(dst, dst_w, dst_h, x0, y0, x1, y1, LOOK_TINT & 0xFFFFFFu, 255);
    look_box(dst, dst_w, dst_h, x0, y0, x1, y1, LOOK_UPDATE, "UPDATE");
    button_y = y1 - 20 * k;
    if (box == BOX_ASK) {
        snprintf(text, sizeof text, tr("%s IS OUT. YOU HAVE %s."), v, hk->mine != NULL ? hk->mine() : "");
        y = box_text(y, text, LOOK_VALUE) + 4 * k;
        if (hk->install == NULL) {
            box_text(y, tr("GET IT OPENS THE RELEASES PAGE."), LOOK_WORD);
        } else {
            box_text(y, tr(no == NULL ? "UPDATE NOW DOWNLOADS AND INSTALLS IT, THEN RESTARTS THE GAME."
                                      : "UPDATE NOW OPENS THE RELEASES PAGE."), LOOK_WORD);
        }
        box_buttons(3, hk->install == NULL ? ask_page : ask);
    } else if (st == MENU_UPDATE_READY) {
        snprintf(text, sizeof text, tr("%s IS INSTALLED. RESTARTING..."), v);
        box_text(y, text, LOOK_VALUE);
        buttons = 0;
    } else if (st == MENU_UPDATE_GETTING) {
        int left = x0 + 10 * k, right = x1 - 10 * k, top = y + 15 * k;

        snprintf(text, sizeof text, tr("DOWNLOADING %s: %d%%"), v, pct);
        box_text(y, text, LOOK_VALUE);
        look_fill(dst, dst_w, dst_h, left, top, right, top + 9 * k, LOOK_UPDATE & 0xFFFFFFu, 48);
        look_fill(dst, dst_w, dst_h, left, top, left + (right - left) * pct / 100, top + 9 * k,
                  LOOK_UPDATE & 0xFFFFFFu, 255);
        box_buttons(1, getting);
    } else if (st == MENU_UPDATE_FAILED) {
        snprintf(text, sizeof text, tr("%s WASN'T INSTALLED: %s."), v, tr_said(why));
        upper(text);
        y = box_text(y, text, LOOK_WARN) + 4 * k;
        box_text(y, tr("NOTHING WAS CHANGED."), LOOK_WORD);
        box_buttons(2, page_or_not);
    } else {
        snprintf(text, sizeof text, tr("THIS COPY CAN'T UPDATE ITSELF: %s."), tr_said(no != NULL ? no : "TRY AGAIN"));
        upper(text);
        y = box_text(y, text, LOOK_VALUE) + 4 * k;
        box_text(y, tr("GET IT FROM THE RELEASES PAGE."), LOOK_WORD);
        box_buttons(2, page_or_not);
    }
}

static void box_close(void)
{
    box = BOX_NONE;
    if (!box_menu) {
        menu_close();
    }
}

static void box_act(int way, int enter, int back)
{
    const char *why;
    int pct, st = install_status(&pct, &why);

    if (way != 0) {
        box_pick = buttons > 0 ? (box_pick + way + buttons) % buttons : 0;
    } else if (!(enter || back)) {
    } else if (box == BOX_ASK) {
        int pick = back ? 1 : box_pick;

        if (pick == 0 && hk->install != NULL && hk->cannot() == NULL) {
            update_now(0);
            return;
        }
        if (pick == 0) {
            get_it();
        } else if (pick == 2 && hk->remind_off != NULL) {
            hk->remind_off();
        }
        box_close();
    } else if (st != MENU_UPDATE_READY) {
        if (st != MENU_UPDATE_GETTING && enter && box_pick == 0) {
            get_it();
        }
        hk->install_stop();
        box_close();
    }
}

/* a group's box, from its first row shown to the line of its last */
static void group_box(int first, int last_line)
{
    if (first >= 0 && last_line >= 0 && group_name(first)[0] != 0) {
        look_box(dst, dst_w, dst_h, BOX_LEFT, line_mid(row_line(first) - 1), box_right(), line_mid(last_line + 1),
                 R(group_head(first))->accent, tr_in("group", group_name(first)));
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
    char one[200];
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
        draw_text(1, last, tr_in(page_names[page], row_name(a)), row_off(a) ? LOOK_OFF : chosen ? LOOK_VALUE : LOOK_LABEL);
        if (!has_value(a)) {
            if (setting(a, one, sizeof one)[0] != 0) {
                draw_text(VALUE, last, one,
                          row_off(a) ? LOOK_OFF : (R(a)->flags & (MENU_SHOWN | MENU_CHECK)) ? LOOK_VALUE : LOOK_ARROW);
            }
        } else {
            int col = draw_value(last, setting(a, one, sizeof one), chosen);

            if (row_new(a)) {
                draw_text(col + 1, last, tr("(NEW)"), LOOK_PICK);
            }
            if ((R(a)->flags & MENU_METER) && hk->level != NULL) {
                int level = hk->level(R(a)->id);

                look_meter(dst, dst_w, dst_h, LEFT + (col + 1) * CW, line_y(last) + 1, 20, level);
                if (level == 0) {
                    draw_text(col + 22, last, tr("OFF"), LOOK_WORD);
                }
            }
            if (R(a)->note != NULL) {
                draw_text(col + 1, last, tr(R(a)->note), LOOK_WORD);
            }
        }
    }
    group_box(first, last);
    if (star) {
        draw_text(0, n - 2, tr("* FROM THE NEXT START"), LOOK_WORD);
    }
    hints(n, 0);
}

static void draw_controls(int n)
{
    char line[200], one[120];
    const char *pad = hk->pad != NULL ? hk->pad(player) : NULL;
    int a, after;

    snprintf(line, sizeof line, "PLAYER %d", player + 1);
    after = 5 + menu_width(tr(line), k) / CW;
    if (hk->players > 1) {
        draw_text(0, 2, "<", LOOK_ARROW);
        draw_text(after - 2, 2, ">", LOOK_ARROW);
    }
    draw_text(2, 2, tr(line), LOOK_VALUE);
    draw_text(after, 2, tr(pad != NULL ? pad : "NO CONTROLLER"), LOOK_WORD);
    look_box(dst, dst_w, dst_h, BOX_LEFT, line_mid(row_line(0) - 1), box_right(),
             line_mid(row_line(hk->actions - 1) + 1), LOOK_CONTROLS, "KEYS AND BUTTONS");
    for (a = 0; a <= hk->actions; a++) {
        int l = row_line(a), chosen = a == row && !news_on;

        if (chosen) {
            row_bar(l, a < hk->actions ? LOOK_CONTROLS : LOOK_PICK);
        }
        if (a == hk->actions) {
            draw_text(0, l, tr("DEFAULT CONTROLS"), chosen ? LOOK_PICK : LOOK_LABEL);
            continue;
        }
        draw_text(1, l, tr_in("CONTROLS", hk->label(a)), chosen ? LOOK_VALUE : LOOK_LABEL);
        if (capturing && a == row) {
            draw_text(VALUE, l, tr(hk->capture_text != NULL ? hk->capture_text() : "PRESS A BUTTON"), LOOK_PICK);
            continue;
        }
        hk->bound(player, a, one, sizeof one);
        draw_text(VALUE, l, one[0] != 0 ? one : "-", chosen ? LOOK_PICK : LOOK_VALUE);
    }
    hints(n, capturing ? 4 : 2);
}

void menu_draw(uint32_t *frame, int w, int h)
{
    int p, x, n = page == MENU_PAGE_CONTROLS ? row_line_on(page, hk->actions) - 1 : 0, tall = words_japanese() ? TALL : CH, room;

    dst = frame;
    dst_w = w;
    dst_h = h;
    k = w >= 640 && h >= 448 ? 2 : 1;
    look_scale(k);
    /* CONTROLS' lines, or the longest of the other tabs', with the hints' two (after the footnote, but on CONTROLS) */
    for (p = MENU_PAGE_SETTINGS; page != MENU_PAGE_CONTROLS && p < MENU_PAGES; p++) {
        n = row_line_on(p, -1) > n ? row_line_on(p, -1) : n;
    }
    n += 3;
    room = (h - TOP - (tall - 2 * k)) / n;
    line_h = room < tall ? room : tall;
    n = (h - TOP - 11 * k) / line_h; /* the last line, the hints' second */
    look_back(frame, w, h);
    if (box) {
        look_language(frame, w, h, w - 7 * k, TOP);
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

void menu_open_netplay(void)
{
    menu_open(0);
    page = MENU_PAGE_NETPLAY;
    first_row();
}

void menu_open_update(int now)
{
    menu_open(0);
    box = BOX_ASK;
    box_pick = 0;
    box_menu = 0;
    if (now) {
        update_now(0);
    }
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
            update_now(1);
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
    } else if (enter && (R(row)->flags & MENU_CHECK)) {
        if (newer() != NULL) {
            update_now(1);
        } else {
            hk->turn(R(row)->id, 1);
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
    if (b == MENU_LANGUAGE) {
        words_turn();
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
    char one[200];

    if (page == MENU_PAGE_CONTROLS || !has_value(a)) {
        return -1;
    }
    return VALUE + 4 + menu_width(setting(a, one, sizeof one), k) / CW;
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
    if (click == 1 && words_offered() && look_language_at(x, y)) {
        words_turn();
        return;
    }
    if (box) {
        for (p = 0; p < buttons; p++) {
            if (x >= button_left[p] && x <= button_right[p] && y >= button_y - 3 * k && y <= button_y + HALF(19)) {
                box_pick = p;
                if (click == 1) {
                    box_act(0, 1, 0);
                }
            }
        }
        return;
    }
    if (news_left >= 0 && x >= news_left && x <= news_right && y >= news_y - 2 * k && y <= news_y + HALF(17)) {
        news_on = 1;
        if (click == 1) {
            update_now(1);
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
