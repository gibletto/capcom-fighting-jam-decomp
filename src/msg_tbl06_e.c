/* The overseas discs' English winners' lines (see msg_tbl.h); Shift-JIS punctuation as octal escapes */
#include "msg_tbl.h"

static char *msg_com_tbl00[3] = {
    "Grrr...     Can't you hear it?     ...Grrr",
    "Grr...    The cries of the Earth?   ...Grr",
    0,
};
static char *msg_com_tbl01[3] = {
    "Grrr\201\143  You cannot touch he who  \201\143Grrr",
    "Grr\201\143   soars across the heavens!  \201\143Grr",
    0,
};
static char *msg_com_tbl02[3] = {
    "Rrr\201\143 How foolish to have challenged me!",
    "Go now and wallow in your regret! \201\143Rrr",
    0,
};
static char *msg_com_tbl03[3] = { "Rrr...     Give up now!     ...Rrr", "You stand no chance against a god!", 0 };
static char *msg_com_tbl04[3] = {
    "Grrr\201\143    You still have time    \201\143Grr",
    "to admit your foolishness and apologize!",
    0,
};
static char *msg_com_tbl05[3] = {
    "Bear       witness...      to         my",
    "   awesome...                 power!",
    0,
};
static char *msg_com_tbl06[3] = {
    "Rrr...    Still want to fight?    ...Rrr",
    "Rrr... Don't you value your own life?",
    0,
};
static char *msg_com_tbl07[3] = {
    "Grrr...     I feel nothing but   ...Grrr",
    "Grrr...         emptiness       ...Grrr",
    0,
};
static char *msg_vs_tbl00[1] = { 0 };
static char *msg_vs_tbl01[1] = { 0 };
static char *msg_vs_tbl02[1] = { 0 };
static char *msg_vs_tbl03[1] = { 0 };
static char *msg_vs_tbl04[1] = { 0 };
static char *msg_vs_tbl05[1] = { 0 };
static char *msg_vs_tbl06[1] = { 0 };
static char *msg_vs_tbl07[1] = { 0 };
static char *msg_vs_tbl08[1] = { 0 };
static char *msg_vs_tbl09[1] = { 0 };
static char *msg_vs_tbl10[1] = { 0 };
static char *msg_vs_tbl11[1] = { 0 };
static char *msg_vs_tbl12[1] = { 0 };
static char *msg_vs_tbl13[1] = { 0 };
static char *msg_vs_tbl14[1] = { 0 };
static char *msg_vs_tbl15[1] = { 0 };
static char *msg_vs_tbl16[1] = { 0 };
static char *msg_vs_tbl17[1] = { 0 };
static char *msg_vs_tbl18[1] = { 0 };
static char *msg_vs_tbl19[1] = { 0 };
static char *msg_vs_tbl20[1] = { 0 };
static char *msg_vs_tbl21[1] = { 0 };
static char *msg_vs_tbl22[1] = { 0 };

char **msg_com_adr06[8] = {
    msg_com_tbl00, msg_com_tbl01, msg_com_tbl02, msg_com_tbl03,
    msg_com_tbl04, msg_com_tbl05, msg_com_tbl06, msg_com_tbl07,
};

char **msg_vs_adr06[23] = {
    msg_vs_tbl00, msg_vs_tbl01, msg_vs_tbl02, msg_vs_tbl03, msg_vs_tbl04, msg_vs_tbl05, msg_vs_tbl06, msg_vs_tbl07,
    msg_vs_tbl08, msg_vs_tbl09, msg_vs_tbl10, msg_vs_tbl11, msg_vs_tbl12, msg_vs_tbl13, msg_vs_tbl14, msg_vs_tbl15,
    msg_vs_tbl16, msg_vs_tbl17, msg_vs_tbl18, msg_vs_tbl19, msg_vs_tbl20, msg_vs_tbl21, msg_vs_tbl22,
};
