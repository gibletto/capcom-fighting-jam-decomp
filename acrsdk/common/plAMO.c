/* The foundation library's reader of AMO model files: the models, their materials and meshes, made into clays. */
#include "plAMO.h"
#include "prilay.h"
#include "flps2ps.h"
#pragma inline_depth(4)

/* a chunk of an AMO file: a directory of num chunks, or a header to num items of data */
typedef struct {
    unsigned int desc;  /* AMO_* */
    unsigned int num;
    unsigned int size;  /* the whole chunk's, this header included */
} AMO_CHUNK;

#define AMO_ANY 0xFFFFFFFF  /* GetSubDataAMO: whatever the desc */

/* chunks' descs */
#define AMO_MODEL_DIR 2
#define AMO_MODEL 4
#define AMO_MESH_ATTR 5
#define AMO_MATERIAL_DIR 9
#define AMO_TEXTURE_DIR 10
#define AMO_INDEX_LIST_A 0x30000 /* a mesh's index list is one of these two; a skinned clay keeps which, as 0 or 1 */
#define AMO_INDEX_LIST_B 0x40000
#define AMO_MATERIAL_LIST 0x50000
#define AMO_MATERIAL_INDEX 0x60000
#define AMO_VERTEX 0x70000
#define AMO_NORMAL 0x80000
#define AMO_ST 0xA0000
#define AMO_COLOR 0xB0000
#define AMO_WEIGHT 0xC0000
#define AMO_ATTRIBUTE_DATA 0xF0000

/* a material's data */
typedef struct {
    float ambient[4];     /* 0x00 */
    float diffuse[4];     /* 0x10 */
    float specular[4];    /* 0x20 */
    float specular_decay; /* 0x30 */
    int texture_num;      /* 0x34 */
    int dummy[50];        /* 0x38 */
} AMO_MATERIAL;

/* one of a vertex's weights */
typedef struct {
    unsigned int skeleton_id;
    float weight;
} AMO_VTX_WEIGHT;

/* a material's texture */
typedef struct {
    int tex_reference;  /* 0x00 */
    int w;              /* 0x04 */
    int h;              /* 0x08 */
    int tiling_type;    /* 0x0C */
    int dummy[60];      /* 0x10 */
} AMO_TEXTURE;

/* a clay's vertex, st only when it has CLAY_VTX_ST */
typedef struct {
    Vec3 pos;           /* 0x00 */
    Vec3 nor;           /* 0x0C */
    unsigned int col;   /* 0x18: a r g b, from the top byte */
    FLTexCoordF st;     /* 0x1C */
} CLAY_VERTEX;

#define CLAY_VERTEX_NO_ST (sizeof(CLAY_VERTEX) - sizeof(FLTexCoordF))

/* a skinned clay's vertex: up to four skeletons and their weights, a byte each from the top */
typedef struct {
    CLAY_VERTEX vtx;        /* 0x00 */
    unsigned int skeleton;  /* 0x24 */
    unsigned int weight;    /* 0x28 */
} CLAY_SKIN_VERTEX;

static unsigned char *GetWeightAMOModelMesh(unsigned char *lpMeshHead, int index, int nbweight);
static int GetPrimVertexIndexAMOModelMesh(unsigned char *lpMeshHead, int nbindex, int nbprim, int nbvtx);
static int GetPrimCullTypeAMOModelMesh(unsigned char *lpMeshHead, int nbindex, int nbprim);
static int GetPrimVertexNumAMOModelMesh(unsigned char *lpMeshHead, int nbindex, int nbprim);
static int GetMaterialIndexAMOModelMesh(unsigned char *lpMeshHead, int nbindex, int nbprim);
static unsigned char *GetSubDataAMO(void *lpDir, unsigned int desc, int index);

/* 0 when lpDir holds a chunk of desc, -1 when not */
static inline int CheckSubDataAMO(void *lpDir, unsigned int desc)
{
    unsigned char *lpPtr;
    unsigned int i;
    unsigned int nbData;

    lpPtr = lpDir;
    nbData = ((AMO_CHUNK *)lpDir)->num;
    lpPtr += sizeof(AMO_CHUNK);
    for (i = 0; i < nbData; i++) {
        if (((AMO_CHUNK *)lpPtr)->desc == desc) {
            return 0;
        }
        lpPtr += ((AMO_CHUNK *)lpPtr)->size;
    }
    return -1;
}

/* the index'th chunk of lpAmo's directory of desc */
static inline void *GetDirEntryAMO(void *lpAmo, unsigned int desc, int index)
{
    unsigned char *lpDir;

    lpDir = lpAmo;
    if (CheckSubDataAMO(lpDir, desc)) {
        return 0;
    }
    lpDir = GetSubDataAMO(lpDir, desc, 0);
    if (lpDir == 0) {
        return 0;
    }
    if (((AMO_CHUNK *)lpDir)->num < index) {
        return 0;
    }
    lpDir = GetSubDataAMO(lpDir, AMO_ANY, index);
    if (lpDir == 0) {
        return 0;
    }
    return lpDir;
}

/* the same chunk's data */
static inline unsigned char *GetDirDataAMO(void *lpAmo, unsigned int desc, int index)
{
    unsigned char *lpEntry = GetDirEntryAMO(lpAmo, desc, index);

    if (lpEntry == 0) {
        return 0;
    }
    return lpEntry + sizeof(AMO_CHUNK);
}

/* the items in lpDir's chunk of desc: -1 when it has none */
static inline int GetSubDataNumAMO(void *lpDir, unsigned int desc)
{
    unsigned char *lpPtr = GetSubDataAMO(lpDir, desc, 0);

    if (lpPtr == 0) {
        return -1;
    }
    return ((AMO_CHUNK *)lpPtr)->num;
}

