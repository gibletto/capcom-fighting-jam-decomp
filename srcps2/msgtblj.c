/* Shift-JIS. The memory card messages in Japanese, by message number (see savesub.c) */
#pragma mpwc_relax on /* string literals into the signed char lists */

static signed char *mc_msg_no_mes[1];
static signed char *mc_msg_slot[4] = { "▼", "はい", "いいえ", 0 };
static signed char *mc_msg_sel_slot[3] = {
    "     どちらのＭＥＭＯＲＹ ＣＡＲＤ差込口を",
    "                 使用しますか？",
    0,
};
static signed char *mc_msg_checking[7] = {
    "        ＭＥＭＯＲＹ ＣＡＲＤ差込口%sの",
    "    \"PlayStation 2\"専用メモリーカード(8MB)に",
    "               アクセスしています…",
    "",
    "    \"PlayStation 2\"専用メモリーカード(8MB)を",
    "    抜いたり、電源を切ったりしないでください。",
    0,
};
static signed char *mc_msg_check_ng[4] = {
    "        ＭＥＭＯＲＹ ＣＡＲＤ差込口%sの",
    "    \"PlayStation 2\"専用メモリーカード(8MB)の",
    "             アクセスに失敗しました。%r",
    0,
};
static signed char *mc_msg_load_ok[4] = {
    "        ＭＥＭＯＲＹ ＣＡＲＤ差込口%sの",
    "   \"PlayStation 2\"専用メモリーカード(8MB)から",
    "         システムデータをロードしました。%r",
    0,
};
static signed char *mc_msg_load_ng[5] = {
    "        ＭＥＭＯＲＹ ＣＡＲＤ差込口%sの",
    "   \"PlayStation 2\"専用メモリーカード(8MB)から",
    "          システムデータを正しくロード",
    "                できませんでした。%r",
    0,
};
static signed char *mc_msg_no_card[4] = {
    "        ＭＥＭＯＲＹ ＣＡＲＤ差込口%sに",
    "    \"PlayStation 2\"専用メモリーカード(8MB)が",
    "                差さっていません。%r",
    0,
};
static signed char *mc_msg_no_data[4] = {
    "        ＭＥＭＯＲＹ ＣＡＲＤ差込口%sの",
    "   \"PlayStation 2\"専用メモリーカード(8MB)には",
    "        システムデータはありませんでした。%r",
    0,
};
static signed char *mc_msg_no_space[7] = {
    "        ＭＥＭＯＲＹ ＣＡＲＤ差込口%sの",
    "    \"PlayStation 2\"専用メモリーカード(8MB)は",
    "            空き容量が不足しています。",
    "",
    "         システムデータをセーブするには",
    "        %aＫＢ以上の空き容量が必要です。%r",
    0,
};
static signed char *mc_msg_format_ask[7] = {
    "        ＭＥＭＯＲＹ ＣＡＲＤ差込口%sの",
    "    \"PlayStation 2\"専用メモリーカード(8MB)は",
    "           フォーマットされていません。",
    "",
    "             フォーマットしますか？",
    "%y",
    0,
};
static signed char *mc_msg_formating[7] = {
    "        ＭＥＭＯＲＹ ＣＡＲＤ差込口%sの",
    "    \"PlayStation 2\"専用メモリーカード(8MB)を",
    "             フォーマットしています…",
    "",
    "    \"PlayStation 2\"専用メモリーカード(8MB)を",
    "    抜いたり、電源を切ったりしないでください。",
    0,
};
static signed char *mc_msg_format_ng[4] = {
    "        ＭＥＭＯＲＹ ＣＡＲＤ差込口%sの",
    "    \"PlayStation 2\"専用メモリーカード(8MB)を",
    "       正しくフォーマットできませんでした。%r",
    0,
};
static signed char *mc_msg_overwrite_ask[7] = {
    "        ＭＥＭＯＲＹ ＣＡＲＤ差込口%sの",
    "   \"PlayStation 2\"専用メモリーカード(8MB)には",
    "        すでにシステムデータが存在します。",
    "",
    "          上書きしてもよろしいですか？",
    "%y",
    0,
};
static signed char *mc_msg_saving[7] = {
    "        ＭＥＭＯＲＹ ＣＡＲＤ差込口%sの",
    "    \"PlayStation 2\"専用メモリーカード(8MB)へ",
    "        システムデータをセーブしています…",
    "",
    "    \"PlayStation 2\"専用メモリーカード(8MB)を",
    "    抜いたり、電源を切ったりしないでください。",
    0,
};
static signed char *mc_msg_save_ok[4] = {
    "        ＭＥＭＯＲＹ ＣＡＲＤ差込口%sの",
    "    \"PlayStation 2\"専用メモリーカード(8MB)へ",
    "         システムデータをセーブしました。%r",
    0,
};
static signed char *mc_msg_save_ng[5] = {
    "        ＭＥＭＯＲＹ ＣＡＲＤ差込口%sの",
    "    \"PlayStation 2\"専用メモリーカード(8MB)へ",
    "          システムデータを正しくセーブ",
    "                できませんでした。%r",
    0,
};
static signed char *mc_msg_asave_on[5] = {
    "    これより先、このゲームのシステムデータは",
    "        ＭＥＭＯＲＹ ＣＡＲＤ差込口%sの",
    "    \"PlayStation 2\"専用メモリーカード(8MB)に",
    "              オートセーブされます。%r",
    0,
};
static signed char *as_msg_saving[7] = {
    "        ＭＥＭＯＲＹ ＣＡＲＤ差込口%sの",
    "    \"PlayStation 2\"専用メモリーカード(8MB)へ",
    "     システムデータをオートセーブしています…",
    "",
    "    \"PlayStation 2\"専用メモリーカード(8MB)を",
    "    抜いたり、電源を切ったりしないでください。",
    0,
};
static signed char *as_msg_save_ok[4] = {
    "        ＭＥＭＯＲＹ ＣＡＲＤ差込口%sの",
    "    \"PlayStation 2\"専用メモリーカード(8MB)へ",
    "      システムデータをオートセーブしました。%r",
    0,
};
static signed char *as_msg_save_ng[8] = {
    "        ＭＥＭＯＲＹ ＣＡＲＤ差込口%sの",
    "    \"PlayStation 2\"専用メモリーカード(8MB)へ",
    "       システムデータを正しくオートセーブ",
    "                できませんでした。",
    "",
    "          オートセーブを解除しますか？",
    "%y",
    0,
};
static signed char *as_msg_no_card[7] = {
    "        ＭＥＭＯＲＹ ＣＡＲＤ差込口%sに",
    "    \"PlayStation 2\"専用メモリーカード(8MB)が",
    "                差さっていません。",
    "",
    "          オートセーブを解除しますか？",
    "%y",
    0,
};
static signed char *as_msg_chg_card[7] = {
    "        ＭＥＭＯＲＹ ＣＡＲＤ差込口%sの",
    "    \"PlayStation 2\"専用メモリーカード(8MB)は",
    "                変更されています。",
    "",
    "          オートセーブを解除しますか？",
    "%y",
    0,
};
static signed char *as_msg_end_ask[4] = {
    "     セーブせずに終了してもよろしいですか？",
    "         （オートセーブは解除されます）",
    "%y",
    0,
};
static signed char *al_msg_load_ok[4] = {
    "        ＭＥＭＯＲＹ ＣＡＲＤ差込口%sの",
    "   \"PlayStation 2\"専用メモリーカード(8MB)から",
    "      システムデータをオートロードしました。%r",
    0,
};
static signed char *al_msg_load_ng[8] = {
    "        ＭＥＭＯＲＹ ＣＡＲＤ差込口%sの",
    "   \"PlayStation 2\"専用メモリーカード(8MB)から",
    "       システムデータを正しくオートロード",
    "                できませんでした。",
    "",
    "    このままゲームを開始してよろしいですか？",
    "%y",
    0,
};
static signed char *al_msg_no_card[10] = {
    "     ＭＥＭＯＲＹ ＣＡＲＤ差込口%1・%2共に",
    "    \"PlayStation 2\"専用メモリーカード(8MB)が",
    "                差さっていません。",
    "",
    "         システムデータをセーブするには",
    "        %aＫＢ以上の空き容量が必要です。",
    "",
    "    このままゲームを開始してよろしいですか？",
    "%y",
    0,
};
static signed char *al_msg_no_space[10] = {
    "        ＭＥＭＯＲＹ ＣＡＲＤ差込口%sの",
    "    \"PlayStation 2\"専用メモリーカード(8MB)は",
    "            空き容量が不足しています。",
    "",
    "         システムデータをセーブするには",
    "        %aＫＢ以上の空き容量が必要です。",
    "",
    "    このままゲームを開始してよろしいですか？",
    "%y",
    0,
};
static signed char *al_msg_no_space2[10] = {
    "      ＭＥＭＯＲＹ ＣＡＲＤ差込口%1・%2の",
    "    \"PlayStation 2\"専用メモリーカード(8MB)は",
    "          共に空き容量が不足しています。",
    "",
    "         システムデータをセーブするには",
    "        %aＫＢ以上の空き容量が必要です。",
    "",
    "    このままゲームを開始してよろしいですか？",
    "%y",
    0,
};

