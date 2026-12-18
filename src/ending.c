/* The ending: the winner's ending scene, then the staff roll. */
#include "camera.h"
#include "draw.h"
#include "drawsub.h"
#include "ending.h"
#include "flps2etc.h"
#include "flps2necfont.h"
#include "flps2ps.h"
#include "flps2render.h"
#include "flps2vram.h"
#include "adxsub.h"
#include "light.h"
#include "loader.h"
#include "main.h"
#include "o_sub0.h"
#include "player.h"
#include "q_sound.h"
#include "screen.h"
#include "sound.h"
#include "sub0.h"
#include "sysdemo.h"
#include "system.h"
#include "trans.h"
#include "work.h"

/* a picture of the ending scene: the camera height it fades in at (negated) and the frames it stays */
typedef struct {
    short pos; /* 0x0 */
    short tim; /* 0x2 */
} ED_TBL;

/* a picture of the staff roll: its place and size on screen and its texture's corners */
typedef struct {
    int x;  /* 0x00 */
    int w;  /* 0x04 */
    int y;  /* 0x08 */
    int h;  /* 0x0C */
    int u1; /* 0x10 */
    int v1; /* 0x14 */
    int u2; /* 0x18 */
    int v2; /* 0x1C */
} STAFF_TEX;

static void ending_init(void);
static void ending_move(void);
static void ending_move00(void);
static void ending_staff(void);
static void ending_staff00(void);
static void ending_staff04(void);
static void ending_exit(void);
static void ending_init_sub(PLW *pw, unsigned char no);
static void ed_move(WORK *w);
static void staff00_move(WORK *w);
static void staff01_move(WORK *w);
static void staff01_m(WORK *w);
static void staff02_move(WORK *w);
static void staff_disp2(void);
static void draw_staff(void);
static void draw_staff2(void);

