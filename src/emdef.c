/* The computer opponent's per-character routines, by pl_type; em00's stand in for characters without their own. */
#include "emdef.h"
#include "pl00.h"
#include "pl02.h"
#include "pl03.h"
#include "pl04.h"
#include "pl0a.h"
#include "pl0b.h"
#include "pl10.h"
#include "pl11.h"
#include "pl12.h"
#include "pl13.h"
#include "pl14.h"
#include "pl15.h"
#include "pl16.h"
#include "pl18.h"
#include "pl19.h"
#include "pl1a.h"
#include "pl1b.h"
#include "pl1c.h"
#include "pl1d.h"
#include "pl1f.h"
#include "pl22.h"
#include "pl2c.h"
#include "pl2d.h"

int (*em_sp_ck_jmp[PL_MAX])(PLW *) = {
    em00_special_ck, em00_special_ck, em02_special_ck, em03_special_ck,
    em04_special_ck, em00_special_ck, em00_special_ck, em00_special_ck,
    em00_special_ck, em00_special_ck, em0a_special_ck, em0b_special_ck,
    em00_special_ck, em00_special_ck, em00_special_ck, em00_special_ck,
    em10_special_ck, em11_special_ck, em12_special_ck, em13_special_ck,
    em14_special_ck, em15_special_ck, em16_special_ck, em00_special_ck,
    em18_special_ck, em19_special_ck, em1a_special_ck, em1b_special_ck,
    em1c_special_ck, em1d_special_ck, em00_special_ck, em1f_special_ck,
    em00_special_ck, em00_special_ck, em22_special_ck, em00_special_ck,
    em00_special_ck, em00_special_ck, em00_special_ck, em00_special_ck,
    em00_special_ck, em00_special_ck, em00_special_ck, em00_special_ck,
    em2c_special_ck, em2d_special_ck, em00_special_ck, em00_special_ck,
};

void (*em_mv8_jmp[PL_MAX])(PLW *) = {
    em00_special, em00_special, em02_special, em03_special,
    em04_special, em00_special, em00_special, em00_special,
    em00_special, em00_special, em0a_special, em0b_special,
    em00_special, em00_special, em00_special, em00_special,
    em10_special, em11_special, em12_special, em13_special,
    em14_special, em15_special, em16_special, em00_special,
    em18_special, em19_special, em1a_special, em1b_special,
    em1c_special, em1d_special, em00_special, em1f_special,
    em00_special, em00_special, em22_special, em00_special,
    em00_special, em00_special, em00_special, em00_special,
    em00_special, em00_special, em00_special, em00_special,
    em2c_special, em2d_special, em00_special, em00_special,
};