#ifdef TARGET_EU
/* the European disc's list has the checking line again after check_ng */
static signed char **mcard_msg_tbl[31] = {
    mc_msg_no_mes, mc_msg_slot, mc_msg_sel_slot, mc_msg_checking, mc_msg_check_ng, mc_msg_checking, mc_msg_load_ok,
    mc_msg_load_ng, mc_msg_no_card, mc_msg_no_data, mc_msg_no_space, mc_msg_format_ask, mc_msg_formating,
    mc_msg_format_ng, mc_msg_overwrite_ask, mc_msg_saving, mc_msg_save_ok, mc_msg_save_ng, mc_msg_asave_on,
    as_msg_saving, as_msg_save_ok, as_msg_save_ng, as_msg_no_card, as_msg_chg_card, as_msg_end_ask, mc_msg_checking,
    al_msg_load_ok, al_msg_load_ng, al_msg_no_card, al_msg_no_space, al_msg_no_space2,
};
#else
static signed char **mcard_msg_tbl[30] = {
    mc_msg_no_mes, mc_msg_slot, mc_msg_sel_slot, mc_msg_checking, mc_msg_check_ng, mc_msg_load_ok, mc_msg_load_ng,
    mc_msg_no_card, mc_msg_no_data, mc_msg_no_space, mc_msg_format_ask, mc_msg_formating, mc_msg_format_ng,
    mc_msg_overwrite_ask, mc_msg_saving, mc_msg_save_ok, mc_msg_save_ng, mc_msg_asave_on, as_msg_saving, as_msg_save_ok,
    as_msg_save_ng, as_msg_no_card, as_msg_chg_card, as_msg_end_ask, mc_msg_checking, al_msg_load_ok, al_msg_load_ng,
    al_msg_no_card, al_msg_no_space, al_msg_no_space2,
};
#endif

void *MessageTableJPN[1] = { mcard_msg_tbl };
