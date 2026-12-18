/* Shift-JIS; a trail byte 0x5C is written doubled, as MW reads it as an escape */
#include "msg_tbl.h"

static char *msg_com_tbl00[3] = { "今宵の月は実に見事だ…", "わななく血のたぎりを優しく癒す", 0 };
static char *msg_com_tbl01[3] = { "闘いとはかくあるべきだな", "そうは思わんか？", 0 };
static char *msg_com_tbl02[3] = { "その気になれば貴様など", "一瞬でチリにできる…自惚れるな", 0 };
static char *msg_com_tbl03[3] = { "さて…興も尽きた", "今宵はここまでとしよう", 0 };
static char *msg_com_tbl04[3] = { "宴を楽しむ猶予\なき者は去れ…", "目障りだ", 0 };
static char *msg_com_tbl05[3] = { "あくまで余興に過ぎない", "メインディッシュは君ではないのでね", 0 };
static char *msg_com_tbl06[3] = { "さて…君の血の香を", "じっくり確かめるとするか", 0 };
static char *msg_com_tbl07[3] = { "貴様程度には揺るがせぬ", "王たるものの矜持が許さん", 0 };
static char *msg_vs_tbl00[3] = { "貴様に欠けているもの…それは", "勝利に対する揺るがない執念だ", 0 };
static char *msg_vs_tbl01[3] = { "我がしもべとなり永遠の夜を生きるか…", "さもなくば甘美なる死を", 0 };
static char *msg_vs_tbl02[3] = { "負の心は人を酔わせる媚薬だ", "貴様もそれを否定はできまい", 0 };
static char *msg_vs_tbl03[3] = { "理解できぬのなら言ってやろう", "貴様は負けたのだ、完全にな", 0 };
static char *msg_vs_tbl04[3] = { "中途半端な悪は身を滅ぼすぞ", "より高次な存在によってな…", 0 };
static char *msg_vs_tbl05[3] = { "あきらめたまえ…もう君には", "希望の朝は訪れぬのだよ", 0 };
static char *msg_vs_tbl06[3] = { "原始に還るがいい", "無礼な輩とはこれ以上付き合えん", 0 };
static char *msg_vs_tbl07[3] = { "下等とはまさに", "貴様のためにある言葉だ", 0 };
static char *msg_vs_tbl08[3] = { "さんざん走り回った挙句がこれか", "無駄な時間を過ごしたな", 0 };
static char *msg_vs_tbl09[2] = { "予\言してみろ…お前の数分後をな", 0 };
static char *msg_vs_tbl10[3] = { "フフ…その射抜くような視線も", "例外なく恐怖に塗り替えられる", 0 };
static char *msg_vs_tbl11[3] = { "こんな結果もいいものだろう？", "退屈で死ぬよりはいくらかマシだ", 0 };
static char *msg_vs_tbl12[3] = { "もし鏡に映るなら", "こんな気分なのかも知れんな", 0 };
static char *msg_vs_tbl13[3] = { "解せんな…媚を売り近づいたところで", "人間どもに何の価値もない", 0 };
static char *msg_vs_tbl14[3] = { "そのザマでは王などと呼べるまい", "砂と化し朽ち果てるがいい", 0 };
static char *msg_vs_tbl15[3] = { "格の違いを思い知ったか", "魔を統べるのはこの私だ！", 0 };
static char *msg_vs_tbl16[3] = { "よもやこの結果を", "偶然などと言うまいな", 0 };
static char *msg_vs_tbl17[3] = { "そうだ…そうして黙っていろ", "世迷い言をがなられると気分を害する", 0 };
static char *msg_vs_tbl18[3] = { "呪いはお前の奥深くを蝕んでいる", "あきらめて楽しんではどうかね", 0 };
static char *msg_vs_tbl19[3] = { "兵に甘んずるか…私には", "耐えられたものではないな", 0 };
static char *msg_vs_tbl20[3] = { "ほう…まだ自制を保つか", "いつ恐怖に引きつるか見届けてやろう", 0 };
static char *msg_vs_tbl21[3] = { "この次元から去れ…", "貴様からは危うい波動を感じる", 0 };
static char *msg_vs_tbl22[3] = { "貴様…何を考えている", "あちらの世界では物足りぬというのか", 0 };

char **msg_com_adr12_j[8] = {
    msg_com_tbl00, msg_com_tbl01, msg_com_tbl02, msg_com_tbl03,
    msg_com_tbl04, msg_com_tbl05, msg_com_tbl06, msg_com_tbl07,
};

char **msg_vs_adr12_j[23] = {
    msg_vs_tbl00, msg_vs_tbl01, msg_vs_tbl02, msg_vs_tbl03, msg_vs_tbl04, msg_vs_tbl05, msg_vs_tbl06, msg_vs_tbl07,
    msg_vs_tbl08, msg_vs_tbl09, msg_vs_tbl10, msg_vs_tbl11, msg_vs_tbl12, msg_vs_tbl13, msg_vs_tbl14, msg_vs_tbl15,
    msg_vs_tbl16, msg_vs_tbl17, msg_vs_tbl18, msg_vs_tbl19, msg_vs_tbl20, msg_vs_tbl21, msg_vs_tbl22,
};
