/* state_trace.h  Which bytes the game carries from one frame to the next (state_trace.c, CFJ_STATE_TRACE builds) */
#ifndef STATE_TRACE_H
#define STATE_TRACE_H

/* a frame's run over (host_test_frame): its bytes' changes noted; the host's own work until state_trace_run */
void state_trace_frame(void);
/* the game about to run its next frame (host_test_pads) */
void state_trace_run(void);

#endif
