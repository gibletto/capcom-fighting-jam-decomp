/*
 * front_config.c  cfj.cfg in the front end's folder (front_base, the platform's): its settings read, a template of
 * those it doesn't name added, a setting changed in place; and the versions' table. Plain C and stdio, for every
 * platform
 */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "front.h"
#include "host.h"

#define CONFIG "cfj.cfg"

const FRONT_PROGRAM front_programs[FRONT_PROGRAMS] = {
    { "arcade", "Capcom Fighting Jam (arcade)", "ARCADE", "System 246",
      "the arcade's DVD (MAME's jam1-dvd0.chd, an image of it, or its files)" },
    { "us", "Capcom Fighting Evolution (US)", "USA", "PS2, SLUS-20950", "the US disc (an image, or its files)" },
    { "jp", "Capcom Fighting Jam (Japan)", "JAPAN", "PS2, SLPM-65794", "the Japanese disc (an image, or its files)" },
    { "eu", "Capcom Fighting Evolution (Europe)", "EUROPE", "PS2, SLES-52854",
      "the European disc (an image, or its files)" },
};

int front_program = -1;
int front_test_run;

#define CONFIG_KEYS 96
static struct {
    char key[32];
    char value[1024];
} config[CONFIG_KEYS];
static int config_n;
static char config_path[1100];