int plAMOGetModelAttribute(AMO_ATTRIBUTE *dst, void *lpAmo, int index)
{
    unsigned char *lpModelhead;
    unsigned char *lpAttrhead;
    unsigned char *lpAttrdata;

    lpModelhead = GetDirEntryAMO(lpAmo, AMO_MODEL_DIR, index);
    if (((AMO_CHUNK *)lpModelhead)->desc != AMO_MODEL) {
        return -1;
    }
    lpAttrhead = GetSubDataAMO(lpModelhead, AMO_ATTRIBUTE_DATA, 0);
    if (lpAttrhead == 0) {
        return -1;
    }
    lpAttrdata = lpAttrhead + sizeof(AMO_CHUNK);
    dst->version = ((AMO_ATTRIBUTE *)lpAttrdata)->version;
    if ((dst->version & 0xFFFF0000) != 0x10000) {
        return -2;
    }
    dst->version = ((AMO_ATTRIBUTE *)lpAttrdata)->version;
    dst->material = ((AMO_ATTRIBUTE *)lpAttrdata)->material;
    dst->specular = ((AMO_ATTRIBUTE *)lpAttrdata)->specular;
    dst->cull = ((AMO_ATTRIBUTE *)lpAttrdata)->cull;
    dst->scissor = ((AMO_ATTRIBUTE *)lpAttrdata)->scissor;
    dst->light = ((AMO_ATTRIBUTE *)lpAttrdata)->light;
    dst->wrap = ((AMO_ATTRIBUTE *)lpAttrdata)->wrap;
    dst->uvscroll = ((AMO_ATTRIBUTE *)lpAttrdata)->uvscroll;
    dst->fog = ((AMO_ATTRIBUTE *)lpAttrdata)->fog;
    dst->fadecol = ((AMO_ATTRIBUTE *)lpAttrdata)->fadecol;
    dst->special_shader = ((AMO_ATTRIBUTE *)lpAttrdata)->special_shader;
    dst->alpha_src = ((AMO_ATTRIBUTE *)lpAttrdata)->alpha_src;
    dst->alpha_dst = ((AMO_ATTRIBUTE *)lpAttrdata)->alpha_dst;
    dst->alpha_op = ((AMO_ATTRIBUTE *)lpAttrdata)->alpha_op;
    dst->z_op = ((AMO_ATTRIBUTE *)lpAttrdata)->z_op;
    dst->z_write = ((AMO_ATTRIBUTE *)lpAttrdata)->z_write;
    dst->tex_filt = ((AMO_ATTRIBUTE *)lpAttrdata)->tex_filt;
    dst->tex_addr = ((AMO_ATTRIBUTE *)lpAttrdata)->tex_addr;
    return 0;
}

int plAMOGetModelNum(void *lpAmo)
{
    unsigned char *lpSurfaceDir;

    if (CheckSubDataAMO(lpAmo, AMO_MODEL_DIR)) {
        return 0;
    }
    lpSurfaceDir = GetSubDataAMO(lpAmo, AMO_MODEL_DIR, 0);
    if (lpSurfaceDir == 0) {
        return 0;
    }
    return ((AMO_CHUNK *)lpSurfaceDir)->num;
}

int plAMOGetMaterialNum(void *lpAmo)
{
    unsigned char *lpMaterialDir;

    if (CheckSubDataAMO(lpAmo, AMO_MATERIAL_DIR)) {
        return 0;
    }
    lpMaterialDir = GetSubDataAMO(lpAmo, AMO_MATERIAL_DIR, 0);
    if (lpMaterialDir == 0) {
        return 0;
    }
    return ((AMO_CHUNK *)lpMaterialDir)->num;
}

int plAMOSetMaterialData(void *lpAmo, int index, FLMaterial *mat_ptr)
{
    AMO_MATERIAL *lpMat = (AMO_MATERIAL *)GetDirDataAMO(lpAmo, AMO_MATERIAL_DIR, index);

    plMemset(mat_ptr, 0, sizeof(FLMaterial));
    if (lpMat->texture_num) {
        mat_ptr->tex = ((AMO_TEXTURE *)GetDirDataAMO(lpAmo, AMO_TEXTURE_DIR, ((AMO_TEXTURE *)(lpMat + 1))->tex_reference))->tex_reference;
    } else {
        mat_ptr->tex = 0;
    }
    mat_ptr->diffuse.r = lpMat->diffuse[0];
    mat_ptr->diffuse.g = lpMat->diffuse[1];
    mat_ptr->diffuse.b = lpMat->diffuse[2];
    mat_ptr->diffuse.a = lpMat->diffuse[3];
    mat_ptr->ambient.r = lpMat->ambient[0];
    mat_ptr->ambient.g = lpMat->ambient[1];
    mat_ptr->ambient.b = lpMat->ambient[2];
    mat_ptr->ambient.a = lpMat->ambient[3];
    mat_ptr->specular.r = lpMat->specular[0];
    mat_ptr->specular.g = lpMat->specular[1];
    mat_ptr->specular.b = lpMat->specular[2];
    mat_ptr->specular.a = lpMat->specular[3];
    mat_ptr->emissive.r = 0.0f;
    mat_ptr->emissive.g = 0.0f;
    mat_ptr->emissive.b = 0.0f;
    mat_ptr->emissive.a = 0.0f;
    mat_ptr->power = lpMat->specular_decay;
    return 1;
}

#pragma auto_inline on
int plAMOGetMaterialListNum(void *lpAmo, int index)
{
    unsigned char *lpModelDir;
    unsigned char *lpMatlistHead;

    lpModelDir = GetDirEntryAMO(lpAmo, AMO_MODEL_DIR, index);
    if (lpModelDir == 0) {
        return 0;
    }
    lpMatlistHead = GetSubDataAMO(lpModelDir, AMO_MATERIAL_LIST, 0);
    if (lpMatlistHead == 0) {
        return 0;
    }
    return ((AMO_CHUNK *)lpMatlistHead)->num;
}
#pragma auto_inline reset

int plAMOGetMaterialList(void *lpAmo, int index, unsigned int *material_list_buff)
{
    unsigned char *lpModelDir;
    unsigned char *lpMatlistHead;
    unsigned int i;
    unsigned int nbMatlist;
    unsigned int *data_ptr;

    lpModelDir = GetDirEntryAMO(lpAmo, AMO_MODEL_DIR, index);
    if (lpModelDir == 0) {
        return 0;
    }
    lpMatlistHead = GetSubDataAMO(lpModelDir, AMO_MATERIAL_LIST, 0);
    if (lpMatlistHead == 0) {
        return 0;
    }
    nbMatlist = ((AMO_CHUNK *)lpMatlistHead)->num;
    data_ptr = (unsigned int *)(lpMatlistHead + sizeof(AMO_CHUNK));
    for (i = 0; i < nbMatlist; i++) {
        material_list_buff[i] = *data_ptr++;
    }
    return 1;
}

#ifdef HOST_PORT
/* A host's: a directory's first chunk of a kind, as GetSubDataAMO finds it, kept while a model is converted (the
   converters look up the same few for each vertex and primitive), and forgotten after: in its kind's place, over
   another directory's */
