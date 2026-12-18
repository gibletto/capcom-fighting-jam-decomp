/* The work areas of loaded models: their textures, materials, clays and render states. */
#ifndef MODEL_H
#define MODEL_H

typedef struct MDLW MDLW;  /* a loaded model: its textures, materials and hierarchy */

/* one of a loaded model's clays and the materials it draws with */
typedef struct {
    unsigned int clay_handle;       /* 0x00 */
    unsigned int clay_attr;         /* 0x04 */
    unsigned int material_list_num; /* 0x08 */
    unsigned int material_list[32]; /* 0x0C */
} MODEL_CLAY;

struct MDLW {
    unsigned char be_flag;                    /* 0x00 */
    unsigned char type;                       /* 0x01 */
    unsigned char color;                      /* 0x02 */
    unsigned char dummy;                      /* 0x03 */
    unsigned int mdl_adrs;                    /* 0x04 */
    short tex_ctr;                            /* 0x08 */
    short tex_top_idx;                        /* 0x0A */
    short material_num;                       /* 0x0C */
    short material_top;                       /* 0x0E */
    unsigned int material_ptr;                /* 0x10 */
    unsigned int hie_adrs;                    /* 0x14 */
    unsigned char free[8];                    /* 0x18 */
    short hierarchy_num;                      /* 0x20 */
    short hierarchy_top;                      /* 0x22 */
    struct _fltHIERARCHY *hierarchy_ptr;      /* 0x24 */
    struct _fltHIERARCHY *hierarchy_ptr2;     /* 0x28 */
    short model_num;                          /* 0x2C */
    short model_top;                          /* 0x2E */
    MODEL_CLAY *model_ptr;                    /* 0x30 */
    int root_num;                             /* 0x34 */
    int anim_num;                             /* 0x38 */
    short root_id[4];                         /* 0x3C */
    struct _fltHIERARCHY *root_hie1[4];       /* 0x44 */
    struct _fltHIERARCHY *root_hie2[4];       /* 0x54 */
    int motion_handle[4];                     /* 0x64 */
    unsigned char hie_type;                   /* 0x74 */
    unsigned char use_type;                   /* 0x75 */
    unsigned char reserve[10];                /* 0x76 */
};

/* a model's textures: how many, and their file numbers */
typedef struct {
    int num;     /* 0x0 */
    int *tex_no; /* 0x4 */
} TEX_LIST;

/* mkModel's h_type: which render states its models are drawn with */
#define MDL_CLAY_TYPE 0x100 /* clay_type[1] instead of clay_type[0] */
#define MDL_LIGHT 0x200
#define MDL_SPECULAR 0x400
#define MDL_FOG 0x800
#define MDL_FADECOL 0x1000
#define MDL_CULL 0x2000

void all_model_free(void);
void model_work_free(int id);
void model_work_init(void);
void set_used_mdlw(int start, int suu);
MDLW *get_mdlw_ptr(int start);
int get_start_mdlw(int suu);
MDLW *model_work_set3(short id, unsigned int m_adr, short t_idx, unsigned short h_type);
MDLW *model_work_set2(short id, unsigned int m_adr, short t_idx, unsigned short h_type);
MDLW *model_work_set(short id, unsigned int m_adr, short t_idx, TEX_LIST *tlist, unsigned short h_type);
void clay_attr_set(unsigned int attr);

#endif