static Vec3 pos_tbl = { 0.0f, 0.0f, -1.0f };
static Vec3 scale_tbl = { 1.0f, 1.0f, 1.0f };
static ED_TBL ed_tbl00[6] = { { -180, 120 }, { 90, 120 }, { 240, 120 }, { 480, 120 }, { 510, 120 }, { 540, 160 } };
static ED_TBL ed_tbl01[6] = { { -180, 120 }, { 60, 120 }, { 180, 120 }, { 240, 120 }, { 460, 120 }, { 600, 200 } };
static ED_TBL ed_tbl02[5] = { { -180, 120 }, { 120, 120 }, { 270, 120 }, { 450, 120 }, { 530, 200 } };
static ED_TBL ed_tbl03[7] = {
    { -180, 120 }, { 0, 120 }, { 120, 120 }, { 240, 120 }, { 360, 120 }, { 510, 120 }, { 520, 200 },
};
static ED_TBL ed_tbl04[9] = {
    { -180, 120 }, { 60, 120 },  { 120, 120 }, { 240, 120 }, { 480, 120 },
    { 600, 120 },  { 630, 120 }, { 660, 120 }, { 720, 10 },
};
static ED_TBL ed_tbl05[9] = {
    { -180, 120 }, { -120, 120 }, { -60, 120 }, { 0, 120 }, { 180, 120 },
    { 270, 120 },  { 480, 120 },  { 660, 120 }, { 720, 80 },
};
static ED_TBL ed_tbl06[6] = { { -180, 120 }, { 120, 120 }, { 180, 120 }, { 240, 120 }, { 360, 120 }, { 480, 120 } };
static ED_TBL ed_tbl07[5] = { { -180, 120 }, { 360, 120 }, { 390, 120 }, { 410, 120 }, { 590, 200 } };
static ED_TBL ed_tbl08[7] = {
    { -180, 120 }, { 0, 120 }, { 60, 120 }, { 240, 120 }, { 300, 120 }, { 480, 120 }, { 700, 10 },
};
static ED_TBL ed_tbl09[8] = {
    { -180, 120 }, { 120, 120 }, { 150, 120 }, { 210, 120 }, { 300, 120 }, { 390, 120 }, { 450, 120 }, { 495, 120 },
};
static ED_TBL ed_tbl10[8] = {
    { -180, 120 }, { 30, 120 }, { 270, 120 }, { 382, 120 }, { 385, 120 }, { 387, 120 }, { 510, 120 }, { 525, 300 },
};
static ED_TBL ed_tbl11[8] = {
    { -180, 120 }, { 60, 120 }, { 180, 120 }, { 210, 120 }, { 240, 120 }, { 330, 120 }, { 450, 120 }, { 570, 120 },
};
static ED_TBL ed_tbl12[6] = { { -180, 120 }, { 150, 120 }, { 270, 120 }, { 390, 120 }, { 450, 120 }, { 510, 120 } };
static ED_TBL ed_tbl13[4] = { { -180, 120 }, { 60, 120 }, { 180, 120 }, { 510, 360 } };
static ED_TBL ed_tbl14[5] = { { -180, 120 }, { 270, 120 }, { 330, 120 }, { 480, 120 }, { 600, 200 } };
static ED_TBL ed_tbl15[4] = { { -180, 120 }, { 300, 120 }, { 360, 120 }, { 520, 300 } };
static ED_TBL ed_tbl16[5] = { { -180, 120 }, { 120, 120 }, { 360, 120 }, { 390, 120 }, { 510, 200 } };
static ED_TBL ed_tbl17[4] = { { -180, 120 }, { 240, 120 }, { 360, 120 }, { 540, 300 } };
static ED_TBL ed_tbl18[7] = {
    { -180, 120 }, { 60, 120 }, { 60, 120 }, { 330, 120 }, { 345, 120 }, { 660, 120 }, { 690, 120 },
};
static ED_TBL ed_tbl19[7] = {
    { -180, 120 }, { 30, 120 }, { 210, 120 }, { 240, 120 }, { 380, 120 }, { 390, 120 }, { 540, 300 },
};
static ED_TBL ed_tbl20[6] = { { -180, 120 }, { 120, 120 }, { 370, 120 }, { 390, 120 }, { 430, 120 }, { 645, 200 } };
static ED_TBL ed_tbl21[8] = {
    { -180, 120 }, { 80, 120 }, { 220, 120 }, { 280, 120 }, { 420, 120 }, { 540, 120 }, { 620, 120 }, { 635, 120 },
};
static ED_TBL ed_tbl22[7] = {
    { -180, 120 }, { 60, 120 }, { 240, 120 }, { 420, 120 }, { 480, 120 }, { 540, 120 }, { 660, 20 },
};
/* each character's ending scene: the camera's last stop and its distance */
static float ed_pos_tbl[23][2] = {
    { 385.0f, 605.0f }, { 400.0f, 650.0f }, { 395.0f, 585.0f }, { 402.5f, 620.0f }, { 390.0f, 600.0f },
    { 409.0f, 620.0f }, { 372.5f, 550.0f }, { 440.0f, 600.0f }, { 400.0f, 650.0f }, { 400.0f, 600.0f },
    { 395.0f, 650.0f }, { 400.0f, 650.0f }, { 400.0f, 610.0f }, { 402.5f, 590.0f }, { 392.5f, 600.0f },
    { 402.5f, 590.0f }, { 414.0f, 610.0f }, { 400.0f, 600.0f }, { 405.0f, 600.0f }, { 400.0f, 600.0f },
    { 400.0f, 650.0f }, { 400.0f, 650.0f }, { 405.0f, 600.0f },
};
static ED_TBL *ed_tbl[23] = {
    ed_tbl00, ed_tbl01, ed_tbl02, ed_tbl03, ed_tbl04, ed_tbl05, ed_tbl06, ed_tbl07, ed_tbl08, ed_tbl09, ed_tbl10, ed_tbl11,
    ed_tbl12, ed_tbl13, ed_tbl14, ed_tbl15, ed_tbl16, ed_tbl17, ed_tbl18, ed_tbl19, ed_tbl20, ed_tbl21, ed_tbl22,
};
static unsigned short ed_max[23] = { 6, 6, 5, 7, 9, 9, 6, 5, 7, 8, 8, 8, 6, 4, 5, 4, 5, 4, 7, 7, 6, 8, 7 };

int ed_count;     /* 1 while the ending scene of the winner's partner plays */
float ed_pos_x; /* set at each scene's start, read nowhere */
float ed_pos_y;
float ed_move_pos; /* the camera's height at the last stop */
float cam_move_y;  /* the camera's rise and push in each frame */
float cam_move_z;
short staff_end;     /* 1 once the staff roll's last line has scrolled up */
short staff_yyy[10]; /* the height of each of the staff roll's pictures, by its line number */