#define AMO_KEPT 16
#define AMO_KEPT_AT(desc) (((desc) >> 16 ^ (desc)) % AMO_KEPT)
static struct {
    void *dir;
    unsigned int desc;
    unsigned char *at;
} amo_kept[AMO_KEPT];
static int amo_keeping;

/* A host's: walks to a directory's index'th chunk resumed from where the last ended (mkModel and mkMaterial ask
   for each model and material in turn), while the game says its files stay as they are (plAMOKeep) */
#define AMO_WALKS 4
static struct {
    void *dir;
    int index;
    unsigned char *at;
} amo_walks[AMO_WALKS];
static int amo_walks_on, amo_walk_next;

void plAMOKeep(int on)
{
    int k;

    amo_walks_on = on;
    for (k = 0; k < AMO_WALKS; k++) {
        amo_walks[k].dir = 0;
    }
}

/* lpDir's index'th chunk */
static unsigned char *GetEntryAMO(unsigned char *lpDir, int index)
{
    unsigned char *lpPtr;
    int i;
    int k;

    lpPtr = lpDir + sizeof(AMO_CHUNK);
    i = 0;
    for (k = 0; amo_walks_on && k < AMO_WALKS; k++) {
        if (amo_walks[k].dir == lpDir) {
            if (amo_walks[k].index <= index) {
                lpPtr = amo_walks[k].at;
                i = amo_walks[k].index;
            }
            break;
        }
    }
    for (; i < index; i++) {
        lpPtr += ((AMO_CHUNK *)lpPtr)->size;
    }
    if (amo_walks_on) {
        if (k == AMO_WALKS) {
            k = amo_walk_next;
            amo_walk_next = (amo_walk_next + 1) % AMO_WALKS;
        }
        amo_walks[k].dir = lpDir;
        amo_walks[k].index = index;
        amo_walks[k].at = lpPtr;
    }
    return lpPtr;
}
#endif

/* lpDir's index'th chunk of desc, or with AMO_ANY its index'th chunk: 0 when there's none */
static unsigned char *GetSubDataAMO(void *lpDir, unsigned int desc, int index)
{
    unsigned char *lpPtr;
    int i;
    int nbData;

#ifdef HOST_PORT
    if (amo_keeping && index == 0 && desc != AMO_ANY) {
        i = AMO_KEPT_AT(desc);
        if (amo_kept[i].dir == lpDir && amo_kept[i].desc == desc) {
            return amo_kept[i].at;
        }
        amo_keeping = 0;
        lpPtr = GetSubDataAMO(lpDir, desc, 0);
        amo_keeping = 1;
        amo_kept[i].dir = lpDir;
        amo_kept[i].desc = desc;
        amo_kept[i].at = lpPtr;
        return lpPtr;
    }
#endif
    lpPtr = lpDir;
    if (desc != AMO_ANY) {
        nbData = ((AMO_CHUNK *)lpPtr)->num;
        lpPtr += sizeof(AMO_CHUNK);
        for (i = 0; i < nbData; i++) {
            if (((AMO_CHUNK *)lpPtr)->desc == desc) {
                if (index == 0) {
                    return lpPtr;
                }
                index--;
            }
            lpPtr += ((AMO_CHUNK *)lpPtr)->size;
        }
    } else if (index < ((AMO_CHUNK *)lpPtr)->num) {
#ifdef HOST_PORT
        return GetEntryAMO(lpPtr, index);
#else
        lpPtr += sizeof(AMO_CHUNK);
        for (i = 0; i < index; i++) {
            lpPtr += ((AMO_CHUNK *)lpPtr)->size;
        }
        return lpPtr;
#endif
    }
    return 0;
}

/* the material of mesh nbindex's primitive nbprim */
static int GetMaterialIndexAMOModelMesh(unsigned char *lpMeshHead, int nbindex, int nbprim)
{
    unsigned char *lpAttrHead;
    unsigned char *lpFilePtr;
    int prim_no;
    int i;

    prim_no = 0;
    if (GetSubDataNumAMO(lpMeshHead, AMO_MESH_ATTR) < nbindex) {
        return -1;
    }
    lpAttrHead = GetSubDataAMO(lpMeshHead, AMO_MESH_ATTR, 0);
    if (lpAttrHead == 0) {
        return -1;
    }
    lpFilePtr = lpAttrHead + sizeof(AMO_CHUNK);
    for (i = 0; i < nbindex; i++) {
        prim_no += ((AMO_CHUNK *)lpFilePtr)->num;
        lpFilePtr += ((AMO_CHUNK *)lpFilePtr)->size;
    }
    prim_no += nbprim;
    lpAttrHead = GetSubDataAMO(lpMeshHead, AMO_MATERIAL_INDEX, 0);
    if (lpAttrHead == 0) {
        return -1;
    }
    return ((int *)(lpAttrHead + sizeof(AMO_CHUNK)))[prim_no];
}

/* A mesh's primitives: each a word of its vertex count (with AMO_PRIM_CULL), then its vertices' indexes. */
#define AMO_PRIM_CULL 0x80000000
#define AMO_PRIM_VTX_NUM(p) (*(unsigned int *)(p) & ~AMO_PRIM_CULL)

#ifdef HOST_PORT
/* A host's: the converters ask for each primitive in turn, and walking to each from its mesh's first is quadratic (the
   frame that converts a round's models took 138 ms on the MiSTer). The walk resumes from the last primitive asked for
   when it's of the same mesh and not past it; plAMOCreateClayFromImage forgets it before each model. */
static struct {
    unsigned char *first;
    int nbprim;
    unsigned char *prim;
} prim_walk;

/* primitive nbprim of the mesh whose first is lpFirst */
static unsigned char *GetPrimAMO(unsigned char *lpFirst, int nbprim)
{
    unsigned char *lpPrim;
    int i;

    lpPrim = lpFirst;
    i = 0;
    if (prim_walk.first == lpFirst && prim_walk.nbprim <= nbprim) {
        lpPrim = prim_walk.prim;
        i = prim_walk.nbprim;
    }
    for (; i < nbprim; i++) {
        lpPrim += sizeof(int) + AMO_PRIM_VTX_NUM(lpPrim) * sizeof(int);
    }
    prim_walk.first = lpFirst;
    prim_walk.nbprim = nbprim;
    prim_walk.prim = lpPrim;
    return lpPrim;
}

/* what was kept for a model's conversion, its data maybe gone since */
static void ForgetAMO(void)
{
    int i;

    for (i = 0; i < AMO_KEPT; i++) {
        amo_kept[i].dir = 0;
    }
    amo_keeping = 0;
    prim_walk.first = 0;
}
#endif

