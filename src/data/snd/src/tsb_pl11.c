/* A character's sound requests: the dbsT header, then the 128 requests emlTSB plays. */
/* the arcade places it on 8 */
char tsb_pl11[4112] __attribute__((aligned(8))) = {
#include "snd/tsb_pl11.inc"
};
