/* Shift-JIS; a trail byte 0x5C is written doubled, as MW reads it as an escape */
#include "msg_tbl.h"

static char *msg_com_tbl00[3] = { "我が庭は過ごしやすいかね？", "多少なら暴\れてもかまわんよ", 0 };
static char *msg_com_tbl01[3] = { "このバラエティーの豊かさはどうだ！", "玉石混交かも知れんが、楽しめる！", 0 };
static char *msg_com_tbl02[3] = { "野望を持つものはいい", "思わぬハプニングを期待できるからな", 0 };
static char *msg_com_tbl03[3] = { "荘厳なる星々の煌きに", "君も賛歌を奉げたまえ", 0 };
static char *msg_com_tbl04[3] = { "ここでは私がルールだ", "例外は残念ながら認められない", 0 };
static char *msg_com_tbl05[3] = { "楽しんでくれたまえ", "私にとっては僅かな時間だが", 0 };
static char *msg_com_tbl06[3] = { "こうでもしないと、やりきれぬのだ", "私の永い人生、起伏がなさすぎるのでね", 0 };
static char *msg_com_tbl07[3] = { "おっと…つい楽しみすぎた", "命があれば、また会おう", 0 };
static char *msg_vs_tbl00[3] = { "我が永遠の記憶の片隅に", "わずかでも君の存在が留まればよいが", 0 };
static char *msg_vs_tbl01[3] = { "無数の戦いのなかでも", "ベスト百万に数えられるいい勝負だった", 0 };
static char *msg_vs_tbl02[3] = { "まあこんなものだろう", "２、３０秒程度は楽しめたかな", 0 };
static char *msg_vs_tbl03[3] = { "格闘家という種族の多くは", "己の力量を過分に見積もる癖があるな", 0 };
static char *msg_vs_tbl04[3] = { "人間は役職や肩書きにこだわるようだが", "それを得て何か利するのかね？", 0 };
static char *msg_vs_tbl05[3] = { "蒼穹に広がる群雲…満天の夜空を覆う星…", "どうかね？死の前の爽やかな光景は", 0 };
static char *msg_vs_tbl06[3] = { "ああ失礼…ゴミかと思ったよ", "もう用はない、早くそこをどいてくれ", 0 };
static char *msg_vs_tbl07[3] = { "君がうらやましいよ", "こうして新鮮な体験が次々にやってくる", 0 };
static char *msg_vs_tbl08[3] = { "いろいろと不便もあるのだよ", "君たちのサイズに合わせるのは", 0 };
static char *msg_vs_tbl09[3] = { "人間とやらの一生など瞬きにも比しない", "過去も未来も無意味なものだ", 0 };
static char *msg_vs_tbl10[3] = { "ああ…もう起き上がる必要はない", "鼓動は順調に弱まっている", 0 };
static char *msg_vs_tbl11[3] = { "せっかくの催しだ", "わざわざ複製相手に暇つぶしもないだろう", 0 };
static char *msg_vs_tbl12[3] = { "魔界？…どこにあったかな", "意外と小さかった記憶があるが", 0 };
static char *msg_vs_tbl13[3] = { "希少種である君たちを消すのは", "ほんの少し寂しくもある…", 0 };
static char *msg_vs_tbl14[3] = { "数千年程度も持たぬ国家など", "再建するに値せぬとは思うがね", 0 };
static char *msg_vs_tbl15[3] = { "全生命との同化？面白い企みだ", "私の世界でよければ存分に使ってくれ", 0 };
static char *msg_vs_tbl16[3] = { "試しにタイムリミットを課してみたよ", "…うむ、予\測どおりのようだ", 0 };
static char *msg_vs_tbl17[3] = { "猛然と怒りを解放するだけか…", "とても知的生命の所業とは思えん", 0 };
static char *msg_vs_tbl18[3] = { "斬られてみるのは楽しい体験だった", "寿命が尽きていなくばまた会おう", 0 };
static char *msg_vs_tbl19[3] = { "忠心とやらがよく解らない", "自分よりも高次の存在を知らぬのでね", 0 };
static char *msg_vs_tbl20[3] = { "全力？まさか", "この銀河が消し飛んでもいいのかね", 0 };
static char *msg_vs_tbl21[3] = { "大健闘ではないか", "思わず拍手を贈りたくなったよ", 0 };
static char *msg_vs_tbl22[3] = { "しゃしゃり出てくるような理由が", "君にあるとは思えんのだがな", 0 };

char **msg_com_adr11_j[8] = {
    msg_com_tbl00, msg_com_tbl01, msg_com_tbl02, msg_com_tbl03,
    msg_com_tbl04, msg_com_tbl05, msg_com_tbl06, msg_com_tbl07,
};

char **msg_vs_adr11_j[23] = {
    msg_vs_tbl00, msg_vs_tbl01, msg_vs_tbl02, msg_vs_tbl03, msg_vs_tbl04, msg_vs_tbl05, msg_vs_tbl06, msg_vs_tbl07,
    msg_vs_tbl08, msg_vs_tbl09, msg_vs_tbl10, msg_vs_tbl11, msg_vs_tbl12, msg_vs_tbl13, msg_vs_tbl14, msg_vs_tbl15,
    msg_vs_tbl16, msg_vs_tbl17, msg_vs_tbl18, msg_vs_tbl19, msg_vs_tbl20, msg_vs_tbl21, msg_vs_tbl22,
};
