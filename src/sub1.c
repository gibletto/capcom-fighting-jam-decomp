/* Releasing every model and texture, and compacting memory. */
#include "sub1.h"
#include "model.h"
#include "sysdemo.h"
#include "loader.h"
#include "flps2etc.h"
#include "flps2vram.h"

void all_reset(void)
{
    all_model_free();

    release_tex_all();

    model_work_init();

    flCompactVRAM();
    flCompact();

    wip_mdlw_ptr[0] = 0;
}
