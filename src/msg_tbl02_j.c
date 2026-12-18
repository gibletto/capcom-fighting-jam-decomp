/* Shift-JIS; a trail byte 0x5C is written doubled, as MW reads it as an escape */
#include "msg_tbl.h"

static char *msg_com_tbl00[2] = { "俺に慈悲など期待しないことだ", 0 };
static char *msg_com_tbl01[3] = { "最後に立つのは…俺だ", "勘違いするな", 0 };
static char *msg_com_tbl02[3] = { "やめておけ", "お前の気合は全部上滑りだ", 0 };
static char *msg_com_tbl03[3] = { "戦う前から視線が泳いでいるようでは", "結果など問うべくもない", 0 };
static char *msg_com_tbl04[3] = { "勝負に賭けるものは命だ", "その気概がないものは負ける", 0 };
static char *msg_com_tbl05[3] = { "勝利か…ただそれだけで高揚できたのは", "いつが最後だったか", 0 };
static char *msg_com_tbl06[3] = { "不敗の存在などない", "言い換えれば常勝も存在しないという事だ", 0 };
static char *msg_com_tbl07[3] = { "あきらめるのか…それがいいだろう", "今のお前には勝つ要素がない", 0 };
static char *msg_vs_tbl00[3] = { "フッ…お前とは何度やっても", "完全に勝った気にはなれんな", 0 };
static char *msg_vs_tbl01[3] = { "世界がどんなに変わろうと", "俺達のやり方は変わらん", 0 };
static char *msg_vs_tbl02[3] = { "さっさと終わらせよう", "こんな茶番はうんざりだ", 0 };
static char *msg_vs_tbl03[3] = { "お前はお前のために戦え", "そのほうが覚悟が決まる", 0 };
static char *msg_vs_tbl04[3] = { "叩きのめしたところで貴様は懲りまい…", "引導を渡せればどんなに楽か", 0 };
static char *msg_vs_tbl05[3] = { "なんにせよ鍛錬はしたほうがいい", "世界を相手にする気ならな", 0 };
static char *msg_vs_tbl06[3] = { "悪い夢でも見ているようだ", "まさか恐竜退治するハメになるとはな", 0 };
static char *msg_vs_tbl07[3] = { "悪いがシーフードは", "訓練兵時代に食い飽きたよ", 0 };
static char *msg_vs_tbl08[3] = { "信念を貫くのは", "思ったよりも痛みを伴うものだ", 0 };
static char *msg_vs_tbl09[3] = { "あいにくだな…占いは都合のいいものしか", "信じないことにしている", 0 };
static char *msg_vs_tbl10[3] = { "相応の実力はあるようだな", "ならばこの差を理解して去れ", 0 };
static char *msg_vs_tbl11[2] = { "火の始末は自分でしておけよ", 0 };
static char *msg_vs_tbl12[3] = { "そんなに血が欲しいのならば", "病院か戦場に行けばいい", 0 };
static char *msg_vs_tbl13[3] = { "思ったよりもやるようだが", "まだまだサーカス芸の域を出んな", 0 };
static char *msg_vs_tbl14[3] = { "一人の意のままに動く国など", "遠からず破滅を迎える", 0 };
static char *msg_vs_tbl15[3] = { "御託を並べる間に", "蹴りのひとつでも放ったらどうだ", 0 };
static char *msg_vs_tbl16[3] = { "いい眼だ", "傷が癒えたらまた相手になってやる", 0 };
static char *msg_vs_tbl17[3] = { "支配欲ほどやっかいなものはない", "自分の実力すら見定められなくなる", 0 };
static char *msg_vs_tbl18[3] = { "不敗のうちは王にはなれない", "敗北を知ってこそ人を統べられる", 0 };
static char *msg_vs_tbl19[3] = { "潔く引くか…それがいい", "負けを知る者はさらに強くなれる", 0 };
static char *msg_vs_tbl20[3] = { "失ってみて初めて何が大事かを", "理解できることもある", 0 };
static char *msg_vs_tbl21[2] = { "ギリギリか…心臓に悪い戦いだ", 0 };
static char *msg_vs_tbl22[3] = { "何が目的か知らんが", "せいぜいふざけ過ぎるな", 0 };

char **msg_com_adr02_j[8] = {
    msg_com_tbl00, msg_com_tbl01, msg_com_tbl02, msg_com_tbl03,
    msg_com_tbl04, msg_com_tbl05, msg_com_tbl06, msg_com_tbl07,
};

char **msg_vs_adr02_j[23] = {
    msg_vs_tbl00, msg_vs_tbl01, msg_vs_tbl02, msg_vs_tbl03, msg_vs_tbl04, msg_vs_tbl05, msg_vs_tbl06, msg_vs_tbl07,
    msg_vs_tbl08, msg_vs_tbl09, msg_vs_tbl10, msg_vs_tbl11, msg_vs_tbl12, msg_vs_tbl13, msg_vs_tbl14, msg_vs_tbl15,
    msg_vs_tbl16, msg_vs_tbl17, msg_vs_tbl18, msg_vs_tbl19, msg_vs_tbl20, msg_vs_tbl21, msg_vs_tbl22,
};
