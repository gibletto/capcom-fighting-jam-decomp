/* The lights of the scenes and of the stage. */
#ifndef LIGHT_H
#define LIGHT_H

#include "flps2d3d.h"

extern FLLight acr_light; /* the scene's light */

void light_set(); /* takes nothing, though start_demo passes 0 */
void light_set_stage(void);
void light_init(void);

#endif
