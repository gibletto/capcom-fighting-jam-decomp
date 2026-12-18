/* Shift-JIS; a trail byte 0x5C is written doubled, as MW reads it as an escape */
#include "msg_tbl.h"

static char *msg_com_tbl00[3] = {
    "存在を否定する存在、その存在あるからこそ",
    "存在は存在足り、非存在の存在を認められる",
    0,
};
static char *msg_com_tbl01[3] = { "見たまえ…時は無情に敗者を苛み", "過去の記憶へと置き換えてゆく", 0 };
static char *msg_com_tbl02[2] = { "真理を前に萎縮したかね？", 0 };
static char *msg_com_tbl03[3] = { "難しく考えることはないのだよ", "そう…その瞳にこそ真実はある", 0 };
static char *msg_com_tbl04[3] = { "輪廻とは不思議なものだな", "死してなお不変…なんと魅惑に満ちた現象か", 0 };
static char *msg_com_tbl05[3] = { "さきほどの例に倣うなら、生存＝勝利とは", "いささか性急な結論となりはしないか？", 0 };
static char *msg_com_tbl06[3] = {
    "重ねた議論は報われず、費やした時間も",
    "戻らない…往々にして人生はそうなりがちだ",
    0,
};
static char *msg_com_tbl07[3] = { "後悔か…非常に興味をそそる感情だ", "ただ私にはそれを味わう資格がないな", 0 };
static char *msg_vs_tbl00[3] = { "ほう…格闘家とやらには", "真と偽が存在するわけか", 0 };
static char *msg_vs_tbl01[3] = { "君ほどの才媛だ", "この後の展開は容易に想像できよう？", 0 };
static char *msg_vs_tbl02[3] = { "激しい感情は精神を疲弊させるものだ", "翻ってそれは己の不利益となる", 0 };
static char *msg_vs_tbl03[3] = { "手段と目的はよく混濁するものだ", "はじめから一つにまとめれば良いものを", 0 };
static char *msg_vs_tbl04[3] = { "さて…どこまで話したかな", "そう「悪の対極は正義か？」という問いだね", 0 };
static char *msg_vs_tbl05[3] = { "簡単なことだ", "執着しなければいい…個体という容れ物に", 0 };
static char *msg_vs_tbl06[3] = { "予\定通りと安心すべきか", "変化なしと落胆すべきか…些細な悩みだが", 0 };
static char *msg_vs_tbl07[3] = { "一般的な解釈として", "君の容姿は好感度が高いとは言えないようだ", 0 };
static char *msg_vs_tbl08[3] = { "技術や知識の習得欲求は", "記憶の共有によって効率よく満たされる", 0 };
static char *msg_vs_tbl09[3] = { "ぜひとも教えて欲しいものだね", "ここに集いし者達の魂の行方を", 0 };
static char *msg_vs_tbl10[3] = { "薄氷の上に飾られた氷細工のような危うさ", "この世界を例えるならそんなところか", 0 };
static char *msg_vs_tbl11[3] = { "もう少し議論を重ねたかったが…", "今のままでは接点が見つからぬようだ", 0 };
static char *msg_vs_tbl12[3] = { "こう考えてはどうかな？", "敗北ではない、回帰である…と", 0 };
static char *msg_vs_tbl13[3] = { "そうなると困ったことになる", "君には撤退のほかに行動の選択肢がない", 0 };
static char *msg_vs_tbl14[3] = { "わかるかね？たった一つの存在が", "すべての存在と同化する…これぞ国家だ", 0 };
static char *msg_vs_tbl15[3] = { "コピーは劣化し、悪影響を及ぼすもの", "自然消滅を待ってもよかったのだがね", 0 };
static char *msg_vs_tbl16[3] = { "思い描いてみたまえ…世界に存在する", "あらゆる思念を共有できる素晴らしさを", 0 };
static char *msg_vs_tbl17[3] = { "幾多もの可能\性を考慮のうえ", "この結果に辿り着いた…実に明瞭だ", 0 };
static char *msg_vs_tbl18[3] = { "今の私は、沈みゆく太陽に溶ける水平線…", "愉悦とも寂寥ともいえぬ複雑な気分だよ", 0 };
static char *msg_vs_tbl19[3] = { "他者の意に沿うことに快楽を見出すなら", "君の未来はまさに薔薇色と言えよう", 0 };
static char *msg_vs_tbl20[3] = { "納得などしなくて良いのだ", "同化にはそんな手順は要らない", 0 };
static char *msg_vs_tbl21[3] = { "無駄ではなかったよ", "ほんの僅かだが「畏れ」を体感できた", 0 };
static char *msg_vs_tbl22[3] = { "…なるほど…確かにここは次元の歪む場所", "君が現れるのも必然というわけか", 0 };

char **msg_com_adr15_j[8] = {
    msg_com_tbl00, msg_com_tbl01, msg_com_tbl02, msg_com_tbl03,
    msg_com_tbl04, msg_com_tbl05, msg_com_tbl06, msg_com_tbl07,
};

char **msg_vs_adr15_j[23] = {
    msg_vs_tbl00, msg_vs_tbl01, msg_vs_tbl02, msg_vs_tbl03, msg_vs_tbl04, msg_vs_tbl05, msg_vs_tbl06, msg_vs_tbl07,
    msg_vs_tbl08, msg_vs_tbl09, msg_vs_tbl10, msg_vs_tbl11, msg_vs_tbl12, msg_vs_tbl13, msg_vs_tbl14, msg_vs_tbl15,
    msg_vs_tbl16, msg_vs_tbl17, msg_vs_tbl18, msg_vs_tbl19, msg_vs_tbl20, msg_vs_tbl21, msg_vs_tbl22,
};
