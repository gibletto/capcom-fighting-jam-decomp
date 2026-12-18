/* newlib's locale.c, built without MB_CAPABLE: only the "C" locale (or ""), and its conventions. */
#include "string.h"
#include "locale.h"

int __mb_cur_max = 1;

static const struct lconv lconv = {
    ".", "", "", "", "", "", "", "", "", "",
    127, 127, 127, 127, 127, 127, 127, 127,
};

char *_setlocale_r(struct _reent *p, int category, const char *locale)
{
    if (locale) {
        if (strcmp(locale, "C") && strcmp(locale, "")) {
            return 0;
        }
        p->_current_category = category;
        p->_current_locale = locale;
    }
    return "C";
}

struct lconv *_localeconv_r(struct _reent *data)
{
    return (struct lconv *)&lconv;
}

char *setlocale(int category, const char *locale)
{
    return _setlocale_r(_REENT, category, locale);
}

struct lconv *localeconv(void)
{
    return _localeconv_r(_REENT);
}