void EndingMainMove(void)
{
    static void (*ending_main_jmp[4])(void) = { ending_init, ending_move, ending_staff, ending_exit };

    if (Sys->loca_flag) {
        Sys->r_no_3 = 3;
    }
    ending_main_jmp[Sys->r_no_3]();
}

static void ending_init(void)
{
    if (load_busy_ck()) {
        return;
    }
    Sys->r_no_3++;
    Sys->r_no_7 = 0;
    Sys->r_no_6 = 0;
    Sys->r_no_5 = 0;
    Sys->r_no_4 = 0;
    Sys->cnt_7 = 0;
    Sys->cnt_6 = 0;
    Sys->cnt_5 = 0;
    Sys->cnt_4 = 0;
    Sys->cnt_3 = 0;
    Sys->cnt_2 = 0;
    Sys->cnt_1 = 0;
    Sys->cnt_0 = 0;
    Sys->no_attend_flag = 1;
    Sys->name_entry_off = 1;
    Texture_Init();
    Work_init_all();
    load_req_kill();
    camera_init(0);
    bg_set(0);
    light_set(0);
    end_load_model();
    ed_count = 0;
    CpSnd_stream_play(23);
}

static inline void ending_move01(void)
{
    CAMERA_WORK *cam = &cam_w[2];

    cam->pos.y -= 0.5f;
    cam->tar.y = cam->pos.y;
}

static inline void ending_move02(void)
{
    CAMERA_WORK *cam = &cam_w[2];

    cam->pos.y += cam_move_y;
    cam->pos.z += cam_move_z;
    cam->tar.y = cam->pos.y;
    if (--Sys->cnt_2 == 0) {
        Sys->r_no_4++;
        Sys->cnt_0 = 240;
    }
}

static inline void ending_move03(void)
{
    if (Sys->cnt_0 == 120) {
        screen_fade_set(-1, 120, SCREEN_FADE_OUT);
        if (ed_count) {
            sdStreamFadeOutN(120);
        }
    }
    if (--Sys->cnt_0 == 0) {
        ed_count ^= 1;
        if (ed_count) {
            Sys->r_no_3 = 1;
        } else {
            Sys->r_no_3 = 2;
        }
        Sys->r_no_7 = 0;
        Sys->r_no_6 = 0;
        Sys->r_no_5 = 0;
        Sys->r_no_4 = 0;
        Work_chain_init(7);
    }
}

/* the ending scene, played for the winner and then for its partner */
static void ending_move(void)
{
    switch (Sys->r_no_4) {
    case 0:
        ending_move00();
        break;
    case 1:
        ending_move01();
        break;
    case 2:
        ending_move02();
        break;
    case 3:
        ending_move03();
        break;
    }
    if (!screen_fade_ck() && (Sys->r_no_4 == 1 || Sys->r_no_4 == 2) && Clear_demo_cut()) {
        Sys->r_no_4 = 3;
        Sys->cnt_0 = 120;
        ed_count = 1;
    }
    Work_move(7);
    GameTransSet(draw_ending);
}

static void ending_move00(void)
{
    CAMERA_WORK *cam = &cam_w[2];
    PLW *pw = &player_work[Sys->win_player];

    ed_pos_x = 0.0f;
    ed_pos_y = 224.0f;
    cam->pos.x = 320.0f;
    cam->pos.y = 224.0f;
    cam->pos.z = 300.0f;
    cam->tar.x = 320.0f;
    cam->tar.y = 224.0f;
    cam->tar.z = -1.0f;
    Sys->r_no_4++;
    Sys->cnt_0 = 1800;
    if (ed_count) {
        if (pw->pl_new_type == pw->pl_new_buff[0]) {
            ending_init_sub(pw, pw->pl_new_buff[1]);
        } else {
            ending_init_sub(pw, pw->pl_new_buff[0]);
        }
        screen_fade_set(-1, 40, SCREEN_FADE_IN);
    } else {
        ending_init_sub(pw, pw->pl_new_type);
        screen_fade_set(0xFF000000, 40, SCREEN_FADE_IN);
    }
}

