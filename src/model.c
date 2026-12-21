/* model: the work areas of loaded models, and their materials, clays and render states. */
#include "sysdemo.h"
#include "model.h"
#include "loader.h"
#include "sub0.h"
#include "string.h"
#include "plAMO.h"
#include "flps2d3d.h"
#include "flps2etc.h"
#include "flps2motion.h"
#include "flps2render.h"

/* how many slots each heap has: a slot is 1 while it is in use */
#define MDLW_MAX 64
#define CLAY_MAX 640
#define HIERARCHY_MAX 128
#define MATERIAL_MAX 1024

/* each heap's count of slots in use, in set_m_suu */
#define SUU_MATERIAL 5
#define SUU_HIERARCHY 6
#define SUU_CLAY 7
#define SUU_MDLW 8

/* the room each slot takes in its heap area */
#define MDLW_SIZE 0x80
#define CLAY_SIZE 0xA8
#define MATERIAL_SIZE 0x50

/* where a model file's hierarchy starts, for model_work_set */
#define HIE_OFFSET 0x128000

unsigned char mdlw_heap[MDLW_MAX];
unsigned char clay_heap[CLAY_MAX];
unsigned char material_heap[MATERIAL_MAX];
unsigned char hierarchy_heap[HIERARCHY_MAX];

/* render state values, by the index in a model's attributes */
static unsigned int shader_type[12] = { 2, 0x200, 0, 0x200, 0, 0, 2, 0, 2, 0x300, 2, 0x800 };
static unsigned int clay_type[4] = { 6, 4, 2, 0 };
static unsigned int aa_material[2] = { 0, 2 };
static unsigned int aa_fog[2] = { 0x8000, 0 };
static unsigned int aa_light[9];
static unsigned int aa_specular[4] = { 0, 0, 4, 0x10 };
static unsigned int aa_scissor[2] = { 0, 1 };
static unsigned int aa_fadecol[2] = { 1, 0 };
static unsigned int aa_uvscroll[2] = { 0, 1 };
static unsigned int aa_cull[4] = { 0, 0x20, 0x40, 0x60 };
static unsigned int aa_alpha_src[10] = { 0, 1, 4, 5, 2, 3, 8, 9, 6, 7 };
static unsigned int aa_alpha_ope[3] = { 0, 1, 2 };
static unsigned int aa_filt[2] = { 1, 0 };
static unsigned int aa_addr[3] = { 0, 0x20000, 0x40000 };

static int get_start_clay(int suu);
static int get_start_material(int suu);

/* marks num slots of a heap from top as used, and counts them */
static inline void heap_use(void *heap, int top, int num, int suu)
{
    int i;

    for (i = 0; i < num; i++) {
        ((unsigned char *)heap)[top + i] = 1;
    }
    set_m_suu[suu] += num;
}

/* frees num slots of a heap from top */
static inline void heap_free(void *heap, int top, int num, int suu)
{
    int i;

    for (i = 0; i < num; i++) {
        ((unsigned char *)heap)[top + i] = 0;
    }
    set_m_suu[suu] -= num;
}

void model_work_init(void)
{
    memset(mdlw_heap_area, 0, MDLW_SIZE * MDLW_MAX);
    heap_free(material_heap, 0, MATERIAL_MAX, SUU_MATERIAL);
    heap_free(hierarchy_heap, 0, HIERARCHY_MAX, SUU_HIERARCHY);
    heap_free(clay_heap, 0, CLAY_MAX, SUU_CLAY);
    heap_free(mdlw_heap, 0, MDLW_MAX, SUU_MDLW);
    set_m_suu[SUU_MATERIAL] = set_m_suu[SUU_HIERARCHY] = set_m_suu[SUU_CLAY] = set_m_suu[SUU_MDLW] = 0;
}

/* sets the render states a model's attributes ask for, and packs its blending into param for clay_attr_set */
static void Attribute_from_amo(AMO_ATTRIBUTE *attr, unsigned int *param)
{
    flSetRenderState(FLRENDER_MATERIAL, aa_material[attr->material]);
    flSetRenderState(FLRENDER_FOGENABLE, aa_fog[attr->fog]);
    flSetRenderState(FLRENDER_LIGHTING, aa_light[attr->light]);
    flSetRenderState(FLRENDER_SPECULAR, aa_specular[attr->specular]);
    flSetRenderState(FLRENDER_SCISSOR, aa_scissor[attr->scissor]);
    flSetRenderState(FLRENDER_FADECOLORENABLE, aa_fadecol[attr->fadecol]);
    flSetRenderState(FLRENDER_UVSCROLL, aa_uvscroll[attr->uvscroll]);
    flSetRenderState(FLRENDER_CULL, aa_cull[attr->cull]);
    if (aa_fadecol[attr->fadecol] == 1) {
        flSetRenderState(FLRENDER_FADECOLOR, 0xFFFFFFFF);
    }
    switch (attr->special_shader) {
    case 6:
        flSetRenderState(FLRENDER_SHADER, 0x6000000);
        break;
    case 5:
        flSetRenderState(FLRENDER_SHADER, 0x5000000);
        break;
    case 0:
    default:
        flSetRenderState(FLRENDER_SHADER, 0);
        break;
    }
    *param = 1;
    *param |= (attr->fadecol & 1) << 1;
    *param |= (attr->alpha_src & 0xF) << 2;
    *param |= (attr->alpha_dst & 0xF) << 6;
    *param |= (attr->alpha_op & 3) << 10;
    *param |= (attr->tex_filt & 1) << 12;
    *param |= (attr->tex_addr & 3) << 13;
}

