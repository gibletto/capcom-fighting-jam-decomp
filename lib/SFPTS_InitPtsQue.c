/* CRI SFD's time stamp queues: as the system decoder writes a stream into its buffer, it notes where each time
   stamp falls, and the decoder reading the buffer finds the one for the data it reads. */
#include "cri_sfd.h"
#include "stddef.h"
#include "string.h"

static void sfpts_SetupPtsQue(SFPTS_QUE *que, Sint8 *buf, Sint32 bsize);
static Sint32 sfpts_WritePtsQueSub(SFPTS_QUE *que, SFPTS_ENT *ent);
static void sfpts_ReadPtsQueSub(SFPTS_QUE *que, Sint8 *adr, SFPTS_ENT *ent, Sint8 *top, Sint32 bsize);
static Sint32 sfpts_SearchPtsQue(SFPTS_QUE *que, Sint8 *adr, Sint8 *top, Sint32 bsize);

void SFPTS_InitPtsQue(SFPTS_QUE *que)
{
    que->ent = NULL;
    que->num = 0;
    que->cnt = 0;
    que->widx = 0;
    que->ridx = 0;
}

/* gives the video stream's buffer a queue, in the memory given */
Sint32 SFD_SetVideoPts(SFD sfd, Sint8 *buf, Sint32 bsize)
{
    if (buf == NULL || bsize <= 0) {
        return 0;
    }
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_SETVIDEOPTS);
    }
    sfpts_SetupPtsQue(&sfd->buf[SFBUF_VSTM].u.ring.ptsque, buf, bsize);
    return 0;
}

static void sfpts_SetupPtsQue(SFPTS_QUE *que, Sint8 *buf, Sint32 bsize)
{
    SFPTS_ENT *ent;
    Sint32 size;

    ent = (SFPTS_ENT *)(((Uint32)buf + 3) / 4 * 4);
    size = bsize - 4;
    memset(ent, 0, size);
    que->ent = ent;
    que->num = size / (Sint32)sizeof(SFPTS_ENT);
    que->cnt = 0;
    que->widx = 0;
    que->ridx = 0;
}

Sint32 SFPTS_WritePtsQue(SFD sfd, Sint32 bufno, SFPTS_ENT *ent)
{
    SFPTS_QUE *que;

    if (ent->pts < 0) {
        return 0;
    }
    que = &sfd->buf[bufno].u.ring.ptsque;
    if (que->ent == NULL) {
        return 0;
    }
    if (sfpts_WritePtsQueSub(que, ent) == -1) {
        return SFLIB_SetErr(sfd, SFD_ERR_PTSQUE_FULL);
    }
    return 0;
}

static Sint32 sfpts_WritePtsQueSub(SFPTS_QUE *que, SFPTS_ENT *ent)
{
    Sint32 widx;

    if (que->cnt == que->num) {
        return -1;
    }
    widx = que->widx;
    que->ent[widx] = *ent;
    que->widx = (widx + 1 < que->num) ? widx + 1 : widx - que->num + 1;
    que->cnt++;
    return 0;
}

/* the time stamp for the data at adr, which may lie past the ring's end */
Sint32 SFPTS_ReadPtsQue(SFD sfd, Sint32 bufno, Sint8 *adr, SFPTS_ENT *ent)
{
    SFBUF_OBJ *bufs;
    SFPTS_QUE *que;
    SFBUF_RING *ring;
    Sint8 *top;
    Sint32 bsize;

    bufs = sfd->buf;
    que = &bufs[bufno].u.ring.ptsque;
    ring = &bufs[bufno].u.ring;
    ent->pts = -1;
    top = ring->sup.buf;
    bsize = ring->sup.bsize;
    if (que->ent == NULL) {
        return 0;
    }
    sfpts_ReadPtsQueSub(que, (adr < top + bsize) ? adr : adr - bsize, ent, top, bsize);
    return 0;
}

/* takes the entry for adr, dropping the ones before it */
static void sfpts_ReadPtsQueSub(SFPTS_QUE *que, Sint8 *adr, SFPTS_ENT *ent, Sint8 *top, Sint32 bsize)
{
    Sint32 n;
    Sint32 ridx;

    if (que->cnt == 0) {
        return;
    }
    n = sfpts_SearchPtsQue(que, adr, top, bsize);
    if (n == -1) {
        return;
    }
    ridx = que->ridx + n;
    if (ridx >= que->num) {
        ridx -= que->num;
    }
    que->cnt -= n;
    que->ridx = ridx;
    *ent = que->ent[ridx];
}

/* how far into the queue the entry holding adr is, or -1; an entry may wrap past the ring's end */
static Sint32 sfpts_SearchPtsQue(SFPTS_QUE *que, Sint8 *adr, Sint8 *top, Sint32 bsize)
{
    SFPTS_ENT *ent;
    Sint8 *end;
    Sint8 *eend;
    Sint32 ridx;
    Sint32 num;
    Sint32 i;

    end = top + bsize;
    num = que->num;
    ridx = que->ridx;
    for (i = 0; i < que->cnt; i++) {
        ent = &que->ent[ridx];
        eend = ent->adr + ent->len;
        if (eend <= end) {
            if (adr >= ent->adr && adr < eend) {
                return i;
            }
        } else {
            if ((adr >= ent->adr && adr < end) || (adr >= top && adr < eend - bsize)) {
                return i;
            }
        }
        ridx = (ridx + 1 < num) ? ridx + 1 : ridx - num + 1;
    }
    return -1;
}