const char *front_path(const char *name, char *buf, size_t size)
{
    size_t dev = strspn(name, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789");

    /* a full path: from the root, or a device's or drive's (C:, the PSP's ms0: and ef0:) */
    if (name[0] == '/' || name[0] == '\\' || (dev > 0 && name[dev] == ':')) {
        snprintf(buf, size, "%s", name);
    } else {
        snprintf(buf, size, "%s%s", front_base(), name);
    }
    return buf;
}

static char *parse_line(char *line, char **value)
{
    char *eq = strchr(line, '=');
    char *k, *v, *end;

    if (line[strspn(line, " \t")] == '#' || eq == NULL) {
        return NULL;
    }
    *eq = 0;
    for (k = line; *k == ' ' || *k == '\t'; k++) {
    }
    for (end = eq; end > k && (end[-1] == ' ' || end[-1] == '\t'); end--) {
    }
    *end = 0;
    for (v = eq + 1; *v == ' ' || *v == '\t'; v++) {
    }
    for (end = v + strcspn(v, "\r\n"); end > v && (end[-1] == ' ' || end[-1] == '\t'); end--) {
    }
    *end = 0;
    if (*v == '"' && end > v + 1 && end[-1] == '"') {
        end[-1] = 0;
        v++;
    }
    *value = v;
    return k;
}

static void keep(const char *key, const char *value)
{
    int i;

    for (i = 0; i < config_n && strcmp(config[i].key, key) != 0; i++) {
    }
    if (i == CONFIG_KEYS) {
        return;
    }
    if (i == config_n) {
        config_n++;
        snprintf(config[i].key, sizeof config[i].key, "%s", key);
    }
    snprintf(config[i].value, sizeof config[i].value, "%s", value);
}

/* cfj.cfg's settings every platform reads, each shown in the file commented out, with its default and a note; the
   platform's own follow (config_start) */
static const FRONT_SETTING settings[] = {
    { "arcade_data", "jam1-dvd0.chd",
      "The arcade's DVD: MAME's jam1-dvd0.chd, an image of it (.iso) or a folder of its files, in this folder or\n"
      "a full path" },
    { "arcade_card", "fghtjam.zip", "The arcade's security card: MAME's fghtjam.zip" },
    { "us_data", "cfe_us.iso", "The US disc (SLUS-20950): an image (.iso, .bin, .chd) or a folder of its files" },
    { "jp_data", "cfj_jp.iso", "The Japanese disc (SLPM-65794): an image or a folder of its files" },
    { "eu_data", "cfj_eu.iso", "The European disc (SLES-52854): an image or a folder of its files" },
    { "version", "arcade",
      "Which version cfj starts: arcade, us, jp or eu (asked the first time when more than one is found; F1's\n"
      "VERSION sets it too)" },
    { "sound", "on", "The sound: on or off (from the next start)" },
    { "menu_language", "auto",
      "The menus' language: en, ja, or auto, the system's own (English on the MiSTer; F5 in the menu changes it too)" },
    { "volume", "100", "The game's volume, 0 (off) to 100 (F1's VOLUME sets it too)" },
    { "stereo", "off", "on: stereo even when the game is set to mono (the arcade's factory setting is)" },
    { "memcard", "cfj_memcard1.ps2",
      "The PS2 versions' memory card: a PCSX2 .ps2 image, made on first use; off for none" },
    { "backup", "cfj_backup.bin", "The arcade's backup memory (its settings, book-keeping and rankings)" },
    { "osc", "off",
      "The fight's state sent over UDP as OSC (docs/OSC.md), to a scoreboard or lights: off, or where to send it\n"
      "as HOST or HOST:PORT (port 9000 if none)" },
};
#define SETTINGS ((int)(sizeof settings / sizeof settings[0]))
#define ALL_MOST 64
static const FRONT_SETTING *all[ALL_MOST];
static int all_n;

#define TEMPLATE_HOW "To change a setting, remove the # at the start of its line and set its value"

/* the line names the key, commented out or not */
static int mentions(const char *line, const char *key)
{
    size_t n = strlen(key);

    line += strspn(line, " \t#");
    if (strncmp(line, key, n) != 0) {
        return 0;
    }
    line += n;
    line += strspn(line, " \t");
    return *line == '=';
}

/* cfj.cfg made from the settings, or each setting the file doesn't name added at its end, commented out: the
   player's own lines are kept as they are */
static void config_template(void)
{
    char line[1100];
    char seen[ALL_MOST];
    int marked = 0, missing = 0, ended = 1, exists, i;
    FILE *f = fopen(config_path, "r");

    memset(seen, 0, sizeof seen);
    exists = f != NULL;
    while (f != NULL && fgets(line, sizeof line, f) != NULL) {
        size_t n = strlen(line);

        marked |= strstr(line, TEMPLATE_HOW) != NULL;
        for (i = 0; i < all_n; i++) {
            seen[i] |= mentions(line, all[i]->key);
        }
        ended = n > 0 && line[n - 1] == '\n';
    }
    if (f != NULL) {
        fclose(f);
    }
    for (i = 0; i < all_n; i++) {
        missing += !seen[i];
    }
    if (missing == 0 || (f = fopen(config_path, exists ? "a" : "w")) == NULL) {
        return;
    }
    if (!ended) {
        fputs("\n", f);
    }
    if (!exists) {
        fputs("# cfj.cfg: the game's settings, one \"key = value\" a line; a line that starts with # is a note.\n"
              "# " TEMPLATE_HOW ". Each is shown with its default.\n"
              "# The game keeps the controls (F1) here too.\n",
              f);
    } else if (!marked) {
        fputs("\n# The settings this version reads, each with its default.\n# " TEMPLATE_HOW ".\n", f);
    }
    for (i = 0; i < all_n; i++) {
        if (!seen[i]) {
            const char *s = all[i]->note;

            fputs("#\n", f);
            while (*s != 0) {
                size_t n = strcspn(s, "\n");

                fprintf(f, "# %.*s\n", (int)n, s);
                s += n + (s[n] == '\n');
            }
            fprintf(f, "# %s = %s\n", all[i]->key, all[i]->value);
        }
    }
    fclose(f);
    host_log(exists ? "%s: %d settings it didn't name added, commented out" : "%s: made, its %d settings commented out",
             config_path, missing);
}

void config_start(const FRONT_SETTING *own, int n)
{
    char line[1100];
    FILE *f;
    int i;

    for (all_n = 0; all_n < SETTINGS; all_n++) {
        all[all_n] = &settings[all_n];
    }
    for (i = 0; i < n && all_n < ALL_MOST; i++) {
        all[all_n++] = &own[i];
    }
    front_path(CONFIG, config_path, sizeof config_path);
    config_n = 0;
    f = fopen(config_path, "r");
    while (f != NULL && fgets(line, sizeof line, f) != NULL) {
        char *v;
        char *k = parse_line(line, &v);

        if (k != NULL) {
            keep(k, v);
        }
    }
    if (f != NULL) {
        fclose(f);
    }
    if (!front_test_run) {
        config_template();
    }
    for (i = 0; i < config_n; i++) {
        if (strchr(config[i].key, ' ') == NULL) { /* the settings, not the controls */
            host_log("%s: %s = %s", CONFIG, config[i].key, config[i].value);
        }
    }
}

const char *config_get(const char *key)
{
    int i;

    for (i = 0; i < config_n; i++) {
        if (strcmp(config[i].key, key) == 0) {
            return config[i].value[0] != 0 ? config[i].value : NULL;
        }
    }
    return NULL;
}

/* a word as players write it, in any case */
static int word_is(const char *v, const char *w)
{
    for (; *v != 0 && *w != 0; v++, w++) {
        if (tolower((unsigned char)*v) != *w) {
            return 0;
        }
    }
    return *v == 0 && *w == 0;
}

int config_flag(const char *key, const char *yes, const char *no, int def)
{
    const char *v = config_get(key);

    if (v == NULL) {
        return def;
    }
    if (word_is(v, yes) || word_is(v, "on") || word_is(v, "yes") || word_is(v, "true") || word_is(v, "1")) {
        return 1;
    }
    if (word_is(v, no) || word_is(v, "off") || word_is(v, "no") || word_is(v, "false") || word_is(v, "0")) {
        return 0;
    }
    host_log("%s: \"%s\" is neither %s nor %s; %s", key, v, yes, no, def ? yes : no);
    return def;
}

const char *config_word(const char *key, const char *const *words, int n)
{
    const char *v = config_get(key);
    int i;

    for (i = 0; v != NULL && i < n; i++) {
        if (word_is(v, words[i])) {
            return words[i];
        }
    }
    return words[0];
}

void config_turn(const char *key, const char *const *words, int n, int way)
{
    const char *v = config_word(key, words, n);
    int i;

    for (i = 0; i < n && v != words[i]; i++) {
    }
    config_set(key, words[(i + n + way) % n]);
}

/* the line added to text, with its newline */
static int add_line(char **text, size_t *len, const char *line)
{
    size_t n = strlen(line);
    char *grown = realloc(*text, *len + n + 2);

    if (grown == NULL) {
        return 0;
    }
    *text = grown;
    memcpy(*text + *len, line, n + 1);
    *len += n;
    if ((*text)[*len - 1] != '\n') {
        (*text)[(*len)++] = '\n';
        (*text)[*len] = 0;
    }
    return 1;
}

/* the whole file at once, through a new file (host_save_file), so that a crash leaves the old one or the new */
void config_set(const char *key, const char *value)
{
    char *text = NULL;
    size_t len = 0;
    char line[1100], copy[1100], set[1100];
    int done = 0, noted = -1, short_of = 0, i;
    FILE *f;

    keep(key, value);
    if (front_test_run) {
        return; /* a test leaves cfj.cfg as it is */
    }
    snprintf(set, sizeof set, "%s = %s\n", key, value);
    if ((f = fopen(config_path, "r")) == NULL) {
        config_template();
    } else {
        fclose(f);
    }
    f = fopen(config_path, "r");
    for (i = 0; f != NULL && fgets(line, sizeof line, f) != NULL; i++) {
        char *v;

        snprintf(copy, sizeof copy, "%s", line);
        if (parse_line(copy, &v) == NULL && noted < 0 && line[strspn(line, " \t")] == '#' && mentions(line, key)) {
            noted = i;
        }
    }
    if (f != NULL) {
        fclose(f);
    }
    f = fopen(config_path, "r");
    for (i = 0; f != NULL && fgets(line, sizeof line, f) != NULL; i++) {
        char *v;
        char *k;

        snprintf(copy, sizeof copy, "%s", line);
        k = parse_line(copy, &v);
        if (k != NULL && strcmp(k, key) == 0) {
            if (done) {
                continue;
            }
            snprintf(line, sizeof line, "%s", set);
            done = 1;
        }
        if (!add_line(&text, &len, line)) {
            short_of = 1;
            break;
        }
        /* the key had no line of its own: the new one after its commented one */
        if (!done && i == noted) {
            if (!add_line(&text, &len, set)) {
                short_of = 1;
                break;
            }
            done = 1;
        }
    }
    if (f != NULL) {
        fclose(f);
    }
    if (!short_of && !done) {
        short_of = !add_line(&text, &len, set);
    }
    if (!short_of) { /* no memory for it all: the file left as it is */
        host_save_file(config_path, text != NULL ? text : "", (uint32_t)len);
    }
    free(text);
}
