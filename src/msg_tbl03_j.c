/* Shift-JIS; a trail byte 0x5C is written doubled, as MW reads it as an escape */
#include "msg_tbl.h"

static char *msg_com_tbl00[3] = { "筋肉の真実！", "すなわち世界の真実！", 0 };
static char *msg_com_tbl01[3] = { "うち震えよ！", "この力こそ革命の骨心！", 0 };
static char *msg_com_tbl02[3] = { "ガハハハハハ！", "大国家にたてつくから、そうなる！", 0 };
static char *msg_com_tbl03[2] = { "小技でどうにかなる胸板ではない！", 0 };
static char *msg_com_tbl04[3] = { "感動せぬか？", "このシルエットの完璧さに！", 0 };
static char *msg_com_tbl05[3] = { "お前もよくやった！", "ただ相手がとことん悪かったな！", 0 };
static char *msg_com_tbl06[3] = { "努力は認めよう", "あと１００倍頑張れ！さらに頑張れ！", 0 };
static char *msg_com_tbl07[3] = { "なにを遠慮している？", "もっとガツンと、ゴリゴリッと来い！", 0 };
static char *msg_vs_tbl00[3] = { "まわりは奇怪なヤツらばかりだが", "お前はまともで安心したぞ", 0 };
static char *msg_vs_tbl01[3] = { "ふむ…戦いはこうでなくてはな！", "さすがに稚拙な技はひとつもなかった", 0 };
static char *msg_vs_tbl02[3] = { "毎日のトレーニングは決して欠かさぬ！", "常にお前達の百歩先を行っとるわけだ！", 0 };
static char *msg_vs_tbl03[2] = { "どうだ…息苦しさを耐え抜いたぞ！", 0 };
static char *msg_vs_tbl04[3] = { "まだなんとかパワーにこだわるか！", "今時小学生でも信じとらんぞ！", 0 };
static char *msg_vs_tbl05[3] = { "そうだ！その根性があればおまえも", "冬のシベリア越えが可能\だ！", 0 };
static char *msg_vs_tbl06[3] = { "口から炎を吐くヤツなぞ", "珍しくもなんともない！", 0 };
static char *msg_vs_tbl07[3] = { "無い関節すらもキメ打つ！", "それがオレのプロレスセンスだ！", 0 };
static char *msg_vs_tbl08[3] = { "技術や経験も大事だが", "勝負を決めるのはやはり信念だ！", 0 };
static char *msg_vs_tbl09[3] = { "つまりはこういうことだな", "「運命は健全な肉体によって開かれる」と", 0 };
static char *msg_vs_tbl10[3] = { "余裕の表\情というものは", "勝ってからこそ映える！解ったか！", 0 };
static char *msg_vs_tbl11[3] = { "ビルスクの灼熱の高炉とて", "我が胸板を焦がすことはできん！", 0 };
static char *msg_vs_tbl12[3] = { "吸えるものなら吸ってみろ！", "オオカミとて歯が立つものか！", 0 };
static char *msg_vs_tbl13[3] = { "ペッペッ…お前の毛は", "ヒゲと胸毛によく絡むな…！", 0 };
static char *msg_vs_tbl14[3] = { "国家元首を名乗るなら", "国民の尊敬をいやというほど集めねばな！", 0 };
static char *msg_vs_tbl15[3] = { "よーく考えてみろ！", "オレが説法を素直に聞くように見えるか？", 0 };
static char *msg_vs_tbl16[3] = { "おまえからは魂のたぎりを感じるぞ", "このままいいレスラーに育てよ！", 0 };
static char *msg_vs_tbl17[3] = { "お前の主張はよくわかる！", "ただ誰も同意はせんだろう！", 0 };
static char *msg_vs_tbl18[3] = { "むう！いかんな！", "そんなしかめっ面では観客も恐がる！", 0 };
static char *msg_vs_tbl19[3] = { "素顔を見なくとも解るぞ", "お前も人知れぬ苦労が絶えんのだな！", 0 };
static char *msg_vs_tbl20[3] = { "いきがるのは早いぞ！", "あと１０年鍛え直してこい！", 0 };
static char *msg_vs_tbl21[3] = { "なんだ…かなりの豪腕かと思いきや", "崩れ出すとあっけないな", 0 };
static char *msg_vs_tbl22[3] = { "さっきからヒラヒラと…", "落ち着きのないやつめ！", 0 };

char **msg_com_adr03_j[8] = {
    msg_com_tbl00, msg_com_tbl01, msg_com_tbl02, msg_com_tbl03,
    msg_com_tbl04, msg_com_tbl05, msg_com_tbl06, msg_com_tbl07,
};

char **msg_vs_adr03_j[23] = {
    msg_vs_tbl00, msg_vs_tbl01, msg_vs_tbl02, msg_vs_tbl03, msg_vs_tbl04, msg_vs_tbl05, msg_vs_tbl06, msg_vs_tbl07,
    msg_vs_tbl08, msg_vs_tbl09, msg_vs_tbl10, msg_vs_tbl11, msg_vs_tbl12, msg_vs_tbl13, msg_vs_tbl14, msg_vs_tbl15,
    msg_vs_tbl16, msg_vs_tbl17, msg_vs_tbl18, msg_vs_tbl19, msg_vs_tbl20, msg_vs_tbl21, msg_vs_tbl22,
};