/* sets the blending Attribute_from_amo packed into a clay's attr */
void clay_attr_set(unsigned int attr)
{
    if (attr & 1) {
        SetTrnslMode(aa_alpha_src[attr >> 2 & 0xF], aa_alpha_src[attr >> 6 & 0xF]);
        SetOpeMode(aa_alpha_ope[attr >> 10 & 3]);
        SetFilterMode(aa_filt[attr >> 12 & 1]);
        flSetRenderState(FLRENDER_TEXTUREADDRESSING, aa_addr[attr >> 13 & 3]);
    }
}

/* makes a clay for each model of w's file, with the render states h_type and the models' attributes ask for */
static void mkModel(MDLW *w, unsigned short h_type)
{
    FMS_FRAME tmp_frame;
    int i;
    int j;
    FLClay clay;
    MODEL_CLAY *mw;
    int cl_type;
    char *llp;
    FLMaterial *material;
    AMO_ATTRIBUTE attr;
    static unsigned int fog_type[2] = { 0, 0x8000 };

    cl_type = (h_type & MDL_CLAY_TYPE) / 256;
    llp = (char *)w->mdl_adrs;
    w->model_num = plAMOGetModelNum(llp);
    if (w->model_num == 0) {
        system_error("MODEL NUM IS ZERO !!", 0, 0, 0);
    }
    i = get_start_clay(w->model_num);
    if (i < 0) {
        return;
    }
    w->model_top = i;
    mw = (MODEL_CLAY *)((int)clay_heap_area + i * CLAY_SIZE);
    w->model_ptr = mw;
    heap_use(clay_heap, i, w->model_num, SUU_CLAY);
    material = (FLMaterial *)w->material_ptr;
#ifdef HOST_PORT
    plAMOKeep(1);
#endif
    for (i = 0; i < w->model_num; i++, mw++) {
        if (plAMOGetModelAttribute(&attr, llp, i) >= 0) {
            Attribute_from_amo(&attr, &mw->clay_attr);
            if (h_type & MDL_FOG) {
                flSetRenderState(FLRENDER_FOGENABLE, fog_type[1]);
            }
            if (h_type & MDL_FADECOL) {
                flSetRenderState(FLRENDER_FADECOLORENABLE, 1);
            }
            if (h_type & MDL_CULL) {
                flSetRenderState(FLRENDER_CULL, 0x20);
            }
        } else {
            mw->clay_attr = 0;
            flSetRenderState(FLRENDER_FADECOLORENABLE, 0);
            flSetRenderState(FLRENDER_SCISSOR, 0);
            flSetRenderState(FLRENDER_UVSCROLL, 0);
            flSetRenderState(FLRENDER_CULL, 0);
            flSetRenderState(FLRENDER_MATERIAL, shader_type[0]);
            if (h_type & MDL_FOG) {
                flSetRenderState(FLRENDER_FOGENABLE, fog_type[1]);
            } else {
                flSetRenderState(FLRENDER_FOGENABLE, fog_type[0]);
            }
            if (h_type & MDL_SPECULAR) {
                flSetRenderState(FLRENDER_SPECULAR, 4);
            } else {
                flSetRenderState(FLRENDER_SPECULAR, 0);
            }
            if (h_type & MDL_LIGHT) {
                flSetRenderState(FLRENDER_LIGHTING, shader_type[5]);
            } else {
                flSetRenderState(FLRENDER_LIGHTING, shader_type[1]);
            }
            if (h_type & MDL_CULL) {
                flSetRenderState(FLRENDER_CULL, 0x20);
            } else {
                flSetRenderState(FLRENDER_CULL, 0);
            }
        }
        mw->material_list_num = plAMOGetMaterialListNum(llp, i);
        if (mw->material_list_num == 0) {
            system_error("MATERIAL LIST NUM ERROR !!", i, w->model_num, 0);
        }
        if (plAMOGetMaterialList(llp, i, mw->material_list) == 0) {
            system_error("MATERIAL LIST ERROR !!", i, w->model_num, 0);
        }
        for (j = 0; j < (int)mw->material_list_num; j++) {
            flSetRenderState(FLRENDER_MATERIAL0 + j, (unsigned int)&material[mw->material_list[j]]);
        }
        flGetFrame(&tmp_frame);
        if (plAMOCreateClayFromImage(&clay, llp, i)) {
            mw->clay_handle = flCreateClayHandle(&clay, clay_type[cl_type]);
        } else {
            system_error("CREATE CLAY FAIL !!", i, w->model_num, 0);
            mw->clay_handle = -1;
        }
        flReleaseFrame(&tmp_frame);
    }
#ifdef HOST_PORT
    plAMOKeep(0);
#endif
    flSetRenderState(FLRENDER_FOGENABLE, 0);
    flSetRenderState(FLRENDER_FADECOLORENABLE, 0);
    flSetRenderState(FLRENDER_SCISSOR, 0);
}

