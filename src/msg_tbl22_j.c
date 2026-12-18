/* Shift-JIS; a trail byte 0x5C is written doubled, as MW reads it as an escape */
#include "msg_tbl.h"

static char *msg_com_tbl00[3] = { "どうにもトロいのう", "眠気を誘うではないか", 0 };
static char *msg_com_tbl01[3] = { "なかなかグッドジョブじゃ", "ツボを押さえたいい動きだったぞ", 0 };
static char *msg_com_tbl02[3] = { "わしの心は泣いておる…", "おぬしの不甲斐なさにのう！", 0 };
static char *msg_com_tbl03[2] = { "苦い…勝利じゃ…", 0 };
static char *msg_com_tbl04[3] = { "む…っ！", "なぜだか頭がうずくぞ…", 0 };
static char *msg_com_tbl05[3] = { "腹八分目と言うからのう", "このあたりで勘弁してやろうぞ", 0 };
static char *msg_com_tbl06[3] = { "のほほほ、ほほほ！", "笑いが止まらんとはこういう状態かの！", 0 };
static char *msg_com_tbl07[3] = { "さっきから何をやっておる！", "くすぐったいだけじゃ！", 0 };
static char *msg_vs_tbl00[3] = { "おぬしも大変じゃな", "もう何年も出ずっぱりじゃからのう", 0 };
static char *msg_vs_tbl01[3] = { "少なくともその蹴りじゃ", "ワシの足の裏にも及ばんな", 0 };
static char *msg_vs_tbl02[2] = { "しゃがみ続けでヒザが痛まぬか？", 0 };
static char *msg_vs_tbl03[3] = { "もう見せんでいい！", "おぬしの胸板は鳥肌が立つ！", 0 };
static char *msg_vs_tbl04[3] = { "邪な考えを巡らせておったか？", "ふふん！まるわかりじゃ！", 0 };
static char *msg_vs_tbl05[3] = { "こう言ってはなんだが…おぬし", "流行り廃りというものを考えんといかんぞ", 0 };
static char *msg_vs_tbl06[3] = { "…個性がなくてはこのご時世", "まともに生き残れんからな", 0 };
static char *msg_vs_tbl07[3] = { "もうちょっとこう", "絞り込むようにキュッと来れぬか？", 0 };
static char *msg_vs_tbl08[3] = { "真面目にやればやるほど", "裏目に出ることもあろう", 0 };
static char *msg_vs_tbl09[3] = { "妙な力を持っておるな", "運勢など占われてはかなわん…逃げるか", 0 };
static char *msg_vs_tbl10[3] = { "そんなに悔しいか？", "のほほほほほ！もっと笑ってやろう！", 0 };
static char *msg_vs_tbl11[3] = { "ガックシじゃよ", "真剣マジ失望じゃ！", 0 };
static char *msg_vs_tbl12[3] = { "魔界とやらに引きこもるがよい", "ま…いずれどの次元も騒々しくなるがな", 0 };
static char *msg_vs_tbl13[3] = { "く…首筋を噛むな！", "モニモニするではないか！", 0 };
static char *msg_vs_tbl14[3] = { "死ぬべき時に死ねぬほど", "マヌケなものはないぞ？ん？", 0 };
static char *msg_vs_tbl15[3] = { "小難しい言い回しの好きなヤツほど", "己の薄学にコンプレックスを持っとるのじゃ", 0 };
static char *msg_vs_tbl16[3] = { "…腹でも壊したか？", "辛気臭い顔をしおって", 0 };
static char *msg_vs_tbl17[3] = { "やめじゃ！！", "こんな高圧的なヤツとはやってられぬ！", 0 };
static char *msg_vs_tbl18[3] = { "こ…こっちを見上げるでない！", "キュンとするではないか！", 0 };
static char *msg_vs_tbl19[3] = { "たいして長くない人の一生", "忍んで沈むも弾けて散るも自由だがな", 0 };
static char *msg_vs_tbl20[3] = { "まあそう焦るでない", "ガッつく様は見ていて微笑ましいがの", 0 };
static char *msg_vs_tbl21[3] = { "ワシとて鬼ではない", "かと言って天使でもないぞ", 0 };
static char *msg_vs_tbl22[3] = { "たまにはこうして自分の欠点を", "見つめ直すのもよかろうて", 0 };

char **msg_com_adr22_j[8] = {
    msg_com_tbl00, msg_com_tbl01, msg_com_tbl02, msg_com_tbl03,
    msg_com_tbl04, msg_com_tbl05, msg_com_tbl06, msg_com_tbl07,
};

char **msg_vs_adr22_j[23] = {
    msg_vs_tbl00, msg_vs_tbl01, msg_vs_tbl02, msg_vs_tbl03, msg_vs_tbl04, msg_vs_tbl05, msg_vs_tbl06, msg_vs_tbl07,
    msg_vs_tbl08, msg_vs_tbl09, msg_vs_tbl10, msg_vs_tbl11, msg_vs_tbl12, msg_vs_tbl13, msg_vs_tbl14, msg_vs_tbl15,
    msg_vs_tbl16, msg_vs_tbl17, msg_vs_tbl18, msg_vs_tbl19, msg_vs_tbl20, msg_vs_tbl21, msg_vs_tbl22,
};
