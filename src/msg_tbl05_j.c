/* Shift-JIS; a trail byte 0x5C is written doubled, as MW reads it as an escape */
#include "msg_tbl.h"

static char *msg_com_tbl00[3] = { "絶対！次も勝負しようね！", "約束だよ！", 0 };
static char *msg_com_tbl01[3] = { "あたしにだって", "負けられない理由があるんだから！", 0 };
static char *msg_com_tbl02[3] = { "どう？楽しかったでしょ？", "だからやめられないんだよね！", 0 };
static char *msg_com_tbl03[3] = { "これもストリートファイト…だよね？", "そうだよね！？", 0 };
static char *msg_com_tbl04[3] = { "今日だけでも、すごい体験", "いっぱいしちゃった感じ", 0 };
static char *msg_com_tbl05[3] = { "あーっ！試すの忘れてた！！", "昨日、いい連携を思いついたのに！", 0 };
static char *msg_com_tbl06[3] = { "今度も負けないよ！", "…またやるのかって？当然でしょ！", 0 };
static char *msg_com_tbl07[3] = { "あまり実感ないけど…あたし", "少しは強くなってるのかな？", 0 };
static char *msg_vs_tbl00[3] = { "ヘヘ…今回はあたしの勝ちですね！", "当然次も負けませんよ！", 0 };
static char *msg_vs_tbl01[3] = { "実力以上に頑張らなきゃ…", "追いつくだけじゃダメですから！", 0 };
static char *msg_vs_tbl02[3] = { "あー…やっぱり緊張するなあ", "視線がものすごく鋭いんだもん", 0 };
static char *msg_vs_tbl03[3] = { "やっぱりアレかな？", "あたしも熊、倒しとかないとダメ？", 0 };
static char *msg_vs_tbl04[3] = { "卑怯だよ！思い通りにならないからって", "人の心を操るなんて！", 0 };
static char *msg_vs_tbl05[3] = { "訓練終わりっ！", "ごくろうさまでした！", 0 };
static char *msg_vs_tbl06[3] = { "勝った…よね？", "信じられないけど…ま、いっか", 0 };
static char *msg_vs_tbl07[3] = { "ズル…あ、ゴメンなさい", "浜辺の焼きソ\バを思い出しちゃって…", 0 };
static char *msg_vs_tbl08[3] = { "やったー！", "どう？かなり見切れたと思うけど！", 0 };
static char *msg_vs_tbl09[3] = { "あ、あたし占いとか予\言とか", "適当に流しちゃうから…気にしないですよ", 0 };
static char *msg_vs_tbl10[3] = { "あたしもあきらめは悪いほうだけど", "かりんさんにはかなわないよ", 0 };
static char *msg_vs_tbl11[3] = { "アチチ…あなたとはあんまり", "夏には会いたくないな", 0 };
static char *msg_vs_tbl12[3] = { "献血ならいいけど", "吸われちゃうのはイヤかも…", 0 };
static char *msg_vs_tbl13[3] = { "お、面白かった…けど…", "ステップが早すぎて、もうフラフラ…", 0 };
static char *msg_vs_tbl14[3] = { "はあー…なんだかむやみに神々しいから", "手をあわせたくなっちゃう", 0 };
static char *msg_vs_tbl15[3] = { "助けるとか救うとか言いながら", "斬りつけてくるなんて…もうメチャクチャ！", 0 };
static char *msg_vs_tbl16[3] = { "力比べなら負けただろうけど", "知恵と勇気でなんとか勝てたみたい", 0 };
static char *msg_vs_tbl17[3] = { "どうせ根拠なんかないんでしょ？", "口先じゃいくらでもエラくなれるし", 0 };
static char *msg_vs_tbl18[3] = { "怒って…ないよね？", "どうにも表\情が読みづらくて…", 0 };
static char *msg_vs_tbl19[3] = { "ちょっと聞いていい？…忍者って本当に", "自分が目立ってないと思ってるの？", 0 };
static char *msg_vs_tbl20[3] = { "ちょっと甘く見てたんじゃない？", "途中からすごく目つきが変わってたよ", 0 };
static char *msg_vs_tbl21[3] = { "なるように…なったね", "最後のほうは目で追えなくなったけど", 0 };
static char *msg_vs_tbl22[3] = { "あ…あの…お金持ちの女の子に", "知り合いはいませんか？", 0 };

char **msg_com_adr05_j[8] = {
    msg_com_tbl00, msg_com_tbl01, msg_com_tbl02, msg_com_tbl03,
    msg_com_tbl04, msg_com_tbl05, msg_com_tbl06, msg_com_tbl07,
};

char **msg_vs_adr05_j[23] = {
    msg_vs_tbl00, msg_vs_tbl01, msg_vs_tbl02, msg_vs_tbl03, msg_vs_tbl04, msg_vs_tbl05, msg_vs_tbl06, msg_vs_tbl07,
    msg_vs_tbl08, msg_vs_tbl09, msg_vs_tbl10, msg_vs_tbl11, msg_vs_tbl12, msg_vs_tbl13, msg_vs_tbl14, msg_vs_tbl15,
    msg_vs_tbl16, msg_vs_tbl17, msg_vs_tbl18, msg_vs_tbl19, msg_vs_tbl20, msg_vs_tbl21, msg_vs_tbl22,
};
