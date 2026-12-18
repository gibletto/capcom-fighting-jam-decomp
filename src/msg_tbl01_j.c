/* Shift-JIS; a trail byte 0x5C is written doubled, as MW reads it as an escape */
#include "msg_tbl.h"

static char *msg_com_tbl00[3] = { "それがあなたの限界よ", "必死な形相は隠せないわ", 0 };
static char *msg_com_tbl01[3] = { "本当に力を出し切っての結果？", "胸に手を当てて考えてごらんなさい", 0 };
static char *msg_com_tbl02[2] = { "護れるものがある強さよ", 0 };
static char *msg_com_tbl03[3] = { "勝つことは難しくない", "負けないことが重要なの", 0 };
static char *msg_com_tbl04[3] = { "迷ってもまた取り戻す", "その繰り返しがあたしを強くしたわ", 0 };
static char *msg_com_tbl05[3] = { "目を覚ませば？", "いまのあなたじゃ子供にだって勝てないわ", 0 };
static char *msg_com_tbl06[3] = { "見所あるかと思ったけど…", "あたしもまだまだね", 0 };
static char *msg_com_tbl07[3] = { "悔い改めてみる？", "手ほどきならしてあげるわよ", 0 };
static char *msg_vs_tbl00[3] = { "こうして勝ってもまたあなたは", "一回り強くなって戻ってくるのよね", 0 };
static char *msg_vs_tbl01[3] = { "こういうのって…やればやるほど", "自分のアラが見えるのね…", 0 };
static char *msg_vs_tbl02[3] = { "まだ足りないかしら？", "切れ味なら昔よりずっと増してるのよ", 0 };
static char *msg_vs_tbl03[3] = { "仕上げの一発は", "ちょっと延髄に決まりすぎたわね…", 0 };
static char *msg_vs_tbl04[3] = { "心を入れ替えた…ワケはないわよね", "しぶとさだけはたいしたものだけど", 0 };
static char *msg_vs_tbl05[3] = { "心配になるのよ…あなたを見てると", "無謀さがそっくりだもの", 0 };
static char *msg_vs_tbl06[3] = { "この勝負の感想なんて…", "「信じられない」以外に何があるの？", 0 };
static char *msg_vs_tbl07[3] = { "イカでも火星人でもいいけど", "あまり人通りの多い場所には出ないことね", 0 };
static char *msg_vs_tbl08[3] = { "あなたの一途さも相当厄介ね", "目標が漠然としすぎてるから余計だわ", 0 };
static char *msg_vs_tbl09[3] = { "あなた…何でもお見通しって顔だけど", "この結果も見えてたって言うの？", 0 };
static char *msg_vs_tbl10[3] = { "まだ足りない？", "敗北の味、何度も身体で覚えるといいわ", 0 };
static char *msg_vs_tbl11[3] = { "ご大層な物言いの割には", "あっけなく吹き飛んだものね", 0 };
static char *msg_vs_tbl12[3] = { "お誘いなら丁重に断らせていただくわ", "もう夜遊びってガラでもないもの", 0 };
static char *msg_vs_tbl13[3] = { "そんな眼で見てもダメ！", "…つ、連れてかないわよ！", 0 };
static char *msg_vs_tbl14[3] = { "あーバカらしい…中身のない相手に", "何をてこずってたのかしら", 0 };
static char *msg_vs_tbl15[3] = { "だから…何を言いたいのかわからないわ", "短く的確に要件だけしゃべりなさい", 0 };
static char *msg_vs_tbl16[3] = { "やってくれるじゃない", "あと少し体重をかけられたら、やられてたわ", 0 };
static char *msg_vs_tbl17[3] = { "誰もあなたに賛同などしないわ", "ましてや尊敬なんて…ね", 0 };
static char *msg_vs_tbl18[3] = { "命を賭ければ叶わない願いはない…", "あたしもそう思うわ", 0 };
static char *msg_vs_tbl19[3] = { "一切の感情を捨てる？", "あたしには無理な芸当だわ", 0 };
static char *msg_vs_tbl20[3] = { "敗因はわかるわよね？", "相手を見くびりすぎよ…毎度のことだけど", 0 };
static char *msg_vs_tbl21[3] = { "あたしにもまだ運はあるようね…", "正直かなり危なかったわ", 0 };
static char *msg_vs_tbl22[3] = { "あなた程度には勝っておかないと", "立場ってものがないわ", 0 };

char **msg_com_adr01_j[8] = {
    msg_com_tbl00, msg_com_tbl01, msg_com_tbl02, msg_com_tbl03,
    msg_com_tbl04, msg_com_tbl05, msg_com_tbl06, msg_com_tbl07,
};

char **msg_vs_adr01_j[23] = {
    msg_vs_tbl00, msg_vs_tbl01, msg_vs_tbl02, msg_vs_tbl03, msg_vs_tbl04, msg_vs_tbl05, msg_vs_tbl06, msg_vs_tbl07,
    msg_vs_tbl08, msg_vs_tbl09, msg_vs_tbl10, msg_vs_tbl11, msg_vs_tbl12, msg_vs_tbl13, msg_vs_tbl14, msg_vs_tbl15,
    msg_vs_tbl16, msg_vs_tbl17, msg_vs_tbl18, msg_vs_tbl19, msg_vs_tbl20, msg_vs_tbl21, msg_vs_tbl22,
};