/* takes material slots for the materials of m's file and reads them in; -1 if there is no room */
static int mkMaterial(MDLW *m, void *m_adr)
{
    int i;
    int start;
    int num;
    FLMaterial *mat;

    num = (short)plAMOGetMaterialNum(m_adr);
    if (num == 0) {
        system_error("MATERIAL NUM IS ZERO !!", 0, 0, 0);
    }
    start = get_start_material(num);
    if (start < 0) {
        return -1;
    }
    m->material_top = start;
    m->material_num = num;
    m->material_ptr = (unsigned int)material_heap_area + start * MATERIAL_SIZE;
    heap_use(material_heap, start, num, SUU_MATERIAL);
    mat = (FLMaterial *)m->material_ptr;
#ifdef HOST_PORT
    plAMOKeep(1);
#endif
    for (i = 0; i < m->material_num; i++) {
        plAMOSetMaterialData(m_adr, i, mat);
        mat->tex = mem_tex[m->tex_top_idx + mat->tex];
        mat++;
    }
#ifdef HOST_PORT
    plAMOKeep(0);
#endif
    return 0;
}

MDLW *model_work_set(short id, unsigned int m_adr, short t_idx, TEX_LIST *tlist, unsigned short h_type)
{
    MDLW *w = (MDLW *)((int)mdlw_heap_area + id * MDLW_SIZE);

    w->be_flag = 1;
    w->use_type = 0;
    w->type = 0;
    w->mdl_adrs = m_adr;
    w->hie_adrs = m_adr + HIE_OFFSET;
    w->tex_top_idx = t_idx;
    if (tlist) {
        w->tex_ctr = tlist->num;
        load_texlist(tlist, t_idx, 0);
    } else {
        w->tex_ctr = 0;
    }
    if (mkMaterial(w, (void *)m_adr) == -1) {
        return 0;
    }
    mkModel(w, h_type);
    return w;
}

MDLW *model_work_set2(short id, unsigned int m_adr, short t_idx, unsigned short h_type)
{
    char *model;
    char *hierarchy;
    MDLW *w = (MDLW *)((int)mdlw_heap_area + id * MDLW_SIZE);

    w->be_flag = 1;
    w->use_type = 0;
    w->type = 0;
    w->tex_top_idx = t_idx;
    if (t_idx) {
        w->tex_ctr = load_texlist3(m_adr, t_idx, 0);
    } else {
        w->tex_ctr = 0;
    }
    model = GetLinkFileAddress((void *)m_adr, 0);
    hierarchy = GetLinkFileAddress((void *)m_adr, 1);
    w->mdl_adrs = (unsigned int)model;
    w->hie_adrs = (unsigned int)hierarchy;
    if (mkMaterial(w, model) == -1) {
        return 0;
    }
    mkModel(w, h_type);
    return w;
}

MDLW *model_work_set3(short id, unsigned int m_adr, short t_idx, unsigned short h_type)
{
    char *model;
    char *hierarchy;
    MDLW *w = (MDLW *)((int)mdlw_heap_area + id * MDLW_SIZE);

    w->be_flag = 1;
    w->use_type = 0;
    w->type = 0;
    w->tex_top_idx = t_idx;
    w->tex_ctr = load_texlist3(m_adr, t_idx, 0);
    win_load_file(t_idx + w->tex_ctr, 0);
    win_load_file(t_idx + w->tex_ctr + 1, 1);
    model = GetLinkFileAddress((void *)m_adr, 0);
    hierarchy = GetLinkFileAddress((void *)m_adr, 1);
    w->mdl_adrs = (unsigned int)model;
    w->hie_adrs = (unsigned int)hierarchy;
    if (mkMaterial(w, model) == -1) {
        return 0;
    }
    mkModel(w, h_type);
    return w;
}

