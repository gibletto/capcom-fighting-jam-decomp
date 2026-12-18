/* Shift-JIS; a trail byte 0x5C is written doubled, as MW reads it as an escape */
#include "msg_tbl.h"

static char *msg_com_tbl00[3] = { "いつどんな時でも", "拳は磨くことができる！", 0 };
static char *msg_com_tbl01[2] = { "目指すものがある…それが大切なことだ", 0 };
static char *msg_com_tbl02[2] = { "勝利の、その先に！", 0 };
static char *msg_com_tbl03[3] = { "最強でも、不敗でもない", "…答えを見つけてみせる！", 0 };
static char *msg_com_tbl04[2] = { "必殺の威力、その身に刻んだか！", 0 };
static char *msg_com_tbl05[3] = { "きっとまた会える…", "お前となら、もう一度！", 0 };
static char *msg_com_tbl06[2] = { "渾身の一撃…確かに受け取った！", 0 };
static char *msg_com_tbl07[3] = { "いつでもかかってこい", "俺は逃げも隠れもしない！", 0 };
static char *msg_vs_tbl00[3] = { "ある意味…この影を乗り越えることが", "生涯の目的かも知れない", 0 };
static char *msg_vs_tbl01[3] = { "やはり強いな", "だからこそ倒しがいもある！", 0 };
static char *msg_vs_tbl02[3] = { "その切れ味に負けぬ拳を", "俺も磨きつづけよう", 0 };
static char *msg_vs_tbl03[3] = { "力は活かすもの", "見せつけるだけではだめだ", 0 };
static char *msg_vs_tbl04[3] = { "お前もわかっているんだろう？", "俺は決して屈服しない事を", 0 };
static char *msg_vs_tbl05[3] = { "その痛みは必ず君を強くする", "怯まずに這い上がれ！", 0 };
static char *msg_vs_tbl06[3] = { "打ち破れぬ壁はない…", "鍛えつづけた歳月が教えてくれた", 0 };
static char *msg_vs_tbl07[3] = { "手数では遅れをとったが", "なんとか勝利をつかめたようだ", 0 };
static char *msg_vs_tbl08[3] = { "また…闘おう", "お前がそれを望むのならば", 0 };
static char *msg_vs_tbl09[3] = { "闘いの中に苦しみもあるだろう", "しかし俺は、それでも前に進みたいんだ", 0 };
static char *msg_vs_tbl10[3] = { "眼を開くことだな", "君は足元が見えていない", 0 };
static char *msg_vs_tbl11[3] = { "惑わされはしない…", "共に過ごしたこの拳に誓って", 0 };
static char *msg_vs_tbl12[3] = { "最後の一滴まで", "この血、たぎらせるまで！", 0 };
static char *msg_vs_tbl13[3] = { "冷静さを備えれば", "君はもっといいファイターになる", 0 };
static char *msg_vs_tbl14[3] = { "ただ真っ直ぐに", "己の行く道を見定めるのみ！", 0 };
static char *msg_vs_tbl15[3] = { "小難しい話はよしてくれ", "言うべきことは拳で語ればいい", 0 };
static char *msg_vs_tbl16[3] = { "そうだ…そこから立ち上がってこい", "お前はまだ敗けたわけじゃない", 0 };
static char *msg_vs_tbl17[3] = { "すさまじい気迫だった…", "これが執念の生み出す力なのか", 0 };
static char *msg_vs_tbl18[3] = { "その純粋な力を保てるならば", "どんな理不尽さも跳ね返せるだろう", 0 };
static char *msg_vs_tbl19[3] = { "言葉は…要らないか", "いずれまた会おう", 0 };
static char *msg_vs_tbl20[3] = { "幾千幾万と拳を交えれば", "わずかな違いが重みとなってわかる", 0 };
static char *msg_vs_tbl21[3] = { "これで終わるはずがない…", "いつか拳の砕ける日まで！", 0 };
static char *msg_vs_tbl22[3] = { "俺はいつでも全力だ", "余計な勘繰りなど要らないさ", 0 };

char **msg_com_adr00_j[8] = {
    msg_com_tbl00, msg_com_tbl01, msg_com_tbl02, msg_com_tbl03,
    msg_com_tbl04, msg_com_tbl05, msg_com_tbl06, msg_com_tbl07,
};

char **msg_vs_adr00_j[23] = {
    msg_vs_tbl00, msg_vs_tbl01, msg_vs_tbl02, msg_vs_tbl03, msg_vs_tbl04, msg_vs_tbl05, msg_vs_tbl06, msg_vs_tbl07,
    msg_vs_tbl08, msg_vs_tbl09, msg_vs_tbl10, msg_vs_tbl11, msg_vs_tbl12, msg_vs_tbl13, msg_vs_tbl14, msg_vs_tbl15,
    msg_vs_tbl16, msg_vs_tbl17, msg_vs_tbl18, msg_vs_tbl19, msg_vs_tbl20, msg_vs_tbl21, msg_vs_tbl22,
};