/* the vertices of mesh nbindex's primitive nbprim */
static int GetPrimVertexNumAMOModelMesh(unsigned char *lpMeshHead, int nbindex, int nbprim)
{
    unsigned char *lpAttrHead;
    unsigned char *lpFilePtr;
    int i;
    int vtx_num;

    if (GetSubDataNumAMO(lpMeshHead, AMO_MESH_ATTR) < nbindex) {
        return -1;
    }
    lpAttrHead = GetSubDataAMO(lpMeshHead, AMO_MESH_ATTR, 0);
    if (lpAttrHead == 0) {
        return -1;
    }
    lpFilePtr = lpAttrHead + sizeof(AMO_CHUNK);
    for (i = 0; i < nbindex; i++) {
        lpFilePtr += ((AMO_CHUNK *)lpFilePtr)->size;
    }
    lpAttrHead = lpFilePtr + sizeof(AMO_CHUNK);
#ifdef HOST_PORT
    vtx_num = AMO_PRIM_VTX_NUM(GetPrimAMO(lpAttrHead, nbprim));
#else
    for (i = 0; i <= nbprim; i++) {
        vtx_num = AMO_PRIM_VTX_NUM(lpAttrHead);
        lpAttrHead += sizeof(int) + vtx_num * sizeof(int);
    }
#endif
    return vtx_num;
}

/* whether mesh nbindex's primitive nbprim is culled */
static int GetPrimCullTypeAMOModelMesh(unsigned char *lpMeshHead, int nbindex, int nbprim)
{
    unsigned char *lpAttrHead;
    unsigned char *lpFilePtr;
    int i;
    int cul_status;

    if (GetSubDataNumAMO(lpMeshHead, AMO_MESH_ATTR) < nbindex) {
        return -1;
    }
    lpAttrHead = GetSubDataAMO(lpMeshHead, AMO_MESH_ATTR, 0);
    if (lpAttrHead == 0) {
        return -1;
    }
    lpFilePtr = lpAttrHead + sizeof(AMO_CHUNK);
    for (i = 0; i < nbindex; i++) {
        lpFilePtr += ((AMO_CHUNK *)lpFilePtr)->size;
    }
    lpAttrHead = lpFilePtr + sizeof(AMO_CHUNK);
#ifdef HOST_PORT
    cul_status = *(unsigned int *)GetPrimAMO(lpAttrHead, nbprim) & AMO_PRIM_CULL;
#else
    for (i = 0; i <= nbprim; i++) {
        cul_status = *(unsigned int *)lpAttrHead & AMO_PRIM_CULL;
        lpAttrHead += sizeof(int) + AMO_PRIM_VTX_NUM(lpAttrHead) * sizeof(int);
    }
#endif
    return cul_status != 0;
}

/* vertex nbvtx's index in mesh nbindex's primitive nbprim */
static int GetPrimVertexIndexAMOModelMesh(unsigned char *lpMeshHead, int nbindex, int nbprim, int nbvtx)
{
    unsigned char *lpAttrHead;
    unsigned char *lpFilePtr;
    int i;
#ifndef HOST_PORT
    int vtx_num;
#endif

    if (GetSubDataNumAMO(lpMeshHead, AMO_MESH_ATTR) < nbindex) {
        return -1;
    }
    lpAttrHead = GetSubDataAMO(lpMeshHead, AMO_MESH_ATTR, 0);
    if (lpAttrHead == 0) {
        return -1;
    }
    lpFilePtr = lpAttrHead + sizeof(AMO_CHUNK);
    for (i = 0; i < nbindex; i++) {
        lpFilePtr += ((AMO_CHUNK *)lpFilePtr)->size;
    }
    lpAttrHead = lpFilePtr + sizeof(AMO_CHUNK);
#ifdef HOST_PORT
    lpAttrHead = GetPrimAMO(lpAttrHead, nbprim);
#else
    for (i = 0; i < nbprim; i++) {
        vtx_num = AMO_PRIM_VTX_NUM(lpAttrHead);
        lpAttrHead += sizeof(int) + vtx_num * sizeof(int);
    }
#endif
    if (nbvtx >= (int)AMO_PRIM_VTX_NUM(lpAttrHead)) {
        return -1;
    }
    return ((int *)(lpAttrHead + sizeof(int)))[nbvtx];
}

/* vertex index's weight nbweight: each vertex has a count, then its weights */
static unsigned char *GetWeightAMOModelMesh(unsigned char *lpMeshHead, int index, int nbweight)
{
    unsigned char *lpAttrHead;
    unsigned char *lpFilePtr;
    int i;
    int weight_num;

    lpAttrHead = GetSubDataAMO(lpMeshHead, AMO_WEIGHT, 0);
    if (lpAttrHead == 0) {
        return 0;
    }
    lpFilePtr = lpAttrHead;
    lpFilePtr += sizeof(AMO_CHUNK);
    for (i = 0; i < index; i++) {
        weight_num = *(int *)lpFilePtr;
        lpFilePtr += sizeof(int);
        lpFilePtr += weight_num * sizeof(AMO_VTX_WEIGHT);
    }
    if (nbweight >= *(int *)lpFilePtr) {
        return 0;
    }
    lpFilePtr += sizeof(int);
    lpFilePtr += nbweight * sizeof(AMO_VTX_WEIGHT);
    return lpFilePtr;
}

static int ConvertModelMeshAMO_NormalModel(FLClay *lpClay, unsigned char *lpMeshHead);
static int ConvertModelMeshAMO_WeightModel(FLClay *lpClay, unsigned char *lpMeshHead);

/* makes lpClay from lpAmo's model index, skinned when its mesh has weights: 0 when it can't */
int plAMOCreateClayFromImage(FLClay *lpClay, void *lpAmo, int index)
{
    unsigned char *lpModelDataHead;
    unsigned char *lpModelHead;

#ifdef HOST_PORT
    ForgetAMO();
#endif
    lpModelDataHead = GetSubDataAMO(lpAmo, AMO_MODEL_DIR, 0);
    if (lpModelDataHead == 0) {
        return 0;
    }
    if (((AMO_CHUNK *)lpModelDataHead)->num <= index) {
        return 0;
    }
    if ((lpModelHead = GetDirEntryAMO(lpAmo, AMO_MODEL_DIR, index)) == 0) {
        return 0;
    }
    switch (((AMO_CHUNK *)lpModelHead)->desc) {
    case 3: /* the kinds of model no clay is made from */
    case 6:
    case 7:
    case 8:
        return 0;
    case AMO_MODEL:
        lpClay->total_material = plAMOGetMaterialListNum(lpAmo, index);
#ifdef HOST_PORT
        {
            int ret;

            amo_keeping = 1;
            ret = CheckSubDataAMO(lpModelHead, AMO_WEIGHT) ? ConvertModelMeshAMO_NormalModel(lpClay, lpModelHead)
                                                           : ConvertModelMeshAMO_WeightModel(lpClay, lpModelHead);
            ForgetAMO();
            return ret;
        }
#else
        return CheckSubDataAMO(lpModelHead, AMO_WEIGHT) ? ConvertModelMeshAMO_NormalModel(lpClay, lpModelHead)
                                                        : ConvertModelMeshAMO_WeightModel(lpClay, lpModelHead);
#endif
    }
    return 0;
}

