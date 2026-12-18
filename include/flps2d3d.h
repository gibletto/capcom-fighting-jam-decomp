/* The foundation library's materials and clays (meshes). */
#ifndef FLPS2D3D_H
#define FLPS2D3D_H

#include "work.h"

#define FL_CLAY_MAX 1024      /* the clay handles */
#define FLCLAY_KEEPMATERIAL 2 /* a clay flag: build its material packets once, not each time it is drawn */
#define FLCLAY_NOCOPY 4       /* a clay flag: keep no copy of the caller's clay, so its packets are never rebuilt */
#define FLCLAY_FRAMETEX 0x20  /* a clay flag: its texture is the frame buffer, so st is scaled to it */

/* FLClay.desc */
#define CLAY_INDEXED 0x1000      /* each primitive lists its vertices' indexes */
#define CLAY_MESH 0x20000
#define CLAY_MATERIALS 0x100000  /* each primitive has its material */
#define CLAY_SKINNED 0x200000    /* each primitive has its index list's kind */

/* each primitive's first halfword: its vertex count (CLAY_PRIM_VTX_NUM), and one of these */
#define CLAY_PRIM_NO_CULL 0x4000
#define CLAY_PRIM_CULL 0x8000
#define CLAY_PRIM_VTX_NUM 0x3FFF

/* FLVertexList.desc: what each vertex has */
#define CLAY_VTX_POS 0x1
#define CLAY_VTX_NORMAL 0x4
#define CLAY_VTX_ST 0x10
#define CLAY_VTX_COLOR 0x20
#define CLAY_VTX_WEIGHT 0x100

typedef struct {
    float r; /* 0x0 */
    float g; /* 0x4 */
    float b; /* 0x8 */
    float a; /* 0xC */
} FLColor;

typedef struct {
    unsigned int desc; /* 0x00 */
    FLColor diffuse;   /* 0x04 */
    FLColor specular;  /* 0x14 */
    FLColor ambient;   /* 0x24 */
    FLColor emissive;  /* 0x34 */
    unsigned int tex;  /* 0x44 */
    int power;         /* 0x48 */
} FLMaterial;

/* a light, as flSetRenderState's FLRENDER_LIGHT0 to FLRENDER_LIGHT2 take it */
typedef struct {
    unsigned int desc;  /* 0x00 */
    FLColor diffuse;    /* 0x04 */
    FLColor specular;   /* 0x14 */
    FLColor ambient;    /* 0x24 */
    Vec3 direction;     /* 0x34 */
    Vec3 position;      /* 0x40 */
    float Attenuation0; /* 0x4C */
    float Attenuation1; /* 0x50 */
    float Attenuation2; /* 0x54 */
    float Range;        /* 0x58 */
    float theta;        /* 0x5C */
    float phi;          /* 0x60 */
    float Falloff;      /* 0x64 */
} FLLight;

/* a clay's vertices */
typedef struct {
    unsigned int desc;       /* 0x0 */
    void *ptr;               /* 0x4 */
    int count;               /* 0x8 */
    unsigned int total_size; /* 0xC */
} FLVertexList;

/* a clay as plAMOCreateClayFromImage builds it, before it has a handle */
typedef struct {
    unsigned int desc;           /* 0x00 */
    int count;                   /* 0x04 */
    void *ptr;                   /* 0x08 */
    FLVertexList ver;            /* 0x0C */
    unsigned int total_size;     /* 0x1C */
    unsigned short total_material; /* 0x20 */
    unsigned short radius;       /* 0x22 */
} FLClay;

/* a skinned shader's skeleton */
typedef struct {
    unsigned int skeleton_idx;   /* 0x0 */
    unsigned int max_skeleton;   /* 0x4 */
    unsigned int param_100_size; /* 0x8 */
} FLPS2WeightParam;

/* a VU1 shader: its microcode, the routine building its matrices, and the data it takes and gives */
typedef struct {
    unsigned int micro_dma_adrs;        /* 0x00 */
    unsigned int micro_prog_adrs;       /* 0x04 */
    unsigned int micro_start_adrs;      /* 0x08 */
    unsigned int micro_end_adrs;        /* 0x0C */
    unsigned int matrix_func;           /* 0x10 */
    unsigned int material_data_type;    /* 0x14 */
    unsigned int input_vert_data_type;  /* 0x18 */
    unsigned int output_vert_data_type; /* 0x1C */
    unsigned int vu_mem_size;           /* 0x20 */
    float max_color;                    /* 0x24 */
    FLPS2WeightParam *weight_param;     /* 0x28 */
} FLPS2ShaderParam;

/* a clay handle's clay: its model data in system memory, and the materials and textures it draws with */
typedef struct {
    unsigned int flag;                  /* 0x000 */
    unsigned int desc;                  /* 0x004 */
    unsigned int ver_desc;              /* 0x008 */
    unsigned int render_state;          /* 0x00C */
    unsigned int mlclay_data_size;      /* 0x010 */
    unsigned int mlclay_handle;         /* 0x014 */
    unsigned int model_size;            /* 0x018 */
    unsigned int model_handle;          /* 0x01C */
    unsigned int model_data_adrs;       /* 0x020 */
    unsigned int send_data_offset;      /* 0x024 */
    unsigned int send_data_size;        /* 0x028 */
    unsigned int vertex_tag_offset;     /* 0x02C */
    unsigned int vertex_tag_size;       /* 0x030 */
    int material_list_num;              /* 0x034 */
    int texture_reload_num;             /* 0x038 */
    unsigned int all_poly_num;          /* 0x03C */
    unsigned int all_vert_num;          /* 0x040 */
    unsigned int all_material_num;      /* 0x044 */
    int micro_code_no;                  /* 0x048 */
    FLPS2ShaderParam *shader_ptr;       /* 0x04C */
    int radius;                         /* 0x050 */
    unsigned int matrix_use_flag;       /* 0x054 */
    int dummy[2];                       /* 0x058 */
    unsigned char material_list[32];    /* 0x060 */
    unsigned int material_tex_list[32]; /* 0x080 */
    unsigned int texture_list[32];      /* 0x100 */
} FLPS2Clay;

unsigned int flCreateClayHandle(FLClay *lpclay, unsigned int flag);
void flPS2GetClaySize(FLClay *lpClay, FLPS2Clay *lpflPS2Clay, int flag);
void flPS2ConvClayData(FLClay *srcClay, FLPS2Clay *dstClay);
void flPS2MakeMaterialDmaData(FLPS2Clay *lpflPS2Clay, int material_num, unsigned int material_type,
                              unsigned int material_ptr, unsigned char *material_list);
int flReleaseClayHandle(unsigned int handle);
int flExecuteClay(); /* takes the handle only, though drawsub also passes 0 */
void flPS2ClayRetouchMaterialTag(void);

#endif
