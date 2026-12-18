/* Shift-JIS; a trail byte 0x5C is written doubled, as MW reads it as an escape */
#include "msg_tbl.h"

static char *msg_com_tbl00[3] = { "暗黒はすぐそこに迫っている", "貴様も感じるだろう？…ククク", 0 };
static char *msg_com_tbl01[3] = { "恐怖や絶望など生ぬるい…", "全ての感情を、我が波動で凍らせてやるわ！", 0 };
static char *msg_com_tbl02[3] = { "我が力に屈服したか？", "ならば忠誠を示せ…死をもってな！", 0 };
static char *msg_com_tbl03[3] = { "貴様は思い違いをしている…", "私は悪魔などではない…それ以上の存在だ！", 0 };
static char *msg_com_tbl04[3] = { "してみろ、命乞いを…", "場合によっては助けなくもないぞ", 0 };
static char *msg_com_tbl05[3] = { "絶望を忌避することはない", "意外と心地よいものだぞ、アレは…フフフ", 0 };
static char *msg_com_tbl06[3] = { "まあ、楽しめたな", "褒美に生かしておいてやる", 0 };
static char *msg_com_tbl07[3] = { "人の持つ負の感情…それが", "サイコパワーの源だ", 0 };
static char *msg_vs_tbl00[3] = { "それが貴様の本当の力とは", "思いたくないのだがな…", 0 };
static char *msg_vs_tbl01[3] = { "鋭さが足りんぞ…憎しみを込めた蹴りで", "もっと楽しませろ！", 0 };
static char *msg_vs_tbl02[3] = { "歯ごたえがないな", "復讐すらまともに果たせぬ腰抜けめ！", 0 };
static char *msg_vs_tbl03[3] = { "そろそろ国と心中してみるか", "貴様もそれが本望だろう", 0 };
static char *msg_vs_tbl04[3] = { "ふん…影としての仕事は", "過不足なくこなせるようだな", 0 };
static char *msg_vs_tbl05[3] = { "戦いの果てに希望などない", "あるのは荒涼とした恐怖の地平だけだ", 0 };
static char *msg_vs_tbl06[3] = { "この私が獣ごときを恐れると思ったか？", "バカめ！", 0 };
static char *msg_vs_tbl07[3] = { "視界から失せろ", "見ているだけで不愉快になる", 0 };
static char *msg_vs_tbl08[3] = { "つまらん…武神の技も", "寝首をかくだけの児戯に成り下がったか", 0 };
static char *msg_vs_tbl09[2] = { "これ以上の反目は無意味だろう…互いにな", 0 };
static char *msg_vs_tbl10[3] = { "小娘と侮っておれば…許さんぞ", "次は無残な死を覚悟しておけ！", 0 };
static char *msg_vs_tbl11[3] = { "宇宙人とやらは好戦的なわりに", "あっけなく這いつくばるようだな", 0 };
static char *msg_vs_tbl12[3] = { "慇懃に振舞うのもいいが", "己の矮小さをこの際思い知れ", 0 };
static char *msg_vs_tbl13[3] = { "強くなりたいか？熊か狼あたりと", "掛け合わせてやってもいいぞ…フフフ", 0 };
static char *msg_vs_tbl14[3] = { "珍しい趣向ではあったが", "貴様の横柄な態度が気に食わん", 0 };
static char *msg_vs_tbl15[3] = { "…それで？", "フン！口が利けねばもう消沈か！", 0 };
static char *msg_vs_tbl16[3] = { "それで終わりか…期待はずれだな", "一瞬たりとも怯みもせぬわ", 0 };
static char *msg_vs_tbl17[3] = { "繰言は聞き飽きた", "そこで永遠に眠っていろ！", 0 };
static char *msg_vs_tbl18[3] = { "覚えておけ", "国を統べるのは絶対の悪のみだ", 0 };
static char *msg_vs_tbl19[3] = { "寝返るなら拒まんぞ", "利するうちは飼ってやる", 0 };
static char *msg_vs_tbl20[3] = { "底の知れた格闘技もどきに", "いつまでもつきあってられぬわ", 0 };
static char *msg_vs_tbl21[2] = { "老いたか…この程度とは心外だ", 0 };
static char *msg_vs_tbl22[3] = { "ソ\ウルパワーとも違うその力…何だ？", "…まあいい、どのみち敗者に用はない", 0 };

char **msg_com_adr04_j[8] = {
    msg_com_tbl00, msg_com_tbl01, msg_com_tbl02, msg_com_tbl03,
    msg_com_tbl04, msg_com_tbl05, msg_com_tbl06, msg_com_tbl07,
};

char **msg_vs_adr04_j[23] = {
    msg_vs_tbl00, msg_vs_tbl01, msg_vs_tbl02, msg_vs_tbl03, msg_vs_tbl04, msg_vs_tbl05, msg_vs_tbl06, msg_vs_tbl07,
    msg_vs_tbl08, msg_vs_tbl09, msg_vs_tbl10, msg_vs_tbl11, msg_vs_tbl12, msg_vs_tbl13, msg_vs_tbl14, msg_vs_tbl15,
    msg_vs_tbl16, msg_vs_tbl17, msg_vs_tbl18, msg_vs_tbl19, msg_vs_tbl20, msg_vs_tbl21, msg_vs_tbl22,
};
