/* Shift-JIS (the arrow). The memory card messages in English, by message number (see savesub.c) */
#pragma mpwc_relax on /* string literals into the signed char lists */

/* the registered mark: the European disc's text has the %m escape for it */
#ifdef TARGET_EU
#define REG_MARK "%m"
#else
#define REG_MARK "(R)"
#endif

static signed char *mc_msg_no_mes[1];
static signed char *mc_msg_slot[4] = { "Бе", "YES", "NO", 0 };
static signed char *mc_msg_sel_slot[2] = { "      Which MEMORY CARD slot will you use?", 0 };
static signed char *mc_msg_checking[7] = {
    "        Accessing the memory card (8MB)",
    "  (for PlayStation" REG_MARK "2) in MEMORY CARD slot %s.",
    "",
    "      Do not remove the memory card (8MB)",
    "    (for PlayStation" REG_MARK "2), reset, or switch",
    "     off the Console or remove controllers.",
    0,
};
static signed char *mc_msg_check_ng[4] = {
#ifdef TARGET_EU
    "   ERROR: Loading from the memory card (8MB)",
#else
    "     ERROR: Accessing the memory card (8MB)",
#endif
    "             (for PlayStation" REG_MARK "2)",
    "         in MEMORY CARD slot %s failed.%r",
    0,
};
#ifdef TARGET_EU
static signed char *mc_msg_loading[7] = {
    "      Loading from the memory card (8MB)",
    "  (for PlayStation" REG_MARK "2) in MEMORY CARD slot %s.",
    "",
    "      Do not remove the memory card (8MB)",
    "    (for PlayStation" REG_MARK "2), reset, or switch",
    "     off the Console or remove controllers.",
    0,
};
#endif
static signed char *mc_msg_load_ok[4] = {
    "       A system data has been loaded from",
    "  the memory card (8MB) (for PlayStation" REG_MARK "2)",
    "             in MEMORY CARD slot %s.%r",
    0,
};
static signed char *mc_msg_load_ng[4] = {
    "      ERROR: Loading the system data from",
    "  the memory card (8MB) (for PlayStation" REG_MARK "2)",
    "         in MEMORY CARD slot %s failed.%r",
    0,
};
static signed char *mc_msg_no_card[4] = {
    "          ERROR: The memory card (8MB)",
    "      (for PlayStation" REG_MARK "2) cannot be found",
    "             in MEMORY CARD slot %s.%r",
    0,
};
static signed char *mc_msg_no_data[4] = {
    "     ERROR: No system data can be found on",
    "  the memory card (8MB) (for PlayStation" REG_MARK "2)",
    "             in MEMORY CARD slot %s.%r",
    0,
};
static signed char *mc_msg_no_space[7] = {
    "     ERROR: Insufficient space available on",
    "  the memory card (8MB) (for PlayStation" REG_MARK "2)",
    "             in MEMORY CARD slot %s.",
    "",
    "    At least %a KB of free space is required",
    "                  to save data.%r",
    0,
};
static signed char *mc_msg_format_ask[7] = {
    "         WARNING: The memory card (8MB)",
    "             (for PlayStation" REG_MARK "2)",
    "     in MEMORY CARD slot %s is unformatted.",
    "",
    "              Will you format it?",
    "%y",
    0,
};
static signed char *mc_msg_formating[7] = {
    "      Now formatting the memory card (8MB)",
    "  (for PlayStation" REG_MARK "2) in MEMORY CARD slot %s.",
    "",
    "      Do not remove the memory card (8MB)",
    "    (for PlayStation" REG_MARK "2), reset, or switch",
    "     off the Console or remove controllers.",
    0,
};
static signed char *mc_msg_format_ng[4] = {
    "    ERROR: Formatting the memory card (8MB)",
    "             (for PlayStation" REG_MARK "2)",
    "         in MEMORY CARD slot %s failed.%r",
    0,
};
static signed char *mc_msg_overwrite_ask[7] = {
    "    WARNING: A system data already exists on",
    "  the memory card (8MB) (for PlayStation" REG_MARK "2)",
    "             in MEMORY CARD slot %s.",
    "",
    "              Will you overwrite?",
    "%y",
    0,
};
static signed char *mc_msg_saving[8] = {
    "         Now saving the system data to",
    "  the memory card (8MB) (for PlayStation" REG_MARK "2)",
    "             in MEMORY CARD slot %s.",
    "",
    "      Do not remove the memory card (8MB)",
    "    (for PlayStation" REG_MARK "2), reset, or switch",
    "     off the Console or remove controllers.",
    0,
};
static signed char *mc_msg_save_ok[4] = {
    "           Saving the system data to",
    "  the memory card (8MB) (for PlayStation" REG_MARK "2)",
    "    in the MEMORY CARD slot %s is complete.%r",
    0,
};
static signed char *mc_msg_save_ng[4] = {
    "        ERROR: Saving the system data to",
    "  the memory card (8MB) (for PlayStation" REG_MARK "2)",
    "         in MEMORY CARD slot %s failed.%r",
    0,
};
static signed char *mc_msg_asave_on[4] = {
    "     The system data will be auto-saved to",
    "  the memory card (8MB) (for PlayStation" REG_MARK "2)",
    "             in MEMORY CARD slot %s.%r",
    0,
};
static signed char *as_msg_save_ng[7] = {
    "        ERROR: Saving the system data to",
    "  the memory card (8MB) (for PlayStation" REG_MARK "2)",
    "         in MEMORY CARD slot %s failed.%r",
    "",
    "          Will you turn off auto-save?",
    "%y",
    0,
};
static signed char *as_msg_no_card[7] = {
    "          ERROR: The memory card (8MB)",
    "      (for PlayStation" REG_MARK "2) cannot be found",
    "             in MEMORY CARD slot %s.",
    "",
    "          Turn off Auto-save feature?",
    "%y",
    0,
};
static signed char *as_msg_chg_card[7] = {
    "          ERROR: The memory card (8MB)",
    "             (for PlayStation" REG_MARK "2)",
    "      in the MEMORY CARD slot %s is changed.",
    "",
    "          Turn off Auto-save feature?",
    "%y",
    0,
};
static signed char *as_msg_end_ask[4] = {
    "   OK to quit without saving the system data?",
    "     (Auto-save feature will be turned off)",
    "%y",
    0,
};
#ifdef TARGET_EU
static signed char *al_msg_loading[7] = {
    "      Loading from the memory card (8MB)",
    "  (for PlayStation" REG_MARK "2) in MEMORY CARD slot %s.",
    "",
    "      Do not remove the memory card (8MB)",
    "    (for PlayStation" REG_MARK "2), reset, or switch",
    "     off the Console or remove controllers.",
    0,
};
#endif
static signed char *al_msg_load_ng[7] = {
    "      ERROR: Loading the system data from",
    "  the memory card (8MB) (for PlayStation" REG_MARK "2)",
    "         in MEMORY CARD slot %s failed.",
    "",
    "    Would you like to start without saving?",
    "%y",
    0,
};
static signed char *al_msg_no_card[10] = {
    "          ERROR: The memory card (8MB)",
    "      (for PlayStation" REG_MARK "2) cannot be found",
    "              in MEMORY CARD slot.",
    "",
    "    At least %a KB of free space is required",
    "                  to save data.%r",
    "",
    "    Would you like to start without saving?",
    "%y",
    0,
};
static signed char *al_msg_no_space[9] = {
    " ERROR: Insufficient space on memory card (8MB)",
    "  (for PlayStation" REG_MARK "2) in MEMORY CARD slot %s.",
    "",
    "    At least %a KB of free space is required",
    "                  to save data.%r",
    "",
    "    Would you like to start without saving?",
    "%y",
    0,
};
static signed char *al_msg_no_space2[10] = {
    "    ERROR: Insufficient space on memory card",
    "     (8MB) (for PlayStation" REG_MARK "2) in either",
    "    MEMORY CARD slot %1 or MEMORY CARD slot %2.",
    "",
    "    At least %a KB of free space is required",
    "                  to save data.%r",
    "",
    "    Would you like to start without saving?",
    "%y",
    0,
};

