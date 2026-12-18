/* Shift-JIS; a trail byte 0x5C is written doubled, as MW reads it as an escape */
#include "msg_tbl.h"

static char *msg_com_tbl00[3] = { "目をそらしてはダメ", "敗けたからこそ、あなたは変われるわ", 0 };
static char *msg_com_tbl01[3] = { "運命の河は遡れない", "だけど流れを変えることはできる", 0 };
static char *msg_com_tbl02[2] = { "落ち着きなさい…邪気に囚われるわ", 0 };
static char *msg_com_tbl03[3] = { "勝利とは結果…", "あなたは過程を急ぎすぎている…", 0 };
static char *msg_com_tbl04[3] = { "とても強い意志を感じる", "今にも崩れそうな危ういバランスで…", 0 };
static char *msg_com_tbl05[2] = { "嘆くのは、成すべきことを成してからよ", 0 };
static char *msg_com_tbl06[3] = { "心荒ぶれば、気脈乱れる…", "身に染みてわかったはず", 0 };
static char *msg_com_tbl07[3] = { "ソ\ウルパワーの継承者として", "…退くわけにはいかない！", 0 };
static char *msg_vs_tbl00[3] = { "あなたを導く幾多の邂逅…", "まるで引き寄せる力があるかのようね", 0 };
static char *msg_vs_tbl01[3] = { "ずいぶんと自然体になったわね…", "新しい目的のおかげかしら", 0 };
static char *msg_vs_tbl02[3] = { "捨て去るのは無理でも", "別の何かに置き換えればいいんだわ", 0 };
static char *msg_vs_tbl03[3] = { "愚直と切り捨ててしまえない輝きが", "あなたにはある…素晴らしいことよ", 0 };
static char *msg_vs_tbl04[3] = { "…問題はもう…私達だけのものじゃ", "なくなってしまったようね…", 0 };
static char *msg_vs_tbl05[3] = { "本当に不思議な子…", "私にもあなたの行く末は正しく読めないわ", 0 };
static char *msg_vs_tbl06[3] = { "そう…おとなしくなさい", "あなたの本質は紳士なのだから", 0 };
static char *msg_vs_tbl07[3] = { "生きているうちは", "思惑通りにいかない事のほうが多いのよ", 0 };
static char *msg_vs_tbl08[3] = { "警戒しなくても良いわ", "害をなすつもりは少しもないから", 0 };
static char *msg_vs_tbl09[3] = { "こんな鏡像がまだ…", "やはり…位相のずれが？", 0 };
static char *msg_vs_tbl10[3] = { "冷静さを保ちつづけるのは", "いかにあなたでも難しかったようね", 0 };
static char *msg_vs_tbl11[3] = { "これで終わりにしてもらえれば", "私もずいぶん楽になるのだけれど…", 0 };
static char *msg_vs_tbl12[3] = { "意外？そうかしら", "途中からはこの結果が見えていたはず", 0 };
static char *msg_vs_tbl13[3] = { "できることならここから去りなさい", "命はひとつしかないのだから…", 0 };
static char *msg_vs_tbl14[3] = { "幻を見るかのような目は少し残念ね", "私とて普通の人間なのよ", 0 };
static char *msg_vs_tbl15[3] = { "感じるわ…逆巻く怨嗟の念を", "これは一体…？", 0 };
static char *msg_vs_tbl16[3] = { "いつかあなたにもわかるわ", "この勝負のもたらした意味が", 0 };
static char *msg_vs_tbl17[3] = { "勝つことだけに固執していては", "真理を見逃すことになるわよ", 0 };
static char *msg_vs_tbl18[3] = { "さあ眠りなさい…", "あなたは疲れているわ、想像以上にね", 0 };
static char *msg_vs_tbl19[3] = { "肉体はとっくに限界なのに", "顔色も変えないなんて…すごい精神力ね", 0 };
static char *msg_vs_tbl20[3] = { "私でよければ", "また手ほどきをしてあげましょう", 0 };
static char *msg_vs_tbl21[3] = { "…収斂された純粋な殺意…", "いえ…相手を凌駕しようと求める心…？", 0 };
static char *msg_vs_tbl22[3] = { "今はまだ構\成要素が複雑すぎる…", "詮索はもう少し淀みを越えてからね", 0 };

char **msg_com_adr09_j[8] = {
    msg_com_tbl00, msg_com_tbl01, msg_com_tbl02, msg_com_tbl03,
    msg_com_tbl04, msg_com_tbl05, msg_com_tbl06, msg_com_tbl07,
};

char **msg_vs_adr09_j[23] = {
    msg_vs_tbl00, msg_vs_tbl01, msg_vs_tbl02, msg_vs_tbl03, msg_vs_tbl04, msg_vs_tbl05, msg_vs_tbl06, msg_vs_tbl07,
    msg_vs_tbl08, msg_vs_tbl09, msg_vs_tbl10, msg_vs_tbl11, msg_vs_tbl12, msg_vs_tbl13, msg_vs_tbl14, msg_vs_tbl15,
    msg_vs_tbl16, msg_vs_tbl17, msg_vs_tbl18, msg_vs_tbl19, msg_vs_tbl20, msg_vs_tbl21, msg_vs_tbl22,
};