static char *staff_tbl00[3] = { "Neo_G -H.Ishizawa-", "MATSUKUNI@YUKI.COM" };
static char *staff_tbl01[2] = { "SHINSUKE KODAMA" };
static char *staff_tbl02[3] = { "K", "HARD.YAS -Finale=Rosso-" };
#ifdef TARGET_PS2
static char *staff_tbl02x[3] = { "Nakai Kazuhito", "kobuta" };
#endif
static char *staff_tbl03[3] = { "noy@", "CANOE-PELIKO" };
static char *staff_tbl04[3] = { "Ohnishi Hiroki", "SUGIYAMA HIROSHI" };
static char *staff_tbl05[2] = { "T" };
static char *staff_tbl06[2] = { "Satoshi Ise" };
static char *staff_tbl07[2] = { "Hiroshi Ohno" };
static char *staff_tbl08[2] = { "Hiroaki Kondo" };
static char *staff_tbl09[2] = { "Kazuya Takimoto" };
static char *staff_tbl10[2] = { "Masayuki Endou" };
static char *staff_tbl11[2] = { "SHINKIRO" };
static char *staff_tbl12[2] = { "SHOEI" };
static char *staff_tbl13[2] = { "SAKOMIZU" };
/* the scrolling staff list; a line of a single digit marks the height of that picture */
#if defined(TARGET_JP) || defined(TARGET_EU)
static char *staff_tblxx[173] = {
#else
static char *staff_tblxx[168] = {
#endif
    "8",
    " ",
    "VJ motordrive",
    " ",
    " ",
    " ",
    "0",
    " ",
    "All songs produced",
    "by Noriyuki(Alpha) Asakura",
    " ",
    "All songs composed",
    "by Noriyuki Asakura",
    " ",
    "All songs mixed",
    "by Kazuo Kuwabara",
    " ",
    "All songs mastered",
    "by Kazuo Kuwabara",
    " ",
    "All songs audio edited",
    "and computer programmed",
    "by Noriyuki Asakura, Kentaro!",
    "and Atsushi Saitou",
    " ",
    "Guitar:",
    "Hiroyuki Otsuki",
    "Kiyotsugu Amano",
    " ",
    "Keyboard:",
    "Hiroshi Matsubara",
    " ",
    "Bass:",
    "Tatsuhiko Hizawa",
    "Motohiro Katou",
    " ",
    "Sax and Flute:",
    "Toshihiko Hurumura",
    " ",
    "Vocal:",
    "Maiko Kubo",
    " ",
    "Chorus:",
    "Maiko Kubo",
    " ",
    "Lyrics written",
    "by Eiichi Miyazawa",
    " ",
    " ",
    " ",
    "1",
    " ",
    "by UDON ENTERTAINMENT CORP.",
    " ",
    "Arnold Tsang",
    "Alvin Lee",
    "Andrew Hou",
    "Omar Dogan",
    "Gary Yeung",
    "Christine Choi",
    " ",
    "Long Vo",
    "Joe Vriens",
    "M3TH",
    "Calvin Lo",
    " ",
    "Ken Siu-Chong",
    "and Erik Ko",
    " ",
    " ",
    " ",
    "2",
    " ",
    "Ben Judd",
    "Kaori Funakoshi",
    "Ayumi Kambara",
    "David Crislip",
    " ",
    " ",
    " ",
    "3",
    " ",
    "YOSSHI-",
    "CODE-K.S",
    "AF-Kaiser",
    "MASAYUKI MIURA",
    "rain-or-shine.co",
    "saru",
    "yoygi(GOLD RASH)",
    "Rorie.K-R-M",
    "Tomohiro Rider 80001V",
    "KIYOMATSU-TEACHER",
    "YNG\xa5J\xa5MATSUBARA",
    "HISAKIN-Road roller-DAAaaa!!",
    "U-PON",
    "Viewtiful-J",
    "Nure Danyu Takayuki",
    "SHIGEYOSHI KUWAMURA",
    " ",
    " ",
    " ",
    "4",
    " ",
    "OniStyle.com",
    "SENOR",
    "HARUO MURATA",
    " ",
    "Tomi Im@i",
    " ",
    "T.KATAYAMA(UMA)",
    "SOO WATANABE",
    "pa24n",
    " ",
    "TAKI ENOMOTO",
    "",
    "IKEGAWA MASAHIRO",
    "Chikahiro Kawanishi",
    "Toshio Kou",
    "TETSUYA TAKAGI",
    "",
    "H.Suzuki",
    "RYOZO TSUJIMOTO",
    "",
    "MICHIYO AOKI",
    "",
    "shouden",
    "TAKAYOSHI TERADA",
    " ",
#ifdef TARGET_US
    "TANAKA-SAN ",
#elif defined(TARGET_PS2)
    "TSUTOMU IKAI",
    "MASAHIRO TAKAYAMA",
    "YOSHINOBU HARADA",
    "SHOSUKE SUZUKI",
    " ",
    "Norio.Tanaka",
#endif
    " ",
    " ",
    "5",
    " ",
    "Neo_G -H.Ishizawa-",
    " ",
    " ",
    " ",
    "6",
    " ",
    "YOSHINORI ONO",
#ifdef TARGET_PS2
    "HITOMI NISHIMOTO ",
#endif
    "HIDETOSHI ISHIZAWA",
    " ",
    "KENZY ITSUNO",
    " ",
    " ",
    " ",
    "7",
    " ",
    "KEIJI INAFUNE",
    "",
    "",
    "",
    "and ALL CAPCOM STAFF",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "Thank you for playing!!",
};
/* each page of the staff roll's names; the last is the scrolling list */
#ifdef TARGET_PS2
static char **staff_tbl[16] = {
    staff_tbl00, staff_tbl01, staff_tbl02, staff_tbl02x, staff_tbl03, staff_tbl04, staff_tbl05, staff_tbl06,
    staff_tbl07, staff_tbl08, staff_tbl09, staff_tbl10, staff_tbl11, staff_tbl12, staff_tbl13, staff_tblxx,
};
/* each page's picture */
static unsigned short staff_model[16] = { 0, 0, 1, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 17 };
#define STAFF_LIST     15 /* staff_tbl's scrolling list */
#else
static char **staff_tbl[16] = {
    staff_tbl00, staff_tbl01, staff_tbl02, staff_tbl03, staff_tbl04, staff_tbl05, staff_tbl06, staff_tbl07,
    staff_tbl08, staff_tbl09, staff_tbl10, staff_tbl11, staff_tbl12, staff_tbl13, staff_tblxx,
};
/* each page's picture */
static unsigned short staff_model[16] = { 0, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 17 };
#define STAFF_LIST     14
#endif
#ifdef TARGET_US
#define STAFF_TEX_FILE 32 /* the staff roll's first texture in the model file */
#else
#define STAFF_TEX_FILE 3
#endif
static STAFF_TEX staff_tex[2] = {
    { 64, 512, 0, 512, 0, 0, 512, 512 },
    { 0, 256, 0, 256, 0, 0, 256, 256 },
};

/* num of the staff roll's textures, from the model file's file no on */
static inline void staff_tex_load(int no, int num)
{
    int i;

    for (i = 0; i < num; i++) {
        Meltw(GetLinkFileAddress(mdl_load_ptr, no + i), arc_load_ptr);
        mem_tex[128 + i] = flCreateTextureFromTim2_mem(arc_load_ptr, 4);
    }
}

/* the staff roll */
static void ending_staff(void)
{
    flfntSetSize(32, 32);
    switch (Sys->r_no_4) {
    case 0:
        ending_staff00();
        break;
    case 1:
        if (Sys->cnt_0 == 30) {
            screen_fade_set(0xFF000000, 30, SCREEN_FADE_OUT);
        }
        if (--Sys->cnt_0 == 0) {
            Sys->r_no_4++;
            Sys->cnt_1 = 0;
            Sys->cnt_2 = 0;
        }
        break;
    case 2: {
        WORK *w;

        Work_chain_init(7);
        release_texture(128, 4);
        staff_tex_load(Sys->cnt_1 % 7 * 4 + 4, 4);
        Sys->r_no_4++;
        Sys->cnt_0 = 200;
        if ((w = Pull_work(0, 7, 1))) {
            w->jmp_addr = staff00_move;
            w->type = 0;
            w->model_id = 0;
            w->obj = end_mdlw_ptr[0];
            w->pos = pos_tbl;
            w->scale = scale_tbl;
            if ((w = Pull_work(0, 7, 1))) {
                w->jmp_addr = staff01_move;
                w->type = 1;
                w->pos = pos_tbl;
                w->scale = scale_tbl;
            }
        }
        screen_fade_set(0xFF000000, 30, SCREEN_OPEN);
        break;
    }
    case 3:
        if (Sys->cnt_0 == 20) {
            screen_fade_set(0xFF000000, 20, SCREEN_CLOSE);
        }
        if (--Sys->cnt_0 == 0) {
            Sys->r_no_4++;
            Sys->cnt_0 = 20;
        }
        Sys->cnt_2++;
        if (Sys->cnt_2 > 384) {
            Sys->cnt_2 = 384;
        }
        break;
    case 4:
        ending_staff04();
        break;
    case 5:
        if (staff_end) {
            Sys->r_no_4++;
        } else {
            Sys->cnt_1++;
        }
        staff_disp2();
        break;
    case 6:
        if (Sys->cnt_0 == 30) {
            screen_fade_set(0xFF000000, 30, SCREEN_FADE_OUT);
            sdStreamFadeOutN(30);
        }
        if (--Sys->cnt_0 == 0) {
            Sys->r_no_3++;
            Sys->r_no_7 = 0;
            Sys->r_no_6 = 0;
            Sys->r_no_5 = 0;
            Sys->r_no_4 = 0;
            Sys->cnt_2 = 0;
            Sys->cnt_1 = 0;
            Sys->cnt_0 = 0;
            Work_chain_init(7);
        }
        staff_disp2();
        break;
    }
    if (!screen_fade_ck() && Sys->r_no_4 && Sys->r_no_4 < 6 && Clear_demo_cut()) {
        Sys->r_no_4 = 6;
        Sys->cnt_0 = 30;
    }
    Work_move(7);
    if (Sys->r_no_4 == 0) {
        return;
    }
    if (Sys->r_no_4 < 2) {
        GameTransSet(draw_staff);
        return;
    }
    if (Sys->r_no_4 < 5) {
        GameTransSet(draw_staff2);
    }
    GameTransSet(draw_ending);
}

static void ending_staff00(void)
{
    CAMERA_WORK *cam = &cam_w[2];

    if (screen_fade_ck()) {
        return;
    }
    Sys->r_no_4++;
    Sys->cnt_0 = 180;
    Texture_Init();
    Work_init_all();
    staff_load_model();
    staff_tex_load(STAFF_TEX_FILE, 1);
    CpSnd_stream_play(24);
    screen_fade_set(0xFF000000, 30, SCREEN_FADE_IN);
    sdStreamFadeInN(30);
    cam->pos.x = 0.0f;
    cam->pos.y = 0.0f;
    cam->pos.z = 300.0f;
    cam->tar.x = 0.0f;
    cam->tar.y = 0.0f;
    cam->tar.z = -1.0f;
}

static void ending_staff04(void)
{
    WORK *w;
    short i;

    if (--Sys->cnt_0 == 0) {
        if (++Sys->cnt_1 < 14) {
            Sys->r_no_4 = 2;
            Sys->cnt_2 = 0;
            return;
        }
        Sys->r_no_4++;
        Sys->cnt_0 = 180;
        Sys->cnt_1 = 0;
        Sys->cnt_2 = 0;
        staff_end = 0;
        Work_chain_init(7);
        for (i = 0; i < 9; i++) {
            if (!(w = Pull_work(0, 7, 1))) {
                return;
            }
            w->jmp_addr = staff02_move;
            w->type = i;
            w->model_id = 0;
            w->obj = end_mdlw_ptr[0];
            w->pos = pos_tbl;
            w->scale = scale_tbl;
        }
        screen_fade_set(0xFF000000, 30, SCREEN_FADE_IN);
    }
}

static void ending_exit(void)
{
    Sys->r_no_2 = 5;
    Sys->r_no_3 = 0;
    Sys->r_no_4 = 0;
    Sys->r_no_5 = 0;
    Sys->r_no_6 = 0;
    Sys->r_no_7 = 0;
    Sys->entry_flag = 0;
}

/* the ending scene's pictures, one for each stop of character no's table */
static void ending_init_sub(PLW *pw, unsigned char no)
{
    WORK *w;
    ED_TBL *tbl;
    short i;
    short j;
    unsigned short max;

    j = pw->pl_new_buff[0] != no;
    tbl = ed_tbl[no];
    max = ed_max[no];
    Sys->cnt_1 = max - 1;
    Sys->cnt_2 = 120;
    ed_move_pos = -ed_pos_tbl[no][0];
    cam_move_z = (ed_pos_tbl[no][1] - 300.0f) / 120.0f;
    for (i = 0; i < max; i++, tbl++) {
        if (!(w = Pull_work(0, 7, 1))) {
            return;
        }
        w->in_screen = 1;
        w->draw_type = 1072;
        w->jmp_addr = ed_move;
        w->argb.a = 0.0f;
        w->argb.r = 0.0f;
        w->argb.g = 0.0f;
        w->argb.b = 0.0f;
        w->type = i;
        w->model_id = i;
        w->obj = end_mdlw_ptr[j];
        w->pos = pos_tbl;
        w->scale = scale_tbl;
        w->speed.x = -(float)tbl->pos;
        w->timer0 = tbl->tim;
        w->timer1 = tbl->tim;
    }
}

/* a picture of the ending scene: it fades in at its stop, then fades out as the camera moves on */
static void ed_move(WORK *w)
{
    CAMERA_WORK *cam;

    switch (w->routine_0) {
    case 0:
        if (w->speed.x == cam_w[2].pos.y) {
            w->routine_0++;
        }
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            w->argb.a += 0.05f;
            if (w->argb.a > 1.0f) {
                w->argb.a = 1.0f;
                w->routine_1++;
            }
            w->argb.r = w->argb.a;
            w->argb.g = w->argb.a;
            w->argb.b = w->argb.a;
            break;
        case 1:
            if (--w->timer0 == 0) {
                w->routine_1++;
            }
            break;
        case 2:
            w->routine_1 = 0;
            w->routine_0 = 2;
            w->timer0 = w->timer1;
            cam = &cam_w[2];
            if (w->type == Sys->cnt_1 && Sys->r_no_4 != 3) {
                Sys->r_no_4 = 2;
                cam_move_y = (ed_move_pos - 64.0f - cam->pos.y) / 120.0f;
            }
            break;
        }
        break;
    case 2:
        cam = &cam_w[2];
        switch (w->routine_1) {
        case 0:
            if (Sys->r_no_4 == 3) {
                w->routine_1++;
            }
            break;
        case 1:
            w->argb.a += 0.025f;
            if (w->argb.a > 1.0f) {
                w->argb.a = 1.0f;
                w->routine_1++;
            }
            w->argb.r = w->argb.a;
            w->argb.g = w->argb.a;
            w->argb.b = w->argb.a;
            break;
        case 2:
            if (Sys->r_no_4 != 3) {
                Push_work(w);
            }
            break;
        }
        if (cam->pos.y == 224.0f) {
            w->routine_0 = 0;
        }
        break;
    }
}