#ifdef TARGET_EU
/* the European disc's list has its own loading lines after check_ng and for the auto-load */
static signed char **mcard_msg_tbl[31] = {
    mc_msg_no_mes, mc_msg_slot, mc_msg_sel_slot, mc_msg_checking, mc_msg_check_ng, mc_msg_loading, mc_msg_load_ok,
    mc_msg_load_ng, mc_msg_no_card, mc_msg_no_data, mc_msg_no_space, mc_msg_format_ask, mc_msg_formating,
    mc_msg_format_ng, mc_msg_overwrite_ask, mc_msg_saving, mc_msg_save_ok, mc_msg_save_ng, mc_msg_asave_on,
    mc_msg_saving, mc_msg_save_ok, as_msg_save_ng, as_msg_no_card, as_msg_chg_card, as_msg_end_ask, al_msg_loading,
    mc_msg_load_ok, al_msg_load_ng, al_msg_no_card, al_msg_no_space, al_msg_no_space2,
};
#else
static signed char **mcard_msg_tbl[30] = {
    mc_msg_no_mes, mc_msg_slot, mc_msg_sel_slot, mc_msg_checking, mc_msg_check_ng, mc_msg_load_ok, mc_msg_load_ng,
    mc_msg_no_card, mc_msg_no_data, mc_msg_no_space, mc_msg_format_ask, mc_msg_formating, mc_msg_format_ng,
    mc_msg_overwrite_ask, mc_msg_saving, mc_msg_save_ok, mc_msg_save_ng, mc_msg_asave_on, mc_msg_saving, mc_msg_save_ok,
    as_msg_save_ng, as_msg_no_card, as_msg_chg_card, as_msg_end_ask, mc_msg_checking, mc_msg_load_ok, al_msg_load_ng,
    al_msg_no_card, al_msg_no_space, al_msg_no_space2,
};
#endif

void *MessageTableENG[1] = { mcard_msg_tbl };
