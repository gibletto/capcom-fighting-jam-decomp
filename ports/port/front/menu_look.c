/*
 * menu_look.c  The F1 menu's look, after btop's: boxes with round corners and their names in the top line, a tab
 * bar of pills, a meter, and key hints with the keys picked out
 */

#include <stdio.h>
#include <string.h>

#include "menu_font.h"
#include "menu_look.h"
#include "menu_words.h"

static int k = 2; /* the look's size: 2 full, 1 half */

void look_scale(int scale) {
    k = scale;
}

static void dot(uint32_t* f, int w, int h, int x, int y, uint32_t c) {
    if (x >= 0 && y >= 0 && x < w && y < h) {
        f[y * w + x] = c;
    }
}

static uint32_t mix(uint32_t under, uint32_t rgb, int alpha) {
    uint32_t out = 0xFF000000u;
    int k;
    for (k = 0; k < 24; k += 8) {
        int a = (int)(under >> k & 255), b = (int)(rgb >> k & 255);
        out |= (uint32_t)(a + (b - a) * alpha / 255) << k;
    }
    return out;
}

void look_back(uint32_t* f, int w, int h) {
    int i;
    for (i = 0; i < w * h; i++) {
        f[i] = f[i] == 0 ? 0xFF000000u : 0xFF000000u | (((f[i] >> 4) & 0x0F0F0Fu) + (LOOK_CLEAR & 0xFFFFFFu));
    }
}

void look_fill(uint32_t* f, int w, int h, int x0, int y0, int x1, int y1, uint32_t rgb, int alpha) {
    int x, y;
    x0 = x0 < 0 ? 0 : x0, y0 = y0 < 0 ? 0 : y0;
    x1 = x1 >= w ? w - 1 : x1, y1 = y1 >= h ? h - 1 : y1;
    for (y = y0; y <= y1; y++) {
        for (x = x0; x <= x1; x++) {
            f[y * w + x] = alpha >= 255 ? 0xFF000000u | rgb : mix(f[y * w + x], rgb, alpha);
        }
    }
}

/* lines two pixels wide (one at half size), the corners cut round */
void look_box(uint32_t* f, int w, int h, int x0, int y0, int x1, int y1, uint32_t color, const char* title) {
    int x, y, i, t0 = 0, t1 = 0, c = k + 1;
    title = title != NULL ? tr(title) : NULL;
    if (title != NULL && title[0] != 0) {
        t0 = x0 + 5 * k;
        t1 = t0 + 4 * k + menu_width(title, k);
    }
    for (x = x0 + c; x <= x1 - c; x++) {
        for (i = 0; i < k; i++) {
            if (x < t0 || x >= t1) {
                dot(f, w, h, x, y0 + i, color);
            }
            dot(f, w, h, x, y1 - i, color);
        }
    }
    for (y = y0 + c; y <= y1 - c; y++) {
        for (i = 0; i < k; i++) {
            dot(f, w, h, x0 + i, y, color), dot(f, w, h, x1 - i, y, color);
        }
    }
    for (x = 0; x < k; x++) {
        for (y = 0; y < k; y++) {
            dot(f, w, h, x0 + 1 + x, y0 + 1 + y, color), dot(f, w, h, x1 - 1 - x, y0 + 1 + y, color);
            dot(f, w, h, x0 + 1 + x, y1 - 1 - y, color), dot(f, w, h, x1 - 1 - x, y1 - 1 - y, color);
        }
    }
    if (t1 > 0) {
        menu_text(f, w, h, t0 + 2 * k, y0 - 3 * k, title, color, k);
    }
}

int look_tab(uint32_t* f, int w, int h, int x, int y, const char* name, uint32_t accent, int on) {
    int end = x + menu_width(tr(name), k) - k, bottom = y + 15 * k / 2;
    if (on) {
        look_fill(f, w, h, x - 3 * k, y - k, end + 3 * k, bottom, accent, 255);
        dot(f, w, h, x - 3 * k, y - k, 0xFF000000u), dot(f, w, h, end + 3 * k, y - k, 0xFF000000u);
        dot(f, w, h, x - 3 * k, bottom, 0xFF000000u), dot(f, w, h, end + 3 * k, bottom, 0xFF000000u);
    }
    menu_text(f, w, h, x, y, tr(name), on ? LOOK_TINT : LOOK_TAB_OFF, k);
    return end + 3 * k;
}

/* green to yellow over the first half, yellow to red over the second */
void look_meter(uint32_t* f, int w, int h, int x, int y, int cells, int pct) {
    int i, lit = (pct * cells + 50) / 100;
    for (i = 0; i < cells; i++) {
        int t = cells > 1 ? i * 510 / (cells - 1) : 0;
        uint32_t c = t < 255 ? mix(LOOK_SOUND, 0xFFD75Fu, t) : mix(0xFFFFD75Fu, 0xFF5F5Fu, t - 255);
        int step = (7 * k + 1) / 2, x0 = x + i * step;
        look_fill(f, w, h, x0, y, x0 + step - 3 + (k == 1), y + 6 * k - 1, i < lit ? c : 0x2A2E38u, 255);
    }
}

void look_hint(uint32_t* f, int w, int h, int x, int y, const char* s, int scale) {
    s = tr(s);
    while (*s != 0) {
        char part[64];
        const char *end = strstr(s, "  "), *does;
        size_t n = end != NULL ? (size_t)(end - s) : strlen(s), key;
        snprintf(part, sizeof part, "%.*s", (int)n, s);
        key = strcspn(part, " ");       /* the key, then what it does */
        does = part + key + (part[key] != 0);
        part[key] = 0;
        menu_text(f, w, h, x, y, tr(part), LOOK_PICK, scale);
        x += menu_width(tr(part), scale) + 6 * scale;
        menu_text(f, w, h, x, y, tr(does), LOOK_WORD, scale);
        x += menu_width(tr(does), scale);
        for (s += n; *s == ' '; s++) {
            x += 6 * scale;
        }
    }
}

#if defined(CFJ_MISTER) || defined(__PSP__)
#define LANGUAGE_KEY "SQUARE"
#elif defined(__3DS__)
#define LANGUAGE_KEY "X"
#else
#define LANGUAGE_KEY "F5/Y"
#endif

static int language_x0, language_x1 = -1, language_y;

int look_language(uint32_t* f, int w, int h, int x, int y) {
    const char *other = words_own(!words_japanese()), *press = tr(LANGUAGE_KEY);
    int x0 = x - menu_width(other, k) - 6 * k - menu_width(press, k);
    if (!words_offered()) {
        return x;
    }
    look_fill(f, w, h, x0 - 3 * k, y - 2 * k, x + 2 * k, y + 17 * k / 2, LOOK_TAB_OFF & 0xFFFFFFu, 90);
    menu_text(f, w, h, x0, y, press, LOOK_PICK, k);
    menu_text(f, w, h, x - menu_width(other, k), y, other, LOOK_VALUE, k);
    language_x0 = x0 - 3 * k, language_x1 = x + 2 * k, language_y = y;
    return x0 - 3 * k;
}

int look_language_at(int x, int y) {
    return x >= language_x0 && x <= language_x1 && y >= language_y - 2 * k && y <= language_y + 17 * k / 2;
}
