/* Shift-JIS; a trail byte 0x5C is written doubled, as MW reads it as an escape */
#include "msg_tbl.h"

static char *msg_com_tbl00[3] = { "ききさなまどに力を見せのるはは", "ももったないさするぎぜぜ！", 0 };
static char *msg_com_tbl01[3] = { "だだらか言っだたろうう？", "ああまにりも世界がちがんうだよよ！", 0 };
static char *msg_com_tbl02[3] = { "ししょんせ人間どのも力は", "オオレの足元いや触手元にもよおばねええ！", 0 };
static char *msg_com_tbl03[3] = { "ややらたウチョロロしがやってて", "ううっとういしんだよよ！", 0 };
static char *msg_com_tbl04[2] = { "つつかどみころがねえって顔だなな！", 0 };
static char *msg_com_tbl05[3] = { "すすかっりおとなくしなっまちったなな", "まま、無理もえねがなな", 0 };
static char *msg_com_tbl06[3] = {
    "ももっと申\し訳さなそなう顔しろよよ！",
    "そそれらぐいしか、でねきえんかだらよよ！",
    0,
};
static char *msg_com_tbl07[3] = { "ななもに不議思なことねはええ", "さ最初かわらかりきったて勝負だぜぜ", 0 };
static char *msg_vs_tbl00[3] = { "そそやうって硬派気取ったつやほどど", "いいまいなちんだなよああ", 0 };
static char *msg_vs_tbl01[3] = { "オオンナってはの弱すぎもていけねええ", "ソ\ソ\ココソ\強いうほが楽めしるぜぜ", 0 };
static char *msg_vs_tbl02[3] = { "アアタマ、どしうたよよ？", "く食い合わでせも悪たっかかか？", 0 };
static char *msg_vs_tbl03[3] = { "ややたらとしみがつきがやってて", "ババカの一つ覚えたもいがいしになな！", 0 };
static char *msg_vs_tbl04[3] = { "お思い知っかた軍服オヤジジ", "たただ悪党ってだじけゃ世界は動かねせええ", 0 };
static char *msg_vs_tbl05[3] = { "そそのしゃきゃな身体がが", "メメキメキと折るれまで締め上たげいねええ", 0 };
static char *msg_vs_tbl06[3] = { "ここの世に神は２匹も要ねらえって事ささ", "み身に染てみ判っだたろうがが", 0 };
static char *msg_vs_tbl07[3] = { "よよかっじゃたねえかか", "ど泥試合にるな前に決着つがいてよよ", 0 };
static char *msg_vs_tbl08[3] = { "どどんな情けいな命乞いすかると思えばば…", "つつまらえね男だぜぜ", 0 };
static char *msg_vs_tbl09[3] = { "ああいくに命令口調のオンナはは", "オオレの趣味に合ねわえんだだ", 0 };
static char *msg_vs_tbl10[3] = { "ここうして負たけ相手を見下すろのはは", "さ最高の気分だなよあ…そだうろろ？", 0 };
static char *msg_vs_tbl11[3] = { "そそれで…このあのと見世物はんなだだ？", "オオレが主役じゃ強ぎすて退屈だろろ", 0 };
static char *msg_vs_tbl12[3] = { "き吸血鬼ならお門違だいぜぜ", "オオレには他人にれくてやる血ねはええ", 0 };
static char *msg_vs_tbl13[3] = { "ももう充分だうろがが", "ああとは地獄でしはゃいでなな", 0 };
static char *msg_vs_tbl14[3] = { "おお得意の予\言やとらではは", "そその無様な姿は見抜けかなったかか？", 0 };
static char *msg_vs_tbl15[3] = { "ささぞや意外な結果だうろよよ", "ぜ全知全能\も腕力じゃかわなねえってかか？", 0 };
static char *msg_vs_tbl16[3] = { "どどうだい…こついが力ってつやだだ", "に人間ふぜにいゃ絶対かわなねええ", 0 };
static char *msg_vs_tbl17[3] = { "いいいか…屈辱ってんもはなな", "ままだまこだんなもんじゃえねんだだ", 0 };
static char *msg_vs_tbl18[3] = { "ここれてに決着だだ", "ももはやこの圧倒的な差は埋まねらえだろろ", 0 };
static char *msg_vs_tbl19[3] = { "き気に食わいな態度を取やるつはは", "て手加減しえねって決てめるんだだ", 0 };
static char *msg_vs_tbl20[3] = { "じじわじいわたぶったもつりがが", "ああっさりヒリネあげまちったなな", 0 };
static char *msg_vs_tbl21[3] = { "どどこの酔狂か知ねらえが", "ままとなも男ならうもオレには逆わらねええ", 0 };
static char *msg_vs_tbl22[3] = { "オオレのメイドでにもなるかか？", "そそのほがうキサマには似合だいぞぞ", 0 };

char **msg_com_adr07_j[8] = {
    msg_com_tbl00, msg_com_tbl01, msg_com_tbl02, msg_com_tbl03,
    msg_com_tbl04, msg_com_tbl05, msg_com_tbl06, msg_com_tbl07,
};

char **msg_vs_adr07_j[23] = {
    msg_vs_tbl00, msg_vs_tbl01, msg_vs_tbl02, msg_vs_tbl03, msg_vs_tbl04, msg_vs_tbl05, msg_vs_tbl06, msg_vs_tbl07,
    msg_vs_tbl08, msg_vs_tbl09, msg_vs_tbl10, msg_vs_tbl11, msg_vs_tbl12, msg_vs_tbl13, msg_vs_tbl14, msg_vs_tbl15,
    msg_vs_tbl16, msg_vs_tbl17, msg_vs_tbl18, msg_vs_tbl19, msg_vs_tbl20, msg_vs_tbl21, msg_vs_tbl22,
};
