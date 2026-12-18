/* The foundation library's per-frame middleware calls: ADX, the sound engine and Sofdec at the flip and the vsync. */
#include "acrmw.h"
#include "cri_adxm.h"
#include "cse.h"
#include "eeregs.h"
#include "fladx.h"
#include "foundaps2.h"
#include "mwsfd.h"

/* the vsync's work */
void flmwVSyncCallback(void)
{
    flAdxControll(0);
}

/* Runs the middleware's servers and asks for the buffers to swap at the next vsync, waiting for it when the frame is due. */
void flmwFlip(void)
{
    ADXM_ExecMain();
    cseExecServer();
    if (flPs2State.Irq_count <= flPs2State.FrameCount) {
        flPs2State.Oddeven = (*GS_CSR >> 13) & 1;
        if (flPS2FlipCancelFlag > 0) {
            flPS2FlipCancelFlag--;
        } else {
            flPs2State.Db_change_enable = 1;
        }
        do {
            mwPlySwitchToIdle();
        } while (flPs2State.Db_change_enable);
    } else {
        if (flPS2FlipCancelFlag > 0) {
            flPS2FlipCancelFlag--;
        } else {
            flPs2State.Db_change_enable = 1;
        }
        mwPlySwitchToIdle();
    }
}
