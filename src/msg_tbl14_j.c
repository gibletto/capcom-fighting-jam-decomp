/* Shift-JIS; a trail byte 0x5C is written doubled, as MW reads it as an escape */
#include "msg_tbl.h"

static char *msg_com_tbl00[3] = { "またまた降臨臨臨", "たまたま勝利利利", 0 };
static char *msg_com_tbl01[3] = { "神の力をあがめよめよめよ", "これ以上ないほどあがめよめよめよ", 0 };
static char *msg_com_tbl02[3] = { "我が声をきけきけきけ", "耳で体で心できけきけきけ", 0 };
static char *msg_com_tbl03[3] = { "心配はいらぬらぬらぬ", "我が魂は不変なりなりなり", 0 };
static char *msg_com_tbl04[3] = { "予\言をおろそかにするなるなるな", "割と良く当たるのだのだのだ", 0 };
static char *msg_com_tbl05[3] = { "死を恐れる心なくばくばくば", "生を尊ぶ心もなしなしなし", 0 };
static char *msg_com_tbl06[3] = { "世界とは真に不思議なものものもの", "何が起こるかわからぬらぬらぬ", 0 };
static char *msg_com_tbl07[3] = { "次元のゆがみと混在を感じるじるじる", "だいたい５つほど感じるじるじる", 0 };
static char *msg_vs_tbl00[3] = { "お前の魂は不快ではないないない", "再びの謁見を許そうそうそう", 0 };
static char *msg_vs_tbl01[3] = { "平穏を望むかむかむか", "ならば我に隷属せよせよせよ", 0 };
static char *msg_vs_tbl02[3] = { "民の嘆きは我が力力力", "民の祈りは我が命命命", 0 };
static char *msg_vs_tbl03[3] = { "我に肉なしなしなし", "されど力にかげりなしなしなし", 0 };
static char *msg_vs_tbl04[3] = { "正邪は問わぬわぬわぬ", "ただ絶対であれあれあれ", 0 };
static char *msg_vs_tbl05[3] = { "命賭して信じよじよじよ", "されば望み叶わんわんわん", 0 };
static char *msg_vs_tbl06[3] = { "称えよえよえよ", "吠えずに称えよえよえよ", 0 };
static char *msg_vs_tbl07[3] = { "そこにひざまずけずけずけ", "無理でもひざまずけずけずけ", 0 };
static char *msg_vs_tbl08[3] = { "武神とは何ぞやぞやぞや", "この世に神は我ただひとりとりとり", 0 };
static char *msg_vs_tbl09[3] = { "真理を見通す力は我ひとりとりとり", "余計な詮索はやめよめよめよ", 0 };
static char *msg_vs_tbl10[2] = { "王は生まれながらに高貴なりなりなり", 0 };
static char *msg_vs_tbl11[3] = { "王に服従をちかえかえかえ", "信心あらば永遠の庇護を約束するするする", 0 };
static char *msg_vs_tbl12[3] = { "邪念は去れ去れ去れ", "高貴なる王の御前ぞ前ぞ前ぞ", 0 };
static char *msg_vs_tbl13[3] = { "お前はダメだメだメだ", "尊敬の念が足りんりんりん", 0 };
static char *msg_vs_tbl14[3] = { "神を謀るかるかるか", "その包帯をとれとれとれ", 0 };
static char *msg_vs_tbl15[3] = { "真に魂を救うは我が慈悲のみのみのみ", "これすなわち無償の愛愛愛", 0 };
static char *msg_vs_tbl16[3] = { "祈りこそ救済への道道道", "敗者はもれなく祈るがよいよいよい", 0 };
static char *msg_vs_tbl17[3] = { "誠の慈愛持つものはのはのは", "誇示せずとも民はしたがうがうがう", 0 };
static char *msg_vs_tbl18[3] = { "民の心掴むにはにはには", "唯一絶対の存在になる他なしなしなし", 0 };
static char *msg_vs_tbl19[3] = { "主君を違えるなるなるな", "眼前の光こそ救いなりなりなり", 0 };
static char *msg_vs_tbl20[3] = { "王は寛容なりなりなり", "多少の暴\言は赦す赦す赦す", 0 };
static char *msg_vs_tbl21[3] = { "光あれあれあれ", "聖なる道を照らせらせらせ", 0 };
static char *msg_vs_tbl22[3] = { "王として命ずるずるずる", "復活の邪魔をするでないないない", 0 };

char **msg_com_adr14_j[8] = {
    msg_com_tbl00, msg_com_tbl01, msg_com_tbl02, msg_com_tbl03,
    msg_com_tbl04, msg_com_tbl05, msg_com_tbl06, msg_com_tbl07,
};

char **msg_vs_adr14_j[23] = {
    msg_vs_tbl00, msg_vs_tbl01, msg_vs_tbl02, msg_vs_tbl03, msg_vs_tbl04, msg_vs_tbl05, msg_vs_tbl06, msg_vs_tbl07,
    msg_vs_tbl08, msg_vs_tbl09, msg_vs_tbl10, msg_vs_tbl11, msg_vs_tbl12, msg_vs_tbl13, msg_vs_tbl14, msg_vs_tbl15,
    msg_vs_tbl16, msg_vs_tbl17, msg_vs_tbl18, msg_vs_tbl19, msg_vs_tbl20, msg_vs_tbl21, msg_vs_tbl22,
};
