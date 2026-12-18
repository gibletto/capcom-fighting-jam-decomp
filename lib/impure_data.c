/* newlib's impure.c: the C library's state for the program's one thread, and the pointer it is reached through. */
#include "stddef.h"
#include "reent.h"

static struct _reent impure_data = _REENT_INIT(impure_data);
struct _reent *_impure_ptr = &impure_data;