/* the staff roll's picture: it slides in from the left, stays, then slides out right */
static void staff00_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->pos.x = -600.0f;
        w->pos.y = 0.0f;
        w->speed.x = 40.0f;
        w->model_id = staff_model[Sys->cnt_1];
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            w->pos.x += w->speed.x;
            w->speed.x -= 1.38f;
            if (w->pos.x > 0.0f || w->speed.x < 0.0f) {
                w->pos.x = 0.0f;
                w->speed.x = 0.0f;
                w->routine_1++;
                w->timer0 = 120;
            }
            break;
        case 1:
            if (--w->timer0 == 0) {
                w->routine_1++;
            }
            break;
        case 2:
            w->pos.x += w->speed.x;
            w->speed.x += 1.38f;
            if (w->pos.x > 640.0f) {
                Push_work(w);
            }
            break;
        }
        break;
    }
}

static void staff01_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->pos.x = 600.0f;
        w->pos.y = 0.0f;
        w->speed.x = 40.0f;
        break;
    case 1:
        staff01_m(w);
        break;
    }
}

/* page no's names of the staff roll, beside its picture */
static inline void staff_name_disp(WORK *w, char no)
{
    char ***mes_tbl = staff_tbl;
    int i;

    for (i = 0; mes_tbl[no][i]; i++) {
#ifdef TARGET_PS2
        if (no == 2) {
            flfntLocate(272.0f + w->pos.x, 320 + i * 48); /* the long name sits further left */
        } else {
            flfntLocate(320.0f + w->pos.x, 320 + i * 48);
        }
#else
        flfntLocate(320.0f + w->pos.x, 320 + i * 48);
#endif
        flfntPrintf("%s", mes_tbl[no][i]);
    }
}