/* the primitives of mesh nbindex */
static inline int GetPrimNumAMO(unsigned char *lpMeshHead, int nbindex)
{
    unsigned char *lpAttrHead;
    int i;

    lpAttrHead = GetSubDataAMO(lpMeshHead, AMO_MESH_ATTR, 0);
    if (lpAttrHead == 0) {
        return -1;
    }
    if (((AMO_CHUNK *)lpAttrHead)->num <= nbindex) {
        return -1;
    }
    lpAttrHead += sizeof(AMO_CHUNK);
    for (i = 0; i < nbindex; i++) {
        lpAttrHead += ((AMO_CHUNK *)lpAttrHead)->size;
    }
    return ((AMO_CHUNK *)lpAttrHead)->num;
}

/* the primitives of all the meshes */
static inline int GetPrimTotalAMO(unsigned char *lpMeshHead)
{
    int total;
    unsigned int nbindex;
    int i;

    total = 0;
    nbindex = GetSubDataNumAMO(lpMeshHead, AMO_MESH_ATTR);
    if (nbindex == -1) {
        return -1;
    }
    for (i = 0; i < nbindex; i++) {
        total += GetPrimNumAMO(lpMeshHead, i);
    }
    return total;
}

/* 1 when the primitives' materials differ, else 0 */
static inline int CheckMaterialsAMO(unsigned char *lpMeshHead)
{
    int i;
    int j;
    int nbindex;
    int nbprim;
    int mat_idx;

    mat_idx = GetMaterialIndexAMOModelMesh(lpMeshHead, 0, 0);
    nbindex = GetSubDataNumAMO(lpMeshHead, AMO_MESH_ATTR);
    for (i = 0; i < nbindex; i++) {
        nbprim = GetPrimNumAMO(lpMeshHead, i);
        for (j = 0; j < nbprim; j++) {
            if (mat_idx != GetMaterialIndexAMOModelMesh(lpMeshHead, i, j)) {
                return 1;
            }
        }
    }
    return 0;
}

/* vertex index's position or normal (desc AMO_VERTEX or AMO_NORMAL) */
static inline Vec3 *GetVectorAMO(unsigned char *lpMeshHead, unsigned int desc, unsigned int index)
{
    unsigned char *lpPtr = GetSubDataAMO(lpMeshHead, desc, 0);

    if (lpPtr == 0) {
        return 0;
    }
    return (Vec3 *)(lpPtr + sizeof(AMO_CHUNK)) + index;
}

/* vertex index's texture coordinate */
static inline FLTexCoordF *GetStAMO(unsigned char *lpMeshHead, unsigned int index)
{
    unsigned char *lpPtr = GetSubDataAMO(lpMeshHead, AMO_ST, 0);

    if (lpPtr == 0) {
        return 0;
    }
    return (FLTexCoordF *)(lpPtr + sizeof(AMO_CHUNK)) + index;
}

/* vertex index's colour */
static inline FLColor *GetColorAMO(unsigned char *lpMeshHead, unsigned int index)
{
    unsigned char *lpPtr = GetSubDataAMO(lpMeshHead, AMO_COLOR, 0);

    if (lpPtr == 0) {
        return 0;
    }
    return (FLColor *)(lpPtr + sizeof(AMO_CHUNK)) + index;
}

#ifdef HOST_PORT
/* A host's: the normal converter's loops read straight from the mesh's chunks in turn. Through the accessors, each
   primitive's and vertex's lookups cost a round's first frame (556 clays) about 30 ms on the MiSTer. The same clay. */

/* the vertices of all the meshes' primitives */
static int CountVerticesAMO(unsigned char *lpMeshHead, int nbindex)
{
    unsigned char *lpMesh;
    unsigned char *lpPrim;
    int nbvtx;
    int i;
    int j;

    nbvtx = 0;
    if (nbindex <= 0) {
        return 0;
    }
    lpMesh = GetSubDataAMO(lpMeshHead, AMO_MESH_ATTR, 0) + sizeof(AMO_CHUNK);
    for (i = 0; i < nbindex; i++) {
        lpPrim = lpMesh + sizeof(AMO_CHUNK);
        for (j = 0; j < (int)((AMO_CHUNK *)lpMesh)->num; j++) {
            nbvtx += AMO_PRIM_VTX_NUM(lpPrim);
            lpPrim += sizeof(int) + AMO_PRIM_VTX_NUM(lpPrim) * sizeof(int);
        }
        lpMesh += ((AMO_CHUNK *)lpMesh)->size;
    }
    return nbvtx;
}

/* each primitive: its vertex count with its cull, its material, its vertices' indexes */
static void PutPrimsAMO(FLClay *lpClay, unsigned char *lpMeshHead, int nbindex)
{
    unsigned short *lpOut;
    unsigned char *lpMesh;
    unsigned char *lpPrim;
    unsigned char *lpMat;
    int nbvtx;
    int prim_no;
    int i;
    int j;
    int k;

    if (nbindex <= 0) {
        return;
    }
    lpOut = lpClay->ptr;
    lpMesh = GetSubDataAMO(lpMeshHead, AMO_MESH_ATTR, 0) + sizeof(AMO_CHUNK);
    lpMat = GetSubDataAMO(lpMeshHead, AMO_MATERIAL_INDEX, 0);
    prim_no = 0;
    for (i = 0; i < nbindex; i++) {
        lpPrim = lpMesh + sizeof(AMO_CHUNK);
        for (j = 0; j < (int)((AMO_CHUNK *)lpMesh)->num; j++) {
            nbvtx = AMO_PRIM_VTX_NUM(lpPrim);
            *lpOut++ = nbvtx | (*(unsigned int *)lpPrim & AMO_PRIM_CULL ? CLAY_PRIM_CULL : CLAY_PRIM_NO_CULL);
            if (lpClay->desc & CLAY_MATERIALS) {
                *lpOut++ = lpMat == 0 ? -1 : ((int *)(lpMat + sizeof(AMO_CHUNK)))[prim_no];
            }
            if (lpClay->desc & CLAY_INDEXED) {
                for (k = 0; k < nbvtx; k++) {
                    *lpOut++ = ((int *)(lpPrim + sizeof(int)))[k];
                }
            }
            lpPrim += sizeof(int) + nbvtx * sizeof(int);
            prim_no++;
        }
        lpMesh += ((AMO_CHUNK *)lpMesh)->size;
    }
}

