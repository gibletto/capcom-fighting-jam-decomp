/* The AcrSDK's readers of AMO model files. */
#ifndef PLAMO_H
#define PLAMO_H

#include "flps2d3d.h"

/* how a model of an AMO file is drawn: an index into a table of render state values for each */
typedef struct {
    int version;        /* 0x00 */
    int material;       /* 0x04 */
    int specular;       /* 0x08 */
    int cull;           /* 0x0C */
    int scissor;        /* 0x10 */
    int light;          /* 0x14 */
    int wrap;           /* 0x18 */
    int uvscroll;       /* 0x1C */
    int fog;            /* 0x20 */
    int fadecol;        /* 0x24 */
    int special_shader; /* 0x28 */
    int alpha_src;      /* 0x2C */
    int alpha_dst;      /* 0x30 */
    int alpha_op;       /* 0x34 */
    int z_op;           /* 0x38 */
    int z_write;        /* 0x3C */
    int tex_filt;       /* 0x40 */
    int tex_addr;       /* 0x44 */
} AMO_ATTRIBUTE;

int plAMOCreateClayFromImage(FLClay *lpClay, void *lpAmo, int index);
#ifdef HOST_PORT
/* a host's: on, the AMO files the calls read stay as they are until it's off, so walks through their directories
   resume where the last ended (src/model.c's loops over models and materials) */
void plAMOKeep(int on);
#endif
int plAMOGetMaterialList(void *lpAmo, int index, unsigned int *material_list_buff);
int plAMOGetMaterialListNum(void *lpAmo, int index);
int plAMOGetMaterialNum(void *lpAmo);
int plAMOGetModelAttribute(AMO_ATTRIBUTE *dst, void *lpAmo, int index);
int plAMOGetModelNum(void *lpAmo);
int plAMOSetMaterialData(void *lpAmo, int index, FLMaterial *mat_ptr);

#endif