/* the names slide in from the right, stay, then slide out left */
static void staff01_m(WORK *w)
{
    switch (w->routine_1) {
    case 0:
        w->pos.x -= w->speed.x;
        w->speed.x -= 1.38f;
        if (w->pos.x < 0.0f || w->speed.x < 0.0f) {
            w->pos.x = 0.0f;
            w->speed.x = 0.0f;
            w->routine_1++;
            w->timer0 = 120;
        }
        staff_name_disp(w, Sys->cnt_1);
        break;
    case 1:
        if (--w->timer0 == 0) {
            w->routine_1++;
        }
        staff_name_disp(w, Sys->cnt_1);
        break;
    case 2:
        w->pos.x -= w->speed.x;
        w->speed.x += 1.38f;
#ifdef TARGET_PS2
        staff_name_disp(w, Sys->cnt_1);
        if (w->pos.x < -640.0f) {
            Push_work(w);
        }
#else
        if (w->pos.x < -640.0f) {
            Push_work(w);
        }
        staff_name_disp(w, Sys->cnt_1);
#endif
        break;
    }
}

/* a picture of the scrolling staff list, kept at its line's height */
static void staff02_move(WORK *w)
{
    short yy;

    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->model_id = w->type + 13;
        break;
    case 1:
        yy = staff_yyy[w->type];
        if (yy < -64) {
            Push_work(w);
        } else if (yy < 448) {
            w->in_screen = 1;
            w->pos.y = 64 - yy;
        } else {
            w->in_screen = 0;
        }
        break;
    }
}

