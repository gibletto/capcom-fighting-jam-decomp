/* Shift-JIS; a trail byte 0x5C is written doubled, as MW reads it as an escape */
#include "msg_tbl.h"

static char *msg_com_tbl00[3] = { "いっぱしの動き、してたつもりかい？", "笑うに笑えねえよな", 0 };
static char *msg_com_tbl01[3] = { "やっぱりその程度かい", "俺の見切りもかなり精度が上がったな", 0 };
static char *msg_com_tbl02[3] = { "おとなしくひっこんでな", "あんたじゃいろんな意味で役者不足だ", 0 };
static char *msg_com_tbl03[3] = { "帰るんなら、忘れ物するんじゃねえぞ", "変な負け惜しみとかな！", 0 };
static char *msg_com_tbl04[3] = { "どうにもタルいんだよな", "こっちもペースあわせるのに疲れるぜ", 0 };
static char *msg_com_tbl05[2] = { "あんたにゃケンカは向いてねえよ", 0 };
static char *msg_com_tbl06[3] = { "不幸をしょいこんだ顔はやめてくれ", "こっちまで暗くなる！", 0 };
static char *msg_com_tbl07[3] = { "間違いないのはこの戦力差さ", "偶然や幸運でひっくりかえる量じゃない", 0 };
static char *msg_vs_tbl00[3] = { "どうだい？", "いつまでもやられっぱなしじゃねえぜ！", 0 };
static char *msg_vs_tbl01[3] = { "あんたとは短くない付き合いだが", "闘うたびに威力が増すな…たいしたもんだ", 0 };
static char *msg_vs_tbl02[3] = { "戦法も古けりゃ技も古いな", "錆びつく前に研ぎ直しなよ", 0 };
static char *msg_vs_tbl03[3] = { "あんたの自慢話は痛いんだよな…", "あんまり長引かせたくないよ", 0 };
static char *msg_vs_tbl04[3] = { "悪い…結局あんたが何をしたいのか", "聞き忘れちまったよ", 0 };
static char *msg_vs_tbl05[3] = { "得意技ってのは複数持ってなきゃな", "あんたももっと手数を増やしな", 0 };
static char *msg_vs_tbl06[3] = { "こりゃ…異種じゃなく別生物だろ", "なんでもアリすぎだっての", 0 };
static char *msg_vs_tbl07[3] = { "いっそのこと料理されてみるか？", "みじめさに身も焦げるぜ", 0 };
static char *msg_vs_tbl08[3] = { "秘術だ奥義だって隠してないで", "さっさと使っちまいなよ", 0 };
static char *msg_vs_tbl09[3] = { "はっきりした事が言えないんなら", "思わせぶりな態度はやめて欲しいね", 0 };
static char *msg_vs_tbl10[3] = { "どうにもキツイね", "舌戦じゃかないそうもないな", 0 };
static char *msg_vs_tbl11[3] = { "で？「私を本気にさせたいようだな」か？", "初めから全開で来なって！", 0 };
static char *msg_vs_tbl12[3] = { "そんな意外そうな顔すんなよ", "あんたの認識が甘すぎたんだよ", 0 };
static char *msg_vs_tbl13[3] = { "…ふう…帽子で目線を隠せて助かった", "チラチラと落ち着かねえよ、まったく…", 0 };
static char *msg_vs_tbl14[3] = { "何にしても一人で国作ろうってのは", "無理があるんじゃないの？", 0 };
static char *msg_vs_tbl15[3] = { "人から注意されなかったかい？", "話はもっと簡潔にしろって", 0 };
static char *msg_vs_tbl16[3] = { "裏の裏…そのまた裏で正解か", "読み合いってのはいいよな", 0 };
static char *msg_vs_tbl17[3] = { "ヤバいよあんた…", "もうちょっとでアッチの世界だぜ", 0 };
static char *msg_vs_tbl18[3] = { "技術と根性…どっちも鍛えるなら", "バランスよくやらねえとな", 0 };
static char *msg_vs_tbl19[3] = { "くどくど言い訳しないヤツは好きだ", "また遊んでやろうって思えるよ", 0 };
static char *msg_vs_tbl20[3] = { "何もかもわかっている分", "先読みに苦労するぜ…", 0 };
static char *msg_vs_tbl21[3] = { "ふう…やっと倒れてくれたか", "少しは楽しもうって気になってくれよ", 0 };
static char *msg_vs_tbl22[3] = { "なんつーか…インコース高めを狙って", "大暴\投って感じだなアンタ", 0 };

char **msg_com_adr20_j[8] = {
    msg_com_tbl00, msg_com_tbl01, msg_com_tbl02, msg_com_tbl03,
    msg_com_tbl04, msg_com_tbl05, msg_com_tbl06, msg_com_tbl07,
};

char **msg_vs_adr20_j[23] = {
    msg_vs_tbl00, msg_vs_tbl01, msg_vs_tbl02, msg_vs_tbl03, msg_vs_tbl04, msg_vs_tbl05, msg_vs_tbl06, msg_vs_tbl07,
    msg_vs_tbl08, msg_vs_tbl09, msg_vs_tbl10, msg_vs_tbl11, msg_vs_tbl12, msg_vs_tbl13, msg_vs_tbl14, msg_vs_tbl15,
    msg_vs_tbl16, msg_vs_tbl17, msg_vs_tbl18, msg_vs_tbl19, msg_vs_tbl20, msg_vs_tbl21, msg_vs_tbl22,
};
