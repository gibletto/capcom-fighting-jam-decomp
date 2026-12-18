/* Shift-JIS; a trail byte 0x5C is written doubled, as MW reads it as an escape */
#include "msg_tbl.h"

static char *msg_com_tbl00[2] = { "これぞ…武神流！！", 0 };
static char *msg_com_tbl01[2] = { "忍びの理、戦場にあり！", 0 };
static char *msg_com_tbl02[2] = { "己の力量…弁えるがよい", 0 };
static char *msg_com_tbl03[2] = { "捨身にて臨むが常…許されよ", 0 };
static char *msg_com_tbl04[2] = { "その眼では射抜けぬ…我が鉄心！", 0 };
static char *msg_com_tbl05[2] = { "精進めされよ！", 0 };
static char *msg_com_tbl06[2] = { "疾風のごとく屠るなり！", 0 };
static char *msg_com_tbl07[2] = { "これにて…御免！", 0 };
static char *msg_vs_tbl00[2] = { "拳に宿りし魂…確かに受けとめ申\した", 0 };
static char *msg_vs_tbl01[3] = { "ゆめゆめ油断めされるな…", "ここは悪しき波動に満ちてござる", 0 };
static char *msg_vs_tbl02[2] = { "音速…既に見切ってござる！", 0 };
static char *msg_vs_tbl03[3] = { "比類なき膂力は健在か…", "だが、勝負は拙者がもらった！", 0 };
static char *msg_vs_tbl04[3] = { "何故に憎しみを糧などに…", "いまだ理解が及ばぬ", 0 };
static char *msg_vs_tbl05[3] = { "風を聞き地を感じる…", "さすればおのずと次の一手が見える", 0 };
static char *msg_vs_tbl06[2] = { "人外の徒に加減はつけられぬ…許せ", 0 };
static char *msg_vs_tbl07[3] = { "目線を追うのがかくも困難とは…", "拙者も修行が足りぬようだ", 0 };
static char *msg_vs_tbl08[2] = { "またもあやかしか…不穏な", 0 };
static char *msg_vs_tbl09[3] = { "この気脈の乱れ…おぬしも感じておるか", "何が起ころうとしておるのか…", 0 };
static char *msg_vs_tbl10[3] = { "自負は驕りへとたやすく変わる…", "琢磨めされよ", 0 };
static char *msg_vs_tbl11[2] = { "武神の名に賭け、大過を正すべし！", 0 };
static char *msg_vs_tbl12[3] = { "去ぬがよい！", "人心を惑わす魍魎め！", 0 };
static char *msg_vs_tbl13[3] = { "残念ながら拙者は", "舞いは不得手…あいすまぬ…", 0 };
static char *msg_vs_tbl14[3] = { "おぬしの在るべき場所ではござらぬ", "墓所へと戻るがよかろう", 0 };
static char *msg_vs_tbl15[3] = { "己に勝つのが真の救い！", "余計な世話はいらぬ！", 0 };
static char *msg_vs_tbl16[3] = { "猛々しくも清冽な攻め…", "感服いたした", 0 };
static char *msg_vs_tbl17[2] = { "戦いを貶めるべからず！", 0 };
static char *msg_vs_tbl18[2] = { "入魂の太刀筋…見事なり！", 0 };
static char *msg_vs_tbl19[2] = { "影と影…交わるは切っ先のみ", 0 };
static char *msg_vs_tbl20[3] = { "面には線、線には点…", "迎え撃つための定石なり", 0 };
static char *msg_vs_tbl21[2] = { "速い…まさに羅刹！", 0 };
static char *msg_vs_tbl22[3] = { "善とも悪ともつかぬ不規則な波動…", "面妖な…", 0 };

char **msg_com_adr08_j[8] = {
    msg_com_tbl00, msg_com_tbl01, msg_com_tbl02, msg_com_tbl03,
    msg_com_tbl04, msg_com_tbl05, msg_com_tbl06, msg_com_tbl07,
};

char **msg_vs_adr08_j[23] = {
    msg_vs_tbl00, msg_vs_tbl01, msg_vs_tbl02, msg_vs_tbl03, msg_vs_tbl04, msg_vs_tbl05, msg_vs_tbl06, msg_vs_tbl07,
    msg_vs_tbl08, msg_vs_tbl09, msg_vs_tbl10, msg_vs_tbl11, msg_vs_tbl12, msg_vs_tbl13, msg_vs_tbl14, msg_vs_tbl15,
    msg_vs_tbl16, msg_vs_tbl17, msg_vs_tbl18, msg_vs_tbl19, msg_vs_tbl20, msg_vs_tbl21, msg_vs_tbl22,
};
