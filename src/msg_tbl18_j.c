/* Shift-JIS; a trail byte 0x5C is written doubled, as MW reads it as an escape */
#include "msg_tbl.h"

static char *msg_com_tbl00[2] = { "我が剣に、かなう敵なし…！", 0 };
static char *msg_com_tbl01[2] = { "王道に翳り無し…！", 0 };
static char *msg_com_tbl02[2] = { "かの光こそ勇者の証…！", 0 };
static char *msg_com_tbl03[2] = { "今こそ我が力、汝らに示そうぞ…！", 0 };
static char *msg_com_tbl04[3] = { "神よ、授けたまえ…", "我が道の果て、進むべき道標を…！", 0 };
static char *msg_com_tbl05[2] = { "尊の力、今こそ解き放たん…！", 0 };
static char *msg_com_tbl06[3] = { "幾千…幾万の軍勢を以ってしても", "我が崇高なる使命は挫けぬ", 0 };
static char *msg_com_tbl07[2] = { "暁に誓う…我等王国の復活…！", 0 };
static char *msg_vs_tbl00[3] = { "移ろう時の狭間で", "貴殿に出会えた事を感謝する…！", 0 };
static char *msg_vs_tbl01[3] = { "残された時間は少ない…", "ここで立ち止まる猶予\はないのだ…！", 0 };
static char *msg_vs_tbl02[3] = { "破れるものか…！", "民に誓いし我が契り…！", 0 };
static char *msg_vs_tbl03[2] = { "この血のたぎり…勝利への喝采か…！", 0 };
static char *msg_vs_tbl04[3] = { "破邪の使命果たすまで", "我が命尽きまじ…！", 0 };
static char *msg_vs_tbl05[3] = { "我を待つ者の祈り…", "それが無限の勇気となる…！", 0 };
static char *msg_vs_tbl06[2] = { "まだか…まだ光は見えぬのか…！", 0 };
static char *msg_vs_tbl07[3] = { "荒れ野を駆け、密林を這う…", "苦難の道はもとより覚悟の上…！", 0 };
static char *msg_vs_tbl08[3] = { "…見事だ", "我が剣戟によく耐えた…！", 0 };
static char *msg_vs_tbl09[3] = { "今はただ進むのみ", "星々の導きと己の強運を信じて…！", 0 };
static char *msg_vs_tbl10[3] = { "ここを離れるがよい", "崩壊の脈動が迫っている…！", 0 };
static char *msg_vs_tbl11[3] = { "我が誇りは民の誇り", "獄炎も薙ぎ払ってみせる…！", 0 };
static char *msg_vs_tbl12[3] = { "我が血肉は最後の一滴まで", "民と正義のためにある…！", 0 };
static char *msg_vs_tbl13[3] = { "常に背後は断崖…", "その覚悟なくては進めぬ…！", 0 };
static char *msg_vs_tbl14[3] = { "退路は断たれた…", "もはや魂に惑いなし…！", 0 };
static char *msg_vs_tbl15[2] = { "聖は魔に屈する道理なし…！", 0 };
static char *msg_vs_tbl16[3] = { "振り返らぬ…", "だが永遠に忘れはせぬ…！", 0 };
static char *msg_vs_tbl17[3] = { "慈愛なき支配に束ねる力無し…", "それが解らねば頂には立てぬ…！", 0 };
static char *msg_vs_tbl18[2] = { "間違いない…我が慟哭の示す道…！", 0 };
static char *msg_vs_tbl19[3] = { "お前も義に殉ずるか…", "ならばこれしき乗り越えてみせよ…！", 0 };
static char *msg_vs_tbl20[3] = { "見よ…わが剣", "邪気を祓いし聖なる刃！", 0 };
static char *msg_vs_tbl21[2] = { "運命は我に味方した…！", 0 };
static char *msg_vs_tbl22[3] = { "歩み続けん…", "魂魄尽き果てるまで…！", 0 };

char **msg_com_adr18_j[8] = {
    msg_com_tbl00, msg_com_tbl01, msg_com_tbl02, msg_com_tbl03,
    msg_com_tbl04, msg_com_tbl05, msg_com_tbl06, msg_com_tbl07,
};

char **msg_vs_adr18_j[23] = {
    msg_vs_tbl00, msg_vs_tbl01, msg_vs_tbl02, msg_vs_tbl03, msg_vs_tbl04, msg_vs_tbl05, msg_vs_tbl06, msg_vs_tbl07,
    msg_vs_tbl08, msg_vs_tbl09, msg_vs_tbl10, msg_vs_tbl11, msg_vs_tbl12, msg_vs_tbl13, msg_vs_tbl14, msg_vs_tbl15,
    msg_vs_tbl16, msg_vs_tbl17, msg_vs_tbl18, msg_vs_tbl19, msg_vs_tbl20, msg_vs_tbl21, msg_vs_tbl22,
};
