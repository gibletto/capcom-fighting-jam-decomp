/* gs_setup.c  The drawing registers read: a primitive's setup from the state it draws with, and the rectangle the
   display's registers show. No GS memory: the native renderer's programs have it without the rest of port/gs. */
#include <string.h>

#include "gs.h"
#include "gs_gpu.h"

void gs_draw_setup(GSSetup *s, const GSDrawState *st)
{
    const GSContext *c = st->ctx;
    uint64_t t;
    int i;

    memset(s, 0, sizeof *s);
    s->prim = st->prim;
    s->iip = (st->prim >> 3) & 1;
    s->tme = (st->prim >> 4) & 1;
    s->fge = (st->prim >> 5) & 1;
    s->abe = (st->prim >> 6) & 1;
    s->fst = (st->prim >> 8) & 1;
    s->fbp = GS_BITS(c->frame, 0, 9) * 32;
    s->fbw = GS_BITS(c->frame, 16, 6);
    s->fpsm = GS_BITS(c->frame, 24, 6);
    s->fbmsk = (uint32_t)(c->frame >> 32);
    s->zbp = GS_BITS(c->zbuf, 0, 9) * 32;
    s->zpsm = GS_BITS(c->zbuf, 24, 4) | 0x30;
    s->zmsk = GS_BITS(c->zbuf, 32, 1);
    s->zmax = s->zpsm == GS_PSMZ32 ? 0xFFFFFFFF : s->zpsm == GS_PSMZ24 ? 0xFFFFFF : 0xFFFF;
    s->scax0 = (int)GS_BITS(c->scissor, 0, 11);
    s->scax1 = (int)GS_BITS(c->scissor, 16, 11);
    s->scay0 = (int)GS_BITS(c->scissor, 32, 11);
    s->scay1 = (int)GS_BITS(c->scissor, 48, 11);
    s->ofx = (int)GS_BITS(c->xyoffset, 0, 16);
    s->ofy = (int)GS_BITS(c->xyoffset, 32, 16);
    t = c->test;
    s->ate = (int)GS_BITS(t, 0, 1);
    s->atst = (int)GS_BITS(t, 1, 3);
    s->aref = (int)GS_BITS(t, 4, 8);
    s->afail = (int)GS_BITS(t, 12, 2);
    s->date = (int)GS_BITS(t, 14, 1);
    s->datm = (int)GS_BITS(t, 15, 1);
    s->zte = (int)GS_BITS(t, 16, 1);
    s->ztst = (int)GS_BITS(t, 17, 2);
    s->ba = (int)GS_BITS(c->alpha, 0, 2);
    s->bb = (int)GS_BITS(c->alpha, 2, 2);
    s->bc = (int)GS_BITS(c->alpha, 4, 2);
    s->bd = (int)GS_BITS(c->alpha, 6, 2);
    s->bfix = (int)GS_BITS(c->alpha, 32, 8);
    s->pabe = (int)GS_BITS(st->pabe, 0, 1);
    s->colclamp = (int)GS_BITS(st->colclamp, 0, 1);
    s->fba = (int)GS_BITS(c->fba, 0, 1);
    s->dthe = (int)GS_BITS(st->dthe, 0, 1);
    for (i = 0; i < 16; i++) {
        int d = (int)GS_BITS(st->dimx, i * 4, 3);

        s->dimx[i >> 2][i & 3] = d >= 4 ? d - 8 : d;
    }
    s->fog_r = (uint8_t)st->fogcol;
    s->fog_g = (uint8_t)(st->fogcol >> 8);
    s->fog_b = (uint8_t)(st->fogcol >> 16);
    t = c->tex0;
    s->tbp = GS_BITS(t, 0, 14);
    s->tbw = GS_BITS(t, 14, 6);
    s->tpsm = GS_BITS(t, 20, 6);
    s->tw = GS_BITS(t, 26, 4);
    s->th = GS_BITS(t, 30, 4);
    if (s->tw > 10) {
        s->tw = 10;
    }
    if (s->th > 10) {
        s->th = 10;
    }
    s->tcc = GS_BITS(t, 34, 1);
    s->tfx = GS_BITS(t, 35, 2);
    s->cpsm = GS_BITS(t, 51, 4);
    s->csa = GS_BITS(t, 56, 5);
    s->wms = (int)GS_BITS(c->clamp, 0, 2);
    s->wmt = (int)GS_BITS(c->clamp, 2, 2);
    s->minu = (int)GS_BITS(c->clamp, 4, 10);
    s->maxu = (int)GS_BITS(c->clamp, 14, 10);
    s->minv = (int)GS_BITS(c->clamp, 24, 10);
    s->maxv = (int)GS_BITS(c->clamp, 34, 10);
    s->lcm = (int)GS_BITS(c->tex1, 0, 1);
    s->mmag = (int)GS_BITS(c->tex1, 5, 1);
    s->mmin = (int)GS_BITS(c->tex1, 6, 3);
    s->l = (int)GS_BITS(c->tex1, 19, 2);
    s->k = (int)GS_BITS(c->tex1, 32, 12);
    if (s->k & 0x800) {
        s->k -= 0x1000;
    }
    if (s->lcm) {
        s->lin_fixed = (float)s->k / 16.0f <= 0.0f ? s->mmag : s->mmin == 1 || s->mmin == 4 || s->mmin == 5;
    } else if (s->mmag == (s->mmin == 1 || s->mmin == 4 || s->mmin == 5)) {
        s->lin_fixed = s->mmag;
    } else {
        s->lin_fixed = -1;
    }
    s->ta0 = (int)GS_BITS(st->texa, 0, 8);
    s->aem = (int)GS_BITS(st->texa, 15, 1);
    s->ta1 = (int)GS_BITS(st->texa, 32, 8);
}

int gs_crtc_area(const GSCrtc *crtc, GSArea *a)
{
    int one = GS_BITS(crtc->pmode, 0, 1) && !GS_BITS(crtc->pmode, 1, 1); /* (circuit 1 alone) */
    uint64_t dispfb = one ? crtc->dispfb1 : crtc->dispfb2, display = one ? crtc->display1 : crtc->display2;
    int magh = (int)GS_BITS(display, 23, 4);

    a->bp = GS_BITS(dispfb, 0, 9) * 32;
    a->bw = GS_BITS(dispfb, 9, 6);
    a->psm = GS_BITS(dispfb, 15, 5);
    a->x = (int)GS_BITS(dispfb, 32, 11);
    a->y = (int)GS_BITS(dispfb, 43, 11);
    a->w = ((int)GS_BITS(display, 32, 12) + 1) / (magh + 1);
    a->h = (int)GS_BITS(display, 44, 11) + 1;
    return a->bw != 0;
}