/* CheckMaterialsAMO's answer from the material index list itself */
static int MaterialsDifferAMO(unsigned char *lpMeshHead, int nbindex)
{
    unsigned char *lpMat;
    int total;
    int i;

    lpMat = GetSubDataAMO(lpMeshHead, AMO_MATERIAL_INDEX, 0);
    if (nbindex <= 0 || lpMat == 0) {
        return 0;
    }
    total = GetPrimTotalAMO(lpMeshHead);
    for (i = 1; i < total; i++) {
        if (((int *)(lpMat + sizeof(AMO_CHUNK)))[i] != ((int *)(lpMat + sizeof(AMO_CHUNK)))[0]) {
            return 1;
        }
    }
    return 0;
}

/* the vertices: position, normal, st when use_st, colour */
static void PutVerticesAMO(FLClay *lpClay, unsigned char *lpMeshHead, int use_st)
{
    unsigned char *lpPtr;
    Vec3 *lpvec;
    Vec3 *lpnor;
    FLTexCoordF *lpst;
    FLColor *lpvcol;
    int i;

    lpPtr = lpClay->ver.ptr;
    lpvec = GetVectorAMO(lpMeshHead, AMO_VERTEX, 0);
    lpnor = GetVectorAMO(lpMeshHead, AMO_NORMAL, 0);
    lpst = use_st ? GetStAMO(lpMeshHead, 0) : 0;
    lpvcol = GetColorAMO(lpMeshHead, 0);
    for (i = 0; i < lpClay->ver.count; i++) {
        ((CLAY_VERTEX *)lpPtr)->pos.x = lpvec[i].x;
        ((CLAY_VERTEX *)lpPtr)->pos.y = lpvec[i].y;
        ((CLAY_VERTEX *)lpPtr)->pos.z = lpvec[i].z;
        ((CLAY_VERTEX *)lpPtr)->nor.x = lpnor[i].x;
        ((CLAY_VERTEX *)lpPtr)->nor.y = lpnor[i].y;
        ((CLAY_VERTEX *)lpPtr)->nor.z = lpnor[i].z;
        if (use_st) {
            ((CLAY_VERTEX *)lpPtr)->st.s = lpst[i].s;
            ((CLAY_VERTEX *)lpPtr)->st.t = lpst[i].t;
        }
        ((CLAY_VERTEX *)lpPtr)->col = (unsigned int)lpvcol[i].a << 24 | (unsigned int)lpvcol[i].r << 16 |
                                      (unsigned int)lpvcol[i].g << 8 | (unsigned int)lpvcol[i].b;
        lpPtr += use_st ? sizeof(CLAY_VERTEX) : CLAY_VERTEX_NO_ST;
    }
}
#endif

