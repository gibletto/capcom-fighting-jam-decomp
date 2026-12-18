/* Shift-JIS; a trail byte 0x5C is written doubled, as MW reads it as an escape */
#include "msg_tbl.h"

static char *msg_com_tbl00[3] = { "俺を組み伏せたけりゃ", "腕力のほかにアタマも鍛えるんだな", 0 };
static char *msg_com_tbl01[3] = { "確かに熱かったぜ", "あんたの一撃は", 0 };
static char *msg_com_tbl02[3] = { "負けに酔っていたいなら", "いつまでもうずくまってな", 0 };
static char *msg_com_tbl03[3] = { "あんた程度に遅れをとっちゃ", "この先はないんでね", 0 };
static char *msg_com_tbl04[3] = { "…その目の光を消さなきゃ", "また会う日も来るさ", 0 };
static char *msg_com_tbl05[3] = { "みすぼらしい勝ち方なんかに", "興味はないんだ", 0 };
static char *msg_com_tbl06[3] = { "また闘うか…あんたもこれじゃ", "納得いかないんだろ", 0 };
static char *msg_com_tbl07[3] = { "俺は倒れねえよ", "痛みじゃ心は折れない", 0 };
static char *msg_vs_tbl00[3] = { "決着？…こんなもんじゃ付かないだろうさ", "あんたが一番良く知っている", 0 };
static char *msg_vs_tbl01[3] = { "恨みはないがキメさせてもらった", "あんたの蹴りはヤバイんでね", 0 };
static char *msg_vs_tbl02[3] = { "復讐でも、己の利益のためでもない", "…やらなきゃならないって気分になるんだ", 0 };
static char *msg_vs_tbl03[3] = { "なかなか面白かった", "リングの上なら客にも受けただろうぜ", 0 };
static char *msg_vs_tbl04[3] = { "悪だろうが正義だろうが", "誰に加担する気もない", 0 };
static char *msg_vs_tbl05[3] = { "楽しめる時期を過ぎてから", "本当の闘いが見えるんだぜ", 0 };
static char *msg_vs_tbl06[3] = { "なかなかのスリルだ", "金が取れる見世物だったな", 0 };
static char *msg_vs_tbl07[3] = { "色モノ相手にゃ", "こっちも常識を捨ててかからねえとな", 0 };
static char *msg_vs_tbl08[3] = { "不意を突くのは得意そうだな", "次は正面からやりあう力をつけてこい", 0 };
static char *msg_vs_tbl09[3] = { "勝つのは正しいヤツじゃない", "強いヤツだ", 0 };
static char *msg_vs_tbl10[3] = { "あんたが思っているほど", "世界は狭くないんだぜ", 0 };
static char *msg_vs_tbl11[3] = { "気にすることはない", "カン違いは誰にでもある", 0 };
static char *msg_vs_tbl12[3] = { "気分はどうだい", "たまには見下ろされるのもいいだろう", 0 };
static char *msg_vs_tbl13[3] = { "遊び相手なら他をあたりな", "根がマジメなもんでね", 0 };
static char *msg_vs_tbl14[3] = { "誰も闘わなけりゃ平和だろうが", "俺はゴメンだな", 0 };
static char *msg_vs_tbl15[3] = { "口先じゃ勝てないと解っただけでも", "収穫じゃないのか", 0 };
static char *msg_vs_tbl16[3] = { "我ながら組んでからの", "しぶとさには閉口するよ", 0 };
static char *msg_vs_tbl17[3] = { "剥き出しの敵意は", "かえって相手を高ぶらせるぜ", 0 };
static char *msg_vs_tbl18[3] = { "崇高な理念とやらも", "足元がふらついてては形無しだ", 0 };
static char *msg_vs_tbl19[3] = { "誰のための力だろうと", "使いこなすのは結局自分だ", 0 };
static char *msg_vs_tbl20[3] = { "連撃に頼りすぎだ", "小技を寄せ集めてもたいした威力じゃない", 0 };
static char *msg_vs_tbl21[3] = { "地獄にでも連れてこうってのか", "悪いがあんただけにしてくれ", 0 };
static char *msg_vs_tbl22[3] = { "扱いに困る女だ…", "何を考えているか解らん", 0 };

char **msg_com_adr16_j[8] = {
    msg_com_tbl00, msg_com_tbl01, msg_com_tbl02, msg_com_tbl03,
    msg_com_tbl04, msg_com_tbl05, msg_com_tbl06, msg_com_tbl07,
};

char **msg_vs_adr16_j[23] = {
    msg_vs_tbl00, msg_vs_tbl01, msg_vs_tbl02, msg_vs_tbl03, msg_vs_tbl04, msg_vs_tbl05, msg_vs_tbl06, msg_vs_tbl07,
    msg_vs_tbl08, msg_vs_tbl09, msg_vs_tbl10, msg_vs_tbl11, msg_vs_tbl12, msg_vs_tbl13, msg_vs_tbl14, msg_vs_tbl15,
    msg_vs_tbl16, msg_vs_tbl17, msg_vs_tbl18, msg_vs_tbl19, msg_vs_tbl20, msg_vs_tbl21, msg_vs_tbl22,
};
