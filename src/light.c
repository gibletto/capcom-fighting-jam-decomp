/* The scene's one light: its colours and direction, set into the library's three light slots. */
#include "flps2d3d.h"
#include "flps2render.h"
#include "light.h"
#include "work.h"

static Vec3 default_light_dir[1] = { { 0.0f, 1.0f, 1.0f } };
static float default_light_dfs[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
static float default_light_amb[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
static Vec3 default_light_pos[1];
static float default_light_spc[4] = { 1.0f, 1.0f, 1.0f, 1.0f };

void light_init(void)
{
    acr_light.desc = 0;
    acr_light.diffuse = *(FLColor *)default_light_dfs;
    acr_light.specular = *(FLColor *)default_light_spc;
    acr_light.ambient = *(FLColor *)default_light_amb;
    acr_light.direction = default_light_dir[0];
    acr_light.position = default_light_pos[0];
    flSetRenderState(FLRENDER_LIGHT0, (unsigned int)&acr_light);
    flSetRenderState(FLRENDER_LIGHT1, (unsigned int)&acr_light);
    flSetRenderState(FLRENDER_LIGHT2, (unsigned int)&acr_light);
    flSetRenderState(FLRENDER_LIGHTING, 0);
    flSetRenderState(FLRENDER_SPECULAR, 0);
}

void light_set_stage(void)
{
    light_set(0);
}

/* Sets the light from the defaults, which hold their colours as alpha, red, green, blue, shining along the default
   direction from the opposite point. */
void light_set(void)
{
    acr_light.diffuse.a = default_light_dfs[0];
    acr_light.diffuse.r = default_light_dfs[1];
    acr_light.diffuse.g = default_light_dfs[2];
    acr_light.diffuse.b = default_light_dfs[3];
    acr_light.ambient.a = default_light_amb[0];
    acr_light.ambient.r = default_light_amb[1];
    acr_light.ambient.g = default_light_amb[2];
    acr_light.ambient.b = default_light_amb[3];
    acr_light.position = default_light_dir[0];
    acr_light.direction.x = -default_light_dir[0].x;
    acr_light.direction.y = -default_light_dir[0].y;
    acr_light.direction.z = -default_light_dir[0].z;
    flSetRenderState(FLRENDER_LIGHT0, (unsigned int)&acr_light);
    flSetRenderState(FLRENDER_LIGHT1, (unsigned int)&acr_light);
    flSetRenderState(FLRENDER_LIGHT2, (unsigned int)&acr_light);
}
