/* The game's global work areas, in one place. */
#include "camera.h"
#include "font.h"
#include "light.h"
#include "o_sub0.h"
#include "player.h"
#include "scroll.h"
#include "set05.h"
#include "sysdemo.h"
#include "system.h"
#include "work.h"

/* Listed from the highest address down: the compiler lays .bss out in reverse. */
CS_PAD_INFO CS_PadInfo[4];
OPTION_WORK CS_Option_Work;
TRAIN_WORK CS_Train_Work;
PAUSE_WORK CS_Pause_Work;
float CS_Adjust_X;
float CS_Adjust_Y;
int SystemSleep;
int OverIntFlag;
int FukaFlag;
int RenderEndFlag;
PSW Psw[4];
PSW Csw[4];
SYS_WORK *Sys;
SYS_WORK SystemWork;
CAMERA_WORK cam_w[4];
SCROLL_W scroll_work;
char Debug_type;
char Debug_in;
char stage_type;
char fog_type;
char reload_flag;
int bg_type;
WORK Global_work[WORK_MAX];
WORK *Work_free_top;
WORK *Work_free_end;
WORK *Work_chain_top[WORK_CHAIN_MAX];
WORK *Work_chain_end[WORK_CHAIN_MAX];
short Work_chain_ctr[WORK_CHAIN_MAX];
short Work_free_ctr;
HITW Hitck_work[HITCK_MAX];
HITW *Hitck_free_top;
HITW *Hitck_free_end;
HITW *Hitck_chain_top[HITCK_CHAIN_MAX];
HITW *Hitck_chain_end[HITCK_CHAIN_MAX];
short Hitck_chain_ctr[HITCK_CHAIN_MAX];
short Hitck_free_ctr;
PLW player_work[2];
TBL_BIN pl_table_bin[2];
WORK *Trans_stk_ptr[TRANS_PRIO_MAX][TRANS_STK_MAX];
char Trans_stk_ctr[TRANS_PRIO_MAX];
float sys_obj_prio[8];
PL_MT_WORK pl_mt[2];
PL_BAK_DATA pl_bak_tbl[2][24];
PL_BAK_DATA *pl_bak_ptr[2][2];
char Pal_timer;
char Pal_flag;
char Pal_turbo;
SELECT_WORK SelectWork;
char Enemy_seq_work[2][24];
SCREEN_WORK ScreenWork;
REPLAY_WORK ReplayWork;
RANK_WORK RankingWork[3][11];
int UsePlayer[2];
int ColPlayer[2];
ATCK_TBL *hit_keeper[2];
short vital_buff0[2];
short vital_total[2];
GCGRV_WORK gcgrv_work;
void *app_mem_top;
void *mdl_load_ptr;
void *data_load_ptr;
void *arc_load_ptr;
void *clay_heap_area;
void *material_heap_area;
void *hierarchy_heap_area;
void *mdlw_heap_area;
int set_m_suu[10];
unsigned int mem_tex[512];
MDLW *bak_mdlw_ptr;
unsigned int bak_mdlw_top;
MDLW *pit_mdlw_ptr[4];
unsigned int pit_mdlw_top[4];
MDLW *sel_mdlw_ptr[4];
unsigned int sel_mdlw_top[4];
MDLW *eft_mdlw_ptr[8];
unsigned int eft_mdlw_top[8];
MDLW *win_mdlw_ptr[4];
unsigned int win_mdlw_top[4];
MDLW *rnk_mdlw_ptr[4];
unsigned int rnk_mdlw_top[4];
MDLW *wip_mdlw_ptr[4];
unsigned int wip_mdlw_top[4];
MDLW *end_mdlw_ptr[4];
unsigned int end_mdlw_top[4];
#ifdef TARGET_PS2
MDLW *opt_mdlw_ptr[4];
unsigned int opt_mdlw_top[4];
#endif
unsigned int SysFont;
unsigned int SysADX;
unsigned int SysCAP;
FLLight acr_light;
FLViewport acr_viewport;
unsigned int acr_timer;
int CS_ResetStop;
#ifdef TARGET_PS2
int CS_ResetReq;
int CS_ResetTimer;
#endif
char *FIX_FREE_WORK_START;
char *RAM_FREE_WORK_START;
