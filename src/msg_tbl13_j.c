/* Shift-JIS; a trail byte 0x5C is written doubled, as MW reads it as an escape */
#include "msg_tbl.h"

static char *msg_com_tbl00[3] = { "勝つのはキモチがいいよね！", "だってスッキリするもん！", 0 };
static char *msg_com_tbl01[3] = { "踊ってよー！", "そんなんじゃ全然足りないよー！", 0 };
static char *msg_com_tbl02[3] = { "さー行こ！え？", "一緒に遊んでくれるんじゃないの？", 0 };
static char *msg_com_tbl03[3] = { "そーねえ、キミの場合は", "チョッと笑顔がわざとらしいかな", 0 };
static char *msg_com_tbl04[3] = { "そのカオ…痛そうね", "今日はもう帰ったほうがいいかも", 0 };
static char *msg_com_tbl05[2] = { "もっと、パーっとやってみたら？", 0 };
static char *msg_com_tbl06[3] = { "真剣にやってるからって", "笑顔を忘れちゃダメなんだよ！", 0 };
static char *msg_com_tbl07[3] = { "眠ーい…あ！べつに", "今の勝負がってコトじゃないから！", 0 };
static char *msg_vs_tbl00[3] = { "アナタって強いけど…", "踊りは苦手そうだよね？", 0 };
static char *msg_vs_tbl01[3] = { "もしかして…くすぐったがり屋さん？", "サワサワすると、嫌そうだったから…", 0 };
static char *msg_vs_tbl02[3] = { "ゴメンね…痛かった？", "そんなにニラまないで", 0 };
static char *msg_vs_tbl03[3] = { "どっちかってゆーと…あなたって", "アタシたちの仲間かも！", 0 };
static char *msg_vs_tbl04[3] = { "あんまり偉そうにしてると", "友達いなくなっちゃうよ", 0 };
static char *msg_vs_tbl05[3] = { "エヘヘ…楽しかったね！", "また一緒に踊れたらいいな", 0 };
static char *msg_vs_tbl06[3] = { "確かアナタって…キョーリューだっけ？", "じゃ、もう何千万年も生きてるんだね", 0 };
static char *msg_vs_tbl07[3] = { "ううう…なんだかヌルヌルするよお", "早く乾かさなきゃ", 0 };
static char *msg_vs_tbl08[3] = { "素早く動くんだったら", "たぶんアタシのほうが得意だよ！", 0 };
static char *msg_vs_tbl09[3] = { "いーなあ…そんな風に", "ミステリアスでゴージャスになりたーい", 0 };
static char *msg_vs_tbl10[3] = { "さっきから何笑ってたの？", "…そんなにアタシ、変？", 0 };
static char *msg_vs_tbl11[2] = { "まぶしすぎてニガテなのよね、あなたって", 0 };
static char *msg_vs_tbl12[3] = { "いつだって真剣よ！", "だって踊りは、アタシの生きがいだもん！", 0 };
static char *msg_vs_tbl13[3] = { "途中でどっちがどっちだか", "わかんなくなりそうだったよお…", 0 };
static char *msg_vs_tbl14[3] = { "仲間が欲しいんだったら", "素直にそう言えばいいのに", 0 };
static char *msg_vs_tbl15[3] = { "確かにアタマはそんなに良くないけど", "楽しいコトを楽しいって言えるだけで充分よ", 0 };
static char *msg_vs_tbl16[3] = { "気合、入れすぎちゃった？", "少しカオが怒ってたみたい", 0 };
static char *msg_vs_tbl17[3] = { "勢いはスゴかったけど…", "結局、何言ってたのかわかんなかったナ", 0 };
static char *msg_vs_tbl18[3] = { "…トモダチになれると思ったのに", "そんなに強く斬らなくたっていいじゃん！", 0 };
static char *msg_vs_tbl19[3] = { "もっと楽しくやろうよ", "お面なんか取っちゃって、ね？", 0 };
static char *msg_vs_tbl20[3] = { "キミからはなんかイイ匂いがするね", "…お魚と油とショーユと…あと何だっけ", 0 };
static char *msg_vs_tbl21[3] = { "あう…疲れたよお", "ピョンピョンして捕まらないんだもん", 0 };
static char *msg_vs_tbl22[3] = { "キレーな髪ね…うらやましいな", "あたしのってホラ、くせっ毛だから", 0 };

char **msg_com_adr13_j[8] = {
    msg_com_tbl00, msg_com_tbl01, msg_com_tbl02, msg_com_tbl03,
    msg_com_tbl04, msg_com_tbl05, msg_com_tbl06, msg_com_tbl07,
};

char **msg_vs_adr13_j[23] = {
    msg_vs_tbl00, msg_vs_tbl01, msg_vs_tbl02, msg_vs_tbl03, msg_vs_tbl04, msg_vs_tbl05, msg_vs_tbl06, msg_vs_tbl07,
    msg_vs_tbl08, msg_vs_tbl09, msg_vs_tbl10, msg_vs_tbl11, msg_vs_tbl12, msg_vs_tbl13, msg_vs_tbl14, msg_vs_tbl15,
    msg_vs_tbl16, msg_vs_tbl17, msg_vs_tbl18, msg_vs_tbl19, msg_vs_tbl20, msg_vs_tbl21, msg_vs_tbl22,
};
