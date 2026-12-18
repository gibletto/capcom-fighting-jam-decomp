/* Shift-JIS; a trail byte 0x5C is written doubled, as MW reads it as an escape */
#include "msg_tbl.h"

static char *msg_com_tbl00[3] = {
    "ƒSƒSƒSƒSƒSƒScƒLƒRƒGƒkƒJHcƒSƒSƒSƒSƒSƒS",
    "ƒSƒSƒSƒScƒRƒŒƒ]ƒ_ƒCƒ`ƒmƒTƒPƒrcƒSƒSƒSƒS",
    0,
};
static char *msg_com_tbl01[3] = {
    "ƒSƒSƒSƒSƒSƒScƒeƒ“ƒnƒVƒ‹cƒSƒSƒSƒSƒSƒSƒS",
    "ƒSƒSƒSƒScƒ}ƒRƒgƒmƒnƒWƒƒƒmƒicƒSƒSƒSƒSƒS",
    0,
};
static char *msg_com_tbl02[3] = {
    "ƒSƒSƒSƒSƒScƒIƒƒJƒiƒ‹ƒ€ƒ{ƒEcƒSƒSƒSƒSƒS",
    "ƒSƒSƒSƒSƒScƒVƒVƒeƒNƒCƒ‹ƒxƒVcƒSƒSƒSƒSƒS",
    0,
};
static char *msg_com_tbl03[3] = {
    "ƒSƒSƒSƒSƒSƒScƒ„ƒƒeƒIƒPcƒSƒSƒSƒSƒSƒSƒS",
    "ƒSƒSƒSƒSƒScƒJƒ~ƒjƒnƒJƒeƒkcƒSƒSƒSƒSƒSƒS",
    0,
};
static char *msg_com_tbl04[3] = {
    "ƒSƒSƒSƒScƒCƒ}ƒiƒ‰cƒ}ƒjƒAƒEcƒSƒSƒSƒSƒS",
    "ƒSƒSƒSƒScƒuƒŒƒCƒ’ƒnƒWcƒTƒŒcƒSƒSƒSƒSƒS",
    0,
};
static char *msg_com_tbl05[3] = { "ƒ@@@ƒK@@ƒ`@ƒJƒ‰c", "@@@@@@cƒgƒNƒg@ƒ~@@ƒ^@@@@ƒJ", 0 };
static char *msg_com_tbl06[3] = {
    "ƒHƒIƒHƒIcƒ}ƒ_cƒ^ƒŠƒiƒCƒJHcƒIƒIƒHƒIƒI",
    "ƒIƒHƒHƒIƒHcƒCƒmƒ`ƒVƒ‰ƒYƒƒKcƒIƒHƒIƒHƒI",
    0,
};
static char *msg_com_tbl07[3] = {
    "ƒS@ƒH@@@cƒiƒ“ƒgƒCƒEc@ƒHƒH@@ƒH",
    "@@@ƒHƒI@@cƒ€ƒiƒVƒTc@@@@ƒI@ƒH",
    0,
};
static char *msg_vs_tbl00[3] = {
    "ƒSƒSƒSƒSƒSƒScƒkƒVƒmƒ`ƒJƒ‰cƒSƒSƒSƒSƒSƒS",
    "ƒSƒSƒSƒSƒScƒgƒNƒgƒAƒWƒƒbƒ^cƒSƒSƒSƒSƒS",
    0,
};
static char *msg_vs_tbl01[3] = {
    "ƒSƒSƒSƒSƒScƒCƒmƒ`ƒIƒVƒNƒocƒSƒSƒSƒSƒSƒS",
    "ƒSƒSƒSƒSƒSƒScƒRƒRƒ’ƒTƒŒcƒSƒSƒSƒSƒSƒSƒS",
    0,
};
static char *msg_vs_tbl02[3] = {
    "ƒSƒSƒSƒSƒScƒCƒJƒiƒ‹ƒ„ƒCƒoƒ‚cƒSƒSƒSƒSƒS",
    "ƒSƒSƒSƒSƒScƒƒKƒ~ƒjƒJƒiƒƒYcƒSƒSƒSƒSƒS",
    0,
};
static char *msg_vs_tbl03[3] = {
    "ƒSƒSƒSƒSƒScƒnƒKƒlƒmƒJƒ‰ƒ_cƒSƒSƒSƒSƒSƒS",
    "ƒSƒSƒSƒSƒScƒIƒ\\ƒ‹ƒ‹ƒjƒ^ƒ‰ƒYcƒSƒSƒSƒSƒS",
    0,
};
static char *msg_vs_tbl04[3] = {
    "ƒIƒHƒHƒIƒHƒIcƒNƒƒLƒnƒhƒEcƒIƒIƒHƒIƒHƒI",
    "ƒHƒIƒHƒIƒIcƒIƒmƒŒƒ’ƒƒbƒXcƒHƒIƒIƒHƒHƒH",
    0,
};
static char *msg_vs_tbl05[3] = {
    "ƒSƒSƒSƒSƒSƒScƒCƒ`ƒWƒ“ƒmcƒSƒSƒSƒSƒSƒSƒS",
    "ƒSƒSƒSƒSƒSƒScƒJƒ[ƒmƒSƒgƒNcƒSƒSƒSƒSƒSƒS",
    0,
};
static char *msg_vs_tbl06[3] = { "ƒN@@@@ƒ_@@ƒP@ƒ`ƒŒc", "@@@@@cƒ}ƒK@ƒC@ƒ‚@@ƒm@@@@ƒ", 0 };
static char *msg_vs_tbl07[3] = {
    "ƒSƒSƒSƒSƒSƒScƒƒLƒ}ƒGƒˆcƒSƒSƒSƒSƒSƒSƒS",
    "ƒSƒSƒSƒSƒScƒJƒ~ƒmƒSƒ[ƒ“ƒiƒŠcƒSƒSƒSƒSƒS",
    0,
};
static char *msg_vs_tbl08[3] = {
    "ƒSƒSƒSƒSƒSƒScƒJƒ~ƒnƒCƒ‹cƒSƒSƒSƒSƒSƒSƒS",
    "ƒSƒSƒSƒSƒScƒCƒ}ƒ‚ƒNƒ[ƒ“ƒjcƒSƒSƒSƒSƒSƒS",
    0,
};
static char *msg_vs_tbl09[3] = {
    "ƒSƒSƒSƒSƒSƒScƒIƒ\\ƒŒƒ‹ƒicƒSƒSƒSƒSƒSƒSƒS",
    "ƒSƒSƒSƒSƒScƒgƒLƒjƒ~ƒ’ƒ}ƒJƒZcƒSƒSƒSƒSƒS",
    0,
};
static char *msg_vs_tbl10[3] = {
    "ƒIƒIƒHƒIƒHƒIcƒƒKƒCƒJƒŠcƒHƒIƒHƒHƒIƒHƒH",
    "ƒHƒIƒIƒIƒHcƒeƒ“ƒ’ƒcƒNƒiƒŠcƒIƒIƒHƒIƒHƒI",
    0,
};
static char *msg_vs_tbl11[3] = {
    "@ƒH@ƒIƒH@cƒRƒ“ƒ‰ƒ“ƒmƒˆc@@@@ƒI@",
    "ƒS@@@@cƒXƒxƒ‹ƒXƒxƒiƒVc@ƒH@ƒI@@",
    0,
};
static char *msg_vs_tbl12[3] = {
    "ƒHƒIƒIƒHƒHƒHcƒ„ƒ~ƒjƒJƒGƒŒcƒHƒIƒIƒHƒHƒI",
    "ƒIƒHƒIƒHƒIƒHcƒkƒVƒmƒVƒƒjcƒIƒHƒHƒIƒHƒH",
    0,
};
static char *msg_vs_tbl13[3] = {
    "ƒSƒSƒSƒScƒtƒVƒeƒiƒIƒNƒbƒZƒYHcƒSƒSƒSƒS",
    "ƒSƒSƒSƒSƒSƒSƒScƒiƒ[ƒ_cƒSƒSƒSƒSƒSƒSƒSƒS",
    0,
};
static char *msg_vs_tbl14[3] = {
    "ƒSƒSƒSƒSƒScƒƒŒƒRƒ\\ƒKƒJƒ~cƒSƒSƒSƒSƒSƒS",
    "ƒSƒSƒSƒSƒScƒiƒ‰ƒuƒ‚ƒmƒiƒVcƒSƒSƒSƒSƒSƒS",
    0,
};
static char *msg_vs_tbl15[3] = {
    "ƒSƒSƒSƒSƒScƒkƒVƒjƒnƒ~ƒGƒkcƒSƒSƒSƒSƒSƒS",
    "ƒSƒSƒSƒSƒSƒScƒˆƒmƒRƒgƒƒŠcƒSƒSƒSƒSƒSƒS",
    0,
};
static char *msg_vs_tbl16[3] = {
    "ƒSƒSƒSƒSƒScƒƒYƒJƒCƒbƒRƒNcƒSƒSƒSƒSƒSƒS",
    "ƒSƒSƒSƒSƒScƒZƒCƒVƒ’ƒƒJƒccƒSƒSƒSƒSƒSƒS",
    0,
};
static char *msg_vs_tbl17[3] = { "ƒI@@@@ƒ@@ƒJ@ƒ‚ƒmƒc", "@@@@cƒCƒJƒŠ@ƒj@ƒt@@ƒŒ@@@@ƒˆ", 0 };
static char *msg_vs_tbl18[3] = {
    "ƒSƒSƒSƒSƒSƒSƒSƒScƒ†ƒPcƒSƒSƒSƒSƒSƒSƒSƒS",
    "ƒSƒSƒSƒSƒSƒScƒkƒVƒmƒ~ƒ`ƒ’cƒSƒSƒSƒSƒSƒS",
    0,
};
static char *msg_vs_tbl19[3] = {
    "ƒSƒSƒSƒSƒSƒSƒScƒtƒrƒ“ƒicƒSƒSƒSƒSƒSƒSƒS",
    "ƒSƒSƒSƒScƒIƒmƒŒƒ’ƒ‚ƒ^ƒkƒgƒncƒSƒSƒSƒSƒS",
    0,
};
static char *msg_vs_tbl20[3] = {
    "ƒSƒSƒSƒSƒSƒSƒScƒPƒCƒ\\ƒccƒSƒSƒSƒSƒSƒSƒS",
    "ƒSƒSƒSƒSƒScƒ\\ƒmƒEƒGƒ~ƒWƒ…ƒNcƒSƒSƒSƒSƒS",
    0,
};
static char *msg_vs_tbl21[3] = {
    "ƒIƒIƒHƒIƒHƒHcƒJƒCƒzƒEƒZƒˆcƒIƒHƒHƒIƒIƒH",
    "ƒHƒIƒHƒHƒHcƒ`ƒ’ƒƒ‹ƒRƒuƒVcƒHƒIƒHƒHƒHƒI",
    0,
};
static char *msg_vs_tbl22[3] = {
    "ƒS@@@@cƒ`ƒJƒ‰ƒnƒJƒŠƒkc@ƒI@@@@",
    "@ƒHƒI@cƒZƒcƒŠƒjƒ}ƒJƒZƒˆc@@ƒH@@ƒI",
    0,
};

char **msg_com_adr06_j[8] = {
    msg_com_tbl00, msg_com_tbl01, msg_com_tbl02, msg_com_tbl03,
    msg_com_tbl04, msg_com_tbl05, msg_com_tbl06, msg_com_tbl07,
};

char **msg_vs_adr06_j[23] = {
    msg_vs_tbl00, msg_vs_tbl01, msg_vs_tbl02, msg_vs_tbl03, msg_vs_tbl04, msg_vs_tbl05, msg_vs_tbl06, msg_vs_tbl07,
    msg_vs_tbl08, msg_vs_tbl09, msg_vs_tbl10, msg_vs_tbl11, msg_vs_tbl12, msg_vs_tbl13, msg_vs_tbl14, msg_vs_tbl15,
    msg_vs_tbl16, msg_vs_tbl17, msg_vs_tbl18, msg_vs_tbl19, msg_vs_tbl20, msg_vs_tbl21, msg_vs_tbl22,
};
