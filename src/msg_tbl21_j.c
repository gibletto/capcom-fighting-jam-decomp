/* Shift-JIS; a trail byte 0x5C is written doubled, as MW reads it as an escape */
#include "msg_tbl.h"

static char *msg_com_tbl00[2] = { "確乎不抜！", 0 };
static char *msg_com_tbl01[2] = { "剛毅果断！", 0 };
static char *msg_com_tbl02[2] = { "古今独歩！", 0 };
static char *msg_com_tbl03[2] = { "刻苦勉励！", 0 };
static char *msg_com_tbl04[2] = { "獅子奮迅！", 0 };
static char *msg_com_tbl05[2] = { "千万無量！", 0 };
static char *msg_com_tbl06[2] = { "大悟徹底！", 0 };
static char *msg_com_tbl07[2] = { "鉄心石腸！", 0 };
static char *msg_vs_tbl00[2] = { "悲歌慷慨！", 0 };
static char *msg_vs_tbl01[2] = { "天壌無窮！", 0 };
static char *msg_vs_tbl02[2] = { "万代不易！", 0 };
static char *msg_vs_tbl03[2] = { "百尺竿頭！", 0 };
static char *msg_vs_tbl04[2] = { "暴\虎馮河！", 0 };
static char *msg_vs_tbl05[2] = { "不惜身命！", 0 };
static char *msg_vs_tbl06[2] = { "蛙鳴蝉噪！", 0 };
static char *msg_vs_tbl07[2] = { "百鬼夜行！", 0 };
static char *msg_vs_tbl08[2] = { "狂瀾怒涛！", 0 };
static char *msg_vs_tbl09[2] = { "鎧袖一触！", 0 };
static char *msg_vs_tbl10[2] = { "意気軒昂！", 0 };
static char *msg_vs_tbl11[2] = { "広大無辺！", 0 };
static char *msg_vs_tbl12[2] = { "活殺自在！", 0 };
static char *msg_vs_tbl13[2] = { "金甌無欠！", 0 };
static char *msg_vs_tbl14[2] = { "疾風迅雷！", 0 };
static char *msg_vs_tbl15[2] = { "幕天席地！", 0 };
static char *msg_vs_tbl16[2] = { "抜山蓋世！", 0 };
static char *msg_vs_tbl17[2] = { "天下無双！", 0 };
static char *msg_vs_tbl18[2] = { "才気煥発！", 0 };
static char *msg_vs_tbl19[2] = { "卓爾不群！", 0 };
static char *msg_vs_tbl20[2] = { "鶏鳴狗盗！", 0 };
static char *msg_vs_tbl21[2] = { "不即不離！", 0 };
static char *msg_vs_tbl22[2] = { "有為転変！", 0 };

char **msg_com_adr21_j[8] = {
    msg_com_tbl00, msg_com_tbl01, msg_com_tbl02, msg_com_tbl03,
    msg_com_tbl04, msg_com_tbl05, msg_com_tbl06, msg_com_tbl07,
};

char **msg_vs_adr21_j[23] = {
    msg_vs_tbl00, msg_vs_tbl01, msg_vs_tbl02, msg_vs_tbl03, msg_vs_tbl04, msg_vs_tbl05, msg_vs_tbl06, msg_vs_tbl07,
    msg_vs_tbl08, msg_vs_tbl09, msg_vs_tbl10, msg_vs_tbl11, msg_vs_tbl12, msg_vs_tbl13, msg_vs_tbl14, msg_vs_tbl15,
    msg_vs_tbl16, msg_vs_tbl17, msg_vs_tbl18, msg_vs_tbl19, msg_vs_tbl20, msg_vs_tbl21, msg_vs_tbl22,
};