/* the arcade keeps the sum loops rolled, their index starting from a register */
#pragma opt_unroll_loops off
#pragma opt_propagation off
/* the first of suu free material slots in a row, or -1 */
static int get_start_material(int suu)
{
    int i;
    int a;
    int start;

    start = 0;
    if (suu == 0) {
        return 0;
    }
    while (1) {
        for (i = start; i < MATERIAL_MAX; i++) {
            if (material_heap[i] == 0) {
                break;
            }
        }
        if (i >= MATERIAL_MAX) {
            return -1;
        }
        start = i;
        if (start + suu > MATERIAL_MAX) {
            return -1;
        }
        for (a = 0, i = 0; i < suu; i++) {
            a += material_heap[start + i];
        }
        if (a == 0) {
            break;
        }
        start += suu;
    }
    return start;
}

/* the first of suu free clay slots in a row, or -1 */
static int get_start_clay(int suu)
{
    int i;
    int a;
    int start;

    start = 0;
    if (suu == 0) {
        return 0;
    }
    while (1) {
        for (i = start; i < CLAY_MAX; i++) {
            if (clay_heap[i] == 0) {
                break;
            }
        }
        if (i >= CLAY_MAX) {
            return -1;
        }
        start = i;
        if (start + suu > CLAY_MAX) {
            return -1;
        }
        for (a = 0, i = 0; i < suu; i++) {
            a += clay_heap[start + i];
        }
        if (a == 0) {
            break;
        }
        start += suu;
    }
    return start;
}

/* the first of suu free model works in a row, or -1 */
int get_start_mdlw(int suu)
{
    int i;
    int a;
    int start;

    start = 0;
    if (suu == 0) {
        return 0;
    }
    while (1) {
        for (i = start; i < MDLW_MAX; i++) {
            if (mdlw_heap[i] == 0) {
                break;
            }
        }
        if (i >= MDLW_MAX) {
            return -1;
        }
        start = i;
        if (start + suu > MDLW_MAX) {
            return -1;
        }
        for (a = 0, i = 0; i < suu; i++) {
            a += mdlw_heap[start + i];
        }
        if (a == 0) {
            break;
        }
        start += suu;
    }
    return start;
}
#pragma opt_propagation reset
#pragma opt_unroll_loops reset

MDLW *get_mdlw_ptr(int start)
{
    return (MDLW *)((int)mdlw_heap_area + start * MDLW_SIZE);
}

void set_used_mdlw(int start, int suu)
{
    int i;

    for (i = 0; i < suu; i++) {
        mdlw_heap[start + i] = 1;
    }
    set_m_suu[SUU_MDLW] += suu;
}

/* frees a model work and everything its model holds */
void model_work_free(int id)
{
    MDLW *m = (MDLW *)((int)mdlw_heap_area + id * MDLW_SIZE);

    if (m->be_flag) {
        heap_free(material_heap, m->material_top, m->material_num, SUU_MATERIAL);
        heap_free(hierarchy_heap, m->hierarchy_top, m->hierarchy_num, SUU_HIERARCHY);
        heap_free(clay_heap, m->model_top, m->model_num, SUU_CLAY);
        {
            MODEL_CLAY *mw = m->model_ptr;
            int num = m->model_num;
            int i;

            for (i = 0; i < num; i++, mw++) {
                if (mw->clay_handle != -1) {
                    flReleaseClayHandle(mw->clay_handle);
                }
            }
        }
        if (m->tex_ctr) {
            release_texture(m->tex_top_idx, m->tex_ctr);
        }
        {
            int *handle = m->motion_handle;
            int i;

            for (i = 0; i < m->root_num; i++, handle++) {
                if (*handle) {
                    flReleaseInitMotionSetHandle(*handle);
                }
            }
        }
        memset(m, 0, sizeof(MDLW));
    }
}

void all_model_free(void)
{
    int i;

    for (i = 0; i < MDLW_MAX; i++) {
        model_work_free(i);
    }
    /* i is MDLW_MAX here, so this tests the byte after mdlw_heap */
#ifdef HOST_PORT
    /* the arcade and the PS2 link sel_move_spd there: a host tests and clears its low byte the same way */
    {
        extern int sel_move_spd;

        if (((unsigned char *)&sel_move_spd)[0]) {
            ((unsigned char *)&sel_move_spd)[0] = 0;
            set_m_suu[SUU_MDLW]--;
        }
    }
#else
    if (mdlw_heap[i]) {
        mdlw_heap[i] = 0;
        set_m_suu[SUU_MDLW]--;
    }
#endif
}