/* lpClay's primitives and vertices from a mesh without weights */
static int ConvertModelMeshAMO_NormalModel(FLClay *lpClay, unsigned char *lpMeshHead)
{
    int len;
#ifndef HOST_PORT
    int i;
    int j;
    int k;
#endif
    int nbindex;
#ifndef HOST_PORT
    int nbprim;
#endif
    int nbvtx;
#ifndef HOST_PORT
    int mat_idx;
    unsigned char *lpPtr;
    Vec3 *lpvec;
    Vec3 *lpnor;
    FLTexCoordF *lpst;
    FLColor *lpvcol;
#endif
    int use_st;

    use_st = 0;
    if (CheckSubDataAMO(lpMeshHead, AMO_ST) == 0) {
        use_st = 1;
    }
    lpClay->desc = CLAY_MESH | CLAY_INDEXED;
    nbindex = GetSubDataNumAMO(lpMeshHead, AMO_MESH_ATTR);
    lpClay->count = GetPrimTotalAMO(lpMeshHead);
#ifdef HOST_PORT
    if (MaterialsDifferAMO(lpMeshHead, nbindex)) {
#else
    if (CheckMaterialsAMO(lpMeshHead) == 1) {
#endif
        lpClay->desc |= CLAY_MATERIALS;
    }

    /* each primitive: its vertex count with its cull, its material, its vertices' indexes */
#ifdef HOST_PORT
    nbvtx = CountVerticesAMO(lpMeshHead, nbindex);
#else
    nbvtx = 0;
    for (i = 0; i < nbindex; i++) {
        nbprim = GetPrimNumAMO(lpMeshHead, i);
        for (j = 0; j < nbprim; j++) {
            nbvtx += GetPrimVertexNumAMOModelMesh(lpMeshHead, i, j);
        }
    }
#endif
    len = (lpClay->count + nbvtx) * sizeof(unsigned short);
    if (lpClay->desc & CLAY_MATERIALS) {
        len += lpClay->count * sizeof(unsigned short);
    }
    if ((lpClay->ptr = plmalloc(len)) == 0) {
        return 0;
    }
    lpClay->total_size = len;
#ifdef HOST_PORT
    PutPrimsAMO(lpClay, lpMeshHead, nbindex);
#else
    lpPtr = lpClay->ptr;
    for (i = 0; i < nbindex; i++) {
        nbprim = GetPrimNumAMO(lpMeshHead, i);
        for (j = 0; j < nbprim; j++) {
            nbvtx = GetPrimVertexNumAMOModelMesh(lpMeshHead, i, j);
            *(unsigned short *)lpPtr = nbvtx;
            if (GetPrimCullTypeAMOModelMesh(lpMeshHead, i, j)) {
                *(unsigned short *)lpPtr |= CLAY_PRIM_CULL;
            } else {
                *(unsigned short *)lpPtr |= CLAY_PRIM_NO_CULL;
            }
            lpPtr += sizeof(unsigned short);
            if (lpClay->desc & CLAY_MATERIALS) {
                mat_idx = GetMaterialIndexAMOModelMesh(lpMeshHead, i, j);
                *(unsigned short *)lpPtr = mat_idx;
                lpPtr += sizeof(unsigned short);
            }
            if (lpClay->desc & CLAY_INDEXED) {
                for (k = 0; k < nbvtx; k++) {
                    *(unsigned short *)lpPtr = GetPrimVertexIndexAMOModelMesh(lpMeshHead, i, j, k);
                    lpPtr += sizeof(unsigned short);
                }
            }
        }
    }
#endif

    lpClay->ver.desc = CLAY_VTX_POS | CLAY_VTX_NORMAL | CLAY_VTX_COLOR;
    if (use_st) {
        lpClay->ver.desc |= CLAY_VTX_ST;
    }
    lpClay->ver.count = GetSubDataNumAMO(lpMeshHead, AMO_VERTEX);
    len = lpClay->ver.count * sizeof(CLAY_VERTEX);
    if ((lpClay->ver.ptr = plmalloc(len)) == 0) {
        return 0;
    }
    lpClay->ver.total_size = len;
#ifdef HOST_PORT
    PutVerticesAMO(lpClay, lpMeshHead, use_st);
#else
    lpPtr = lpClay->ver.ptr;
    for (i = 0; i < lpClay->ver.count; i++) {
        if (use_st) {
            lpvec = GetVectorAMO(lpMeshHead, AMO_VERTEX, i);
            ((CLAY_VERTEX *)lpPtr)->pos.x = lpvec->x;
            ((CLAY_VERTEX *)lpPtr)->pos.y = lpvec->y;
            ((CLAY_VERTEX *)lpPtr)->pos.z = lpvec->z;
            lpnor = GetVectorAMO(lpMeshHead, AMO_NORMAL, i);
            ((CLAY_VERTEX *)lpPtr)->nor.x = lpnor->x;
            ((CLAY_VERTEX *)lpPtr)->nor.y = lpnor->y;
            ((CLAY_VERTEX *)lpPtr)->nor.z = lpnor->z;
            lpst = GetStAMO(lpMeshHead, i);
            ((CLAY_VERTEX *)lpPtr)->st.s = lpst->s;
            ((CLAY_VERTEX *)lpPtr)->st.t = lpst->t;
            lpvcol = GetColorAMO(lpMeshHead, i);
            ((CLAY_VERTEX *)lpPtr)->col = (unsigned int)lpvcol->a << 24 | (unsigned int)lpvcol->r << 16 |
                                          (unsigned int)lpvcol->g << 8 | (unsigned int)lpvcol->b;
            lpPtr += sizeof(CLAY_VERTEX);
        } else {
            lpvec = GetVectorAMO(lpMeshHead, AMO_VERTEX, i);
            ((CLAY_VERTEX *)lpPtr)->pos.x = lpvec->x;
            ((CLAY_VERTEX *)lpPtr)->pos.y = lpvec->y;
            ((CLAY_VERTEX *)lpPtr)->pos.z = lpvec->z;
            lpnor = GetVectorAMO(lpMeshHead, AMO_NORMAL, i);
            ((CLAY_VERTEX *)lpPtr)->nor.x = lpnor->x;
            ((CLAY_VERTEX *)lpPtr)->nor.y = lpnor->y;
            ((CLAY_VERTEX *)lpPtr)->nor.z = lpnor->z;
            lpvcol = GetColorAMO(lpMeshHead, i);
            ((CLAY_VERTEX *)lpPtr)->col = (unsigned int)lpvcol->a << 24 | (unsigned int)lpvcol->r << 16 |
                                          (unsigned int)lpvcol->g << 8 | (unsigned int)lpvcol->b;
            lpPtr += CLAY_VERTEX_NO_ST;
        }
    }
#endif
    return 1;
}

/* the desc of mesh nbindex's index list: AMO_INDEX_LIST_* */
static inline unsigned int GetPrimDescAMO(unsigned char *lpMeshHead, int nbindex)
{
    unsigned char *lpAttrHead;
    int i;

    lpAttrHead = GetSubDataAMO(lpMeshHead, AMO_MESH_ATTR, 0);
    if (lpAttrHead == 0) {
        return -1;
    }
    if (((AMO_CHUNK *)lpAttrHead)->num <= nbindex) {
        return -1;
    }
    lpAttrHead += sizeof(AMO_CHUNK);
    for (i = 0; i < nbindex; i++) {
        lpAttrHead += ((AMO_CHUNK *)lpAttrHead)->size;
    }
    return ((AMO_CHUNK *)lpAttrHead)->desc;
}

/* the weights of vertex index */
static inline int GetWeightNumAMO(unsigned char *lpMeshHead, int index)
{
    unsigned char *lpAttrHead;
    unsigned char *lpFilePtr;
    int i;
    int weight_num;

    lpAttrHead = GetSubDataAMO(lpMeshHead, AMO_WEIGHT, 0);
    if (lpAttrHead == 0) {
        return -1;
    }
    lpFilePtr = lpAttrHead + sizeof(AMO_CHUNK);
    for (i = 0; i < index; i++) {
        weight_num = *(int *)lpFilePtr;
        lpFilePtr += sizeof(int);
        lpFilePtr += weight_num * sizeof(AMO_VTX_WEIGHT);
    }
    return *(int *)lpFilePtr;
}

/* lpClay's primitives and vertices from a mesh with weights: each vertex takes its skeletons and weights too */
static int ConvertModelMeshAMO_WeightModel(FLClay *lpClay, unsigned char *lpMeshHead)
{
    int len;
    int i;
    int j;
    int k;
    int nbindex;
    int nbprim;
    int nbvtx;
    int mat_idx;
    int nbweight;
    unsigned char *lpPtr;
    Vec3 *lpvec;
    Vec3 *lpnor;
    FLTexCoordF *lpst;
    FLColor *lpvcol;
    AMO_VTX_WEIGHT *lpweight;
    int weight_info[4];
    int skeleton_info[4];
    unsigned int index_list_desc;
    unsigned int weight_idx;

    CheckSubDataAMO(lpMeshHead, AMO_ST); /* the vertices have st whether or not */
    lpClay->desc = CLAY_SKINNED | CLAY_MESH | CLAY_INDEXED;
    nbindex = GetSubDataNumAMO(lpMeshHead, AMO_MESH_ATTR);
    lpClay->count = GetPrimTotalAMO(lpMeshHead);
    if (CheckMaterialsAMO(lpMeshHead) == 1) {
        lpClay->desc |= CLAY_MATERIALS;
    }

    /* each primitive: its vertex count with its cull, its material, its index list's kind, its vertices' indexes */
    nbvtx = 0;
    for (i = 0; i < nbindex; i++) {
        nbprim = GetPrimNumAMO(lpMeshHead, i);
        for (j = 0; j < nbprim; j++) {
            nbvtx += GetPrimVertexNumAMOModelMesh(lpMeshHead, i, j);
        }
    }
    len = (lpClay->count + nbvtx) * sizeof(unsigned short);
    if (lpClay->desc & CLAY_MATERIALS) {
        len += lpClay->count * sizeof(unsigned short);
    }
    if (lpClay->desc & CLAY_SKINNED) {
        len += lpClay->count * sizeof(unsigned short);
    }
    if ((lpClay->ptr = plmalloc(len)) == 0) {
        return 0;
    }
    lpClay->total_size = len;
    lpPtr = lpClay->ptr;
    for (i = 0; i < nbindex; i++) {
        nbprim = GetPrimNumAMO(lpMeshHead, i);
        index_list_desc = GetPrimDescAMO(lpMeshHead, i);
        for (j = 0; j < nbprim; j++) {
            nbvtx = GetPrimVertexNumAMOModelMesh(lpMeshHead, i, j);
            *(unsigned short *)lpPtr = nbvtx;
            if (GetPrimCullTypeAMOModelMesh(lpMeshHead, i, j)) {
                *(unsigned short *)lpPtr |= CLAY_PRIM_CULL;
            } else {
                *(unsigned short *)lpPtr |= CLAY_PRIM_NO_CULL;
            }
            lpPtr += sizeof(unsigned short);
            if (lpClay->desc & CLAY_MATERIALS) {
                mat_idx = GetMaterialIndexAMOModelMesh(lpMeshHead, i, j);
                *(unsigned short *)lpPtr = mat_idx;
                lpPtr += sizeof(unsigned short);
            }
            if (lpClay->desc & CLAY_SKINNED) {
                switch (index_list_desc) {
                case AMO_INDEX_LIST_A:
                    *(unsigned short *)lpPtr = 0;
                    break;
                case AMO_INDEX_LIST_B:
                    *(unsigned short *)lpPtr = 1;
                    break;
                }
                lpPtr += sizeof(unsigned short);
            }
            if (lpClay->desc & CLAY_INDEXED) {
                for (k = 0; k < nbvtx; k++) {
                    *(unsigned short *)lpPtr = GetPrimVertexIndexAMOModelMesh(lpMeshHead, i, j, k);
                    lpPtr += sizeof(unsigned short);
                }
            }
        }
    }

    lpClay->ver.desc = CLAY_VTX_POS | CLAY_VTX_NORMAL | CLAY_VTX_ST | CLAY_VTX_COLOR;
    lpClay->ver.desc |= CLAY_VTX_WEIGHT;
    lpClay->ver.count = GetSubDataNumAMO(lpMeshHead, AMO_VERTEX);
    len = lpClay->ver.count * sizeof(CLAY_SKIN_VERTEX);
    if ((lpClay->ver.ptr = plmalloc(len)) == 0) {
        return 0;
    }
    lpClay->ver.total_size = len;
    lpPtr = lpClay->ver.ptr;
    for (i = 0; i < lpClay->ver.count; i++) {
        lpvec = GetVectorAMO(lpMeshHead, AMO_VERTEX, i);
        ((CLAY_SKIN_VERTEX *)lpPtr)->vtx.pos.x = lpvec->x;
        ((CLAY_SKIN_VERTEX *)lpPtr)->vtx.pos.y = lpvec->y;
        ((CLAY_SKIN_VERTEX *)lpPtr)->vtx.pos.z = lpvec->z;
        lpnor = GetVectorAMO(lpMeshHead, AMO_NORMAL, i);
        ((CLAY_SKIN_VERTEX *)lpPtr)->vtx.nor.x = lpnor->x;
        ((CLAY_SKIN_VERTEX *)lpPtr)->vtx.nor.y = lpnor->y;
        ((CLAY_SKIN_VERTEX *)lpPtr)->vtx.nor.z = lpnor->z;
        lpst = GetStAMO(lpMeshHead, i);
        ((CLAY_SKIN_VERTEX *)lpPtr)->vtx.st.s = lpst->s;
        ((CLAY_SKIN_VERTEX *)lpPtr)->vtx.st.t = lpst->t;
        lpvcol = GetColorAMO(lpMeshHead, i);
        ((CLAY_SKIN_VERTEX *)lpPtr)->vtx.col = (unsigned int)lpvcol->a << 24 | (unsigned int)lpvcol->r << 16 |
                                               (unsigned int)lpvcol->g << 8 | (unsigned int)lpvcol->b;
        ((CLAY_SKIN_VERTEX *)lpPtr)->skeleton = 0;
        ((CLAY_SKIN_VERTEX *)lpPtr)->weight = 0;

        /* up to four weights, as bytes summing to 255, the nonzero ones first */
        nbweight = GetWeightNumAMO(lpMeshHead, i);
        weight_info[0] = 0;
        weight_info[1] = 0;
        weight_info[2] = 0;
        weight_info[3] = 0;
        skeleton_info[0] = 0;
        skeleton_info[1] = 0;
        skeleton_info[2] = 0;
        skeleton_info[3] = 0;
        weight_idx = 0;
        for (j = 0; j < nbweight; j++) {
            lpweight = (AMO_VTX_WEIGHT *)GetWeightAMOModelMesh(lpMeshHead, i, j);
            weight_info[j] = (int)(255.0f * lpweight->weight / 100.0f) & 0xFF;
            if (0 < weight_info[j]) {
                weight_idx = j;
            }
            skeleton_info[j] = (unsigned char)lpweight->skeleton_id;
        }
        weight_info[weight_idx] += 255 - weight_info[0] - weight_info[1] - weight_info[2] - weight_info[3];
        for (j = 0; j < nbweight - 1; j++) {
            if (weight_info[j] == 0) {
                weight_info[j] = weight_info[j + 1];
                skeleton_info[j] = skeleton_info[j + 1];
                weight_info[j + 1] = 0;
            }
        }
        ((CLAY_SKIN_VERTEX *)lpPtr)->weight =
            weight_info[0] << 24 | weight_info[1] << 16 | weight_info[2] << 8 | weight_info[3];
        ((CLAY_SKIN_VERTEX *)lpPtr)->skeleton =
            skeleton_info[0] << 24 | skeleton_info[1] << 16 | skeleton_info[2] << 8 | skeleton_info[3];
        lpPtr += sizeof(CLAY_SKIN_VERTEX);
    }
    return 1;
}
