/* Shift-JIS; a trail byte 0x5C is written doubled, as MW reads it as an escape */
#include "msg_tbl.h"

static char *msg_com_tbl00[3] = { "全知全能\にして不死不敗！", "余こそ真の王なり！", 0 };
static char *msg_com_tbl01[3] = { "世界が崩落しようとも", "余の絶対優位は揺るがず！", 0 };
static char *msg_com_tbl02[3] = { "歴史は知っておる！", "余こそが新たな創造主であると！", 0 };
static char *msg_com_tbl03[3] = { "光あれ！", "ただ余のためだけに！", 0 };
static char *msg_com_tbl04[3] = { "畏怖せよ！", "愚民に許される特権のひとつだ！", 0 };
static char *msg_com_tbl05[2] = { "初めから、棲む世界が違う！", 0 };
static char *msg_com_tbl06[3] = { "忠誠などいらぬ！", "恐れ、崇め、跪け！", 0 };
static char *msg_com_tbl07[3] = { "疑心は徹底的に排除する", "すなわち貴様の存在を！", 0 };
static char *msg_vs_tbl00[3] = { "憐れみか蔑みか…", "いずれにせよ貴様の目は不快だ！", 0 };
static char *msg_vs_tbl01[3] = { "愚者はただ滅びよ！", "弱者はただ怯えよ！", 0 };
static char *msg_vs_tbl02[3] = { "見くびるな！", "余の存在は悪よりもなお高次なり！", 0 };
static char *msg_vs_tbl03[3] = { "鍛錬など不要！", "余は既に完成しておる！", 0 };
static char *msg_vs_tbl04[3] = { "余が欲するは服従者！", "二の腕三の腕など要らぬ！", 0 };
static char *msg_vs_tbl05[3] = { "神は全てを寵愛する！", "だが絶対者は己のみを愛す！", 0 };
static char *msg_vs_tbl06[3] = { "余の世界では貴様は異物！", "よって抹消する！", 0 };
static char *msg_vs_tbl07[3] = { "平伏し震えよ！", "特別の恩赦を以ってそれを許す！", 0 };
static char *msg_vs_tbl08[3] = { "嘲笑の価値もなし！", "塵芥とともに消え去れ！", 0 };
static char *msg_vs_tbl09[3] = { "預言者は去ね！", "余の歩む道に翳りなし！", 0 };
static char *msg_vs_tbl10[3] = { "余を愚弄するか！", "死に値せし重罪！", 0 };
static char *msg_vs_tbl11[3] = { "これより千年紀が刻まれる！", "余の偉大さを称えた歴史が！", 0 };
static char *msg_vs_tbl12[3] = { "矮小！卑屈！醜悪！", "魔性の輩など取るに足らぬわ！", 0 };
static char *msg_vs_tbl13[3] = { "案ずるな！", "全生物を隔てなく支配する！", 0 };
static char *msg_vs_tbl14[3] = { "愚かな！", "民からの尊敬など君臨には不要！", 0 };
static char *msg_vs_tbl15[3] = { "生まれながらに王！", "理由などそれで充分！", 0 };
static char *msg_vs_tbl16[3] = { "特別に授けよう！", "深淵を穿つ絶望を！", 0 };
static char *msg_vs_tbl17[3] = { "劣性はただ存在が罪！", "掻き消えよ！", 0 };
static char *msg_vs_tbl18[3] = { "唯一者に帝王の道を説くか！", "なんたる愚昧！", 0 };
static char *msg_vs_tbl19[3] = { "諜報？笑止！", "探るべき敵など既に居ぬ！", 0 };
static char *msg_vs_tbl20[3] = { "余は頂点！", "貴様らは遍く底辺として支えよ！", 0 };
static char *msg_vs_tbl21[3] = { "悪鬼羅刹の類とて", "余の神威を阻む術なし！", 0 };
static char *msg_vs_tbl22[3] = { "仰ぎ見よ！", "これこそ究極！そして絶対！", 0 };

char **msg_com_adr17_j[8] = {
    msg_com_tbl00, msg_com_tbl01, msg_com_tbl02, msg_com_tbl03,
    msg_com_tbl04, msg_com_tbl05, msg_com_tbl06, msg_com_tbl07,
};

char **msg_vs_adr17_j[23] = {
    msg_vs_tbl00, msg_vs_tbl01, msg_vs_tbl02, msg_vs_tbl03, msg_vs_tbl04, msg_vs_tbl05, msg_vs_tbl06, msg_vs_tbl07,
    msg_vs_tbl08, msg_vs_tbl09, msg_vs_tbl10, msg_vs_tbl11, msg_vs_tbl12, msg_vs_tbl13, msg_vs_tbl14, msg_vs_tbl15,
    msg_vs_tbl16, msg_vs_tbl17, msg_vs_tbl18, msg_vs_tbl19, msg_vs_tbl20, msg_vs_tbl21, msg_vs_tbl22,
};
