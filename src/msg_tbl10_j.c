/* Shift-JIS; a trail byte 0x5C is written doubled, as MW reads it as an escape */
#include "msg_tbl.h"

static char *msg_com_tbl00[3] = { "これしきの勝利に酔えるほど", "能\天気ではなくてよ", 0 };
static char *msg_com_tbl01[3] = { "予\想通りも甚だしい…", "底力くらい見せていただきたいわ", 0 };
static char *msg_com_tbl02[3] = { "一流が何かを語るまえに", "二流、三流程度の実力は欲しいものですわね", 0 };
static char *msg_com_tbl03[3] = { "やたら騒がしいだけ…", "あしらうほうの身にもなっていただきたいわ", 0 };
static char *msg_com_tbl04[3] = { "それなりに楽しめましたわ", "そう…その胡乱な目で見つめなさい", 0 };
static char *msg_com_tbl05[3] = { "さて、言い訳でもなさる？", "己の醜態をとくと語ってごらんなさい", 0 };
static char *msg_com_tbl06[3] = { "気合とは、ただ力を込めるの意にあらず…", "あなたには理解の及ばぬところですわね", 0 };
static char *msg_com_tbl07[3] = { "ふう…なんですの、これは？", "ただ退屈さをかき混ぜただけでしたわ", 0 };
static char *msg_vs_tbl00[3] = { "あなたにとってはこれもまた", "真の格闘家への一歩などと言うのでしょうね", 0 };
static char *msg_vs_tbl01[3] = { "研いだ刃も斬らねば錆びる…", "あなたの抜き身はその程度でして？", 0 };
static char *msg_vs_tbl02[3] = { "あなたほど行動パターンを読みやすい", "相手もなかなかいませんわね", 0 };
static char *msg_vs_tbl03[3] = { "実戦の場においては適応力が物を言う…", "筋肉主義のあなたには難しい話かしら", 0 };
static char *msg_vs_tbl04[3] = { "悪は滅ぶが定め", "君臨するは神月の長…即ち私ですわ", 0 };
static char *msg_vs_tbl05[3] = { "今の戦いが全てとは思わないことですわ", "…まだまだあなたには借りがあってよ！", 0 };
static char *msg_vs_tbl06[3] = { "残念ながらお呼びではありませんの", "この舞台から去っていただけるかしら", 0 };
static char *msg_vs_tbl07[3] = { "その不快なぬめり…", "存在を恥じていただきたいわ", 0 };
static char *msg_vs_tbl08[3] = { "すでに見切りのついた技を", "愚直にも繰り返すとは…論外もいいところ", 0 };
static char *msg_vs_tbl09[3] = { "私の勝利が永劫に揺るがない事", "それだけは確かな未来ですわね", 0 };
static char *msg_vs_tbl10[3] = { "お父様にも困ったものだわ…", "こんな手の込んだ刺客を送ってくるなんて", 0 };
static char *msg_vs_tbl11[3] = { "宇宙の摂理もまた", "私に勝てと命じていますのよ", 0 };
static char *msg_vs_tbl12[3] = { "レディに御用？ならばお門違いね", "今の私はファイターですもの", 0 };
static char *msg_vs_tbl13[3] = { "踊りなら敗者にも出来ますわ", "私の使命は「勝つ」こと…ただそれのみ", 0 };
static char *msg_vs_tbl14[3] = { "世の常として争いは不可避", "ならば常勝にて安泰とすればよいだけ", 0 };
static char *msg_vs_tbl15[3] = { "少なくとも私に屈したあなたには", "真理について語る資格などありませんわ", 0 };
static char *msg_vs_tbl16[3] = { "凡庸な鍛錬を続けるだけでは", "超えられない壁もあると知りなさい", 0 };
static char *msg_vs_tbl17[3] = { "敗北の理由など単純なもの", "才と能\と運がない…それだけですわ", 0 };
static char *msg_vs_tbl18[3] = { "それが統治者としての全力ならば", "ずいぶんと己を買いかぶっておいでね", 0 };
static char *msg_vs_tbl19[3] = { "神月家においては忍術も必須修練要目", "あなたに遅れをとる理由など皆無", 0 };
static char *msg_vs_tbl20[3] = { "小器用な連携技ですわね…でも", "二度拝見する必要はありませんわ", 0 };
static char *msg_vs_tbl21[3] = { "たった一度の油断でも", "勝負の流れを変えるには充分ですわ", 0 };
static char *msg_vs_tbl22[3] = { "…妙な既視感がつきまとうわ", "気のせい？それとも…", 0 };

char **msg_com_adr10_j[8] = {
    msg_com_tbl00, msg_com_tbl01, msg_com_tbl02, msg_com_tbl03,
    msg_com_tbl04, msg_com_tbl05, msg_com_tbl06, msg_com_tbl07,
};

char **msg_vs_adr10_j[23] = {
    msg_vs_tbl00, msg_vs_tbl01, msg_vs_tbl02, msg_vs_tbl03, msg_vs_tbl04, msg_vs_tbl05, msg_vs_tbl06, msg_vs_tbl07,
    msg_vs_tbl08, msg_vs_tbl09, msg_vs_tbl10, msg_vs_tbl11, msg_vs_tbl12, msg_vs_tbl13, msg_vs_tbl14, msg_vs_tbl15,
    msg_vs_tbl16, msg_vs_tbl17, msg_vs_tbl18, msg_vs_tbl19, msg_vs_tbl20, msg_vs_tbl21, msg_vs_tbl22,
};