/* the scrolling staff list: a line of a digit only places that picture */
static void staff_disp2(void)
{
    char ***mes_tbl = staff_tbl;
    short yy;
    int i;
    unsigned char c;

    for (i = 0; mes_tbl[STAFF_LIST][i]; i++) {
        yy = (short)(448 + i * 32) - Sys->cnt_1;
        c = mes_tbl[STAFF_LIST][i][0];
        if (c > '0' - 1 && c <= '9') {
            staff_yyy[c - '0'] = yy;
        } else if (yy > -64 && yy < 448) {
            flfntLocate(64, yy);
            flfntPrintf("%s", mes_tbl[STAFF_LIST][i]);
        }
    }
    if (yy == 180) {
        staff_end = 1;
    }
}

static void draw_staff(void)
{
    FLStrip strip;

    flSetRenderState(FLRENDER_ALPHABLENDMODE, 50);
    flSetRenderState(FLRENDER_TEXTUREFILTER, 0x10000);
    flReloadTexture(1, &mem_tex[128]);
    flSetRenderState(FLRENDER_TEXSTAGE0, mem_tex[128]);
    strip.x = staff_tex[0].x;
    strip.w = staff_tex[0].w;
    strip.y = staff_tex[0].y;
    strip.h = staff_tex[0].h;
    strip.c = 0xFFFFFFFF;
    strip.t1.u = staff_tex[0].u1;
    strip.t1.v = staff_tex[0].v1;
    strip.t2.u = staff_tex[0].u2;
    strip.t2.v = staff_tex[0].u2; /* u2, not v2: the texture is square */
    flps0008(&strip);
    flSetRenderState(FLRENDER_TEXTUREFILTER, 0);
}

static void draw_staff2(void)
{
    FLSprite vtx;
    float z;
    int i;

    flSetRenderState(FLRENDER_ALPHABLENDMODE, 50);
    flSetRenderState(FLRENDER_TEXTUREFILTER, 0x10000);
    z = calc_2d_zpos(-0.9f);
    for (i = 0; i < 4; i++) {
        flReloadTexture(1, &mem_tex[128 + i]);
        flSetRenderState(FLRENDER_TEXSTAGE0, mem_tex[128 + i]);
        vtx.v1.x = 256.0f * i - Sys->cnt_2;
        vtx.v1.y = 112.0f;
        vtx.v2.x = 256.0f + 256.0f * i - Sys->cnt_2;
        vtx.v2.y = 304.0f;
        vtx.v1.z = vtx.v2.z = z;
        vtx.v1.w = vtx.v2.w = 1.0f;
        vtx.c = 0xFFFFFFFF;
        vtx.t1.s = 0.0f;
        vtx.t1.t = 0.125f;
        vtx.t2.s = 1.0f;
        vtx.t2.t = 0.875f;
        flps0F00(&vtx);
    }
    flSetRenderState(FLRENDER_TEXTUREFILTER, 0);
}
