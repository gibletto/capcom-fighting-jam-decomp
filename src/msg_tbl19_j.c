/* Shift-JIS; a trail byte 0x5C is written doubled, as MW reads it as an escape */
#include "msg_tbl.h"

static char *msg_com_tbl00[2] = { "「影に生き…影に死す者の定め」", 0 };
static char *msg_com_tbl01[2] = { "「朽ちて屍…拾うもの無し」", 0 };
static char *msg_com_tbl02[2] = { "「天魔…伏滅」", 0 };
static char *msg_com_tbl03[2] = { "「流刃…闇を斬り魔を穿つ」", 0 };
static char *msg_com_tbl04[2] = { "「無心…此れ武心なり」", 0 };
static char *msg_com_tbl05[2] = { "「克己…召されよ」", 0 };
static char *msg_com_tbl06[2] = { "「討魔…成すは天命」", 0 };
static char *msg_com_tbl07[2] = { "「身命…主君に捧ぐ」", 0 };
static char *msg_vs_tbl00[2] = { "「盛年…重ねて来らず」", 0 };
static char *msg_vs_tbl01[2] = { "「断行…鬼神も避く」", 0 };
static char *msg_vs_tbl02[2] = { "「一期…捧ぐは使命」", 0 };
static char *msg_vs_tbl03[2] = { "「必中…忍びの基」", 0 };
static char *msg_vs_tbl04[2] = { "「悪行…煉獄にて悔いよ」", 0 };
static char *msg_vs_tbl05[2] = { "「桜花…散らすは惜しし」", 0 };
static char *msg_vs_tbl06[2] = { "「怨嗟の声…地獄で嗄らせ」", 0 };
static char *msg_vs_tbl07[2] = { "「醜悪…その一言に尽きし」", 0 };
static char *msg_vs_tbl08[2] = { "「義憤…我が身を奮う」", 0 };
static char *msg_vs_tbl09[2] = { "「運…天に在り」", 0 };
static char *msg_vs_tbl10[2] = { "「月に群雲…花に風」", 0 };
static char *msg_vs_tbl11[2] = { "「散華…厭わず」", 0 };
static char *msg_vs_tbl12[2] = { "「仏心…汝には無用」", 0 };
static char *msg_vs_tbl13[2] = { "「凱歌…暇なし」", 0 };
static char *msg_vs_tbl14[2] = { "「隠滅…汝の定め」", 0 };
static char *msg_vs_tbl15[2] = { "「悪鬼…闇に滅す」", 0 };
static char *msg_vs_tbl16[2] = { "「浮生…夢の如し」", 0 };
static char *msg_vs_tbl17[2] = { "「玉…磨かざれば光なし」", 0 };
static char *msg_vs_tbl18[2] = { "「栄華…必衰」", 0 };
static char *msg_vs_tbl19[2] = { "「忠義…全うするが掟」", 0 };
static char *msg_vs_tbl20[2] = { "「百計…愚策なり」", 0 };
static char *msg_vs_tbl21[2] = { "「瞬刻…決するに充分」", 0 };
static char *msg_vs_tbl22[2] = { "「心眼…汝の真否を問う」", 0 };

char **msg_com_adr19_j[8] = {
    msg_com_tbl00, msg_com_tbl01, msg_com_tbl02, msg_com_tbl03,
    msg_com_tbl04, msg_com_tbl05, msg_com_tbl06, msg_com_tbl07,
};

char **msg_vs_adr19_j[23] = {
    msg_vs_tbl00, msg_vs_tbl01, msg_vs_tbl02, msg_vs_tbl03, msg_vs_tbl04, msg_vs_tbl05, msg_vs_tbl06, msg_vs_tbl07,
    msg_vs_tbl08, msg_vs_tbl09, msg_vs_tbl10, msg_vs_tbl11, msg_vs_tbl12, msg_vs_tbl13, msg_vs_tbl14, msg_vs_tbl15,
    msg_vs_tbl16, msg_vs_tbl17, msg_vs_tbl18, msg_vs_tbl19, msg_vs_tbl20, msg_vs_tbl21, msg_vs_tbl22,
};
