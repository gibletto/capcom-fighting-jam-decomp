/* CRI SJ's chunk helpers: splitting a chunk, and the tags that label the pieces of a stream's header. */
#include "cri_sj.h"
#include "stddef.h"
#include "string.h"

#define SJ_HEX_DIGITS 7

Char8 sj_val_to_hexstr_tbl[] = "0123456789abcdef";

/* each hex digit's value, by its character; anything else counts as 0 */
Sint32 sj_hexstr_to_val_tbl[] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0, 0, 0, 0, 0, 0,
    0, 10, 11, 12, 13, 14, 15, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 10, 11, 12, 13, 14, 15, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

void SJ_SplitChunk(SJCK *cki, Sint32 nbyte, SJCK *ck1, SJCK *ck2)
{
    *ck1 = *cki;
    ck2->len = ck1->len;
    if (ck1->len > nbyte) {
        ck1->len = nbyte;
    }
    ck2->len -= ck1->len;
    if (ck2->len == 0) {
        ck2->data = NULL;
    } else {
        ck2->data = ck1->data + ck1->len;
    }
}

/* val as SJ_HEX_DIGITS hex digits, the last at str[6] */
void sj_val_to_hexstr(Sint32 val, Char8 *str)
{
    str[6] = sj_val_to_hexstr_tbl[val & 0xF];
    val >>= 4;
    str[5] = sj_val_to_hexstr_tbl[val & 0xF];
    val >>= 4;
    str[4] = sj_val_to_hexstr_tbl[val & 0xF];
    val >>= 4;
    str[3] = sj_val_to_hexstr_tbl[val & 0xF];
    val >>= 4;
    str[2] = sj_val_to_hexstr_tbl[val & 0xF];
    val >>= 4;
    str[1] = sj_val_to_hexstr_tbl[val & 0xF];
    val >>= 4;
    str[0] = sj_val_to_hexstr_tbl[val & 0xF];
}

Sint32 sj_hexstr_to_val(Char8 *str)
{
    Sint32 val;

    val = sj_hexstr_to_val_tbl[str[0]];
    val = val * 16 + sj_hexstr_to_val_tbl[str[1]];
    val = val * 16 + sj_hexstr_to_val_tbl[str[2]];
    val = val * 16 + sj_hexstr_to_val_tbl[str[3]];
    val = val * 16 + sj_hexstr_to_val_tbl[str[4]];
    val = val * 16 + sj_hexstr_to_val_tbl[str[5]];
    val = val * 16 + sj_hexstr_to_val_tbl[str[6]];
    return val;
}

/* ck becomes a tag: the header, then ck->len less the header's bytes of content */
void SJ_MakeTag(SJCK *ck, const Char8 *name)
{
    memset(ck->data, 0, ck->len);
    strncpy(ck->data, name, SJ_TAG_NAME_LEN);
    sj_val_to_hexstr(ck->len - SJ_TAG_HDR_SIZE, ck->data + SJ_TAG_LEN_OFS);
}

void SJ_GetTagContent(Char8 *tag, SJCK *ck)
{
    ck->data = tag + SJ_TAG_HDR_SIZE;
    ck->len = sj_hexstr_to_val(tag + SJ_TAG_LEN_OFS);
}

/* the tag called name among the tags in ck, stopping at one called endname (if given); NULL if not found */
Char8 *SJ_SearchTag(SJCK *ck, const Char8 *name, const Char8 *endname, SJCK *content)
{
    Char8 *tag;
    Char8 *end;

    content->data = NULL;
    content->len = 0;
    end = ck->data + ck->len;
    tag = ck->data;
    while (tag < end) {
        if (strncmp(tag, name, SJ_TAG_NAME_LEN) == 0) {
            SJ_GetTagContent(tag, content);
            break;
        }
        if (endname != NULL && strncmp(tag, endname, SJ_TAG_NAME_LEN) == 0) {
            return NULL;
        }
        tag += sj_hexstr_to_val(tag + SJ_TAG_LEN_OFS) + SJ_TAG_HDR_SIZE;
    }
    if (tag < end) {
        return tag;
    }
    return NULL;
}
