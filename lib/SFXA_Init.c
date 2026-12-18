/* CRI SFX's luminance alpha: handles that keep the parameters of the table that turns a pixel's luminance into its
   alpha */
#include "cri_sfx.h"
#include "string.h"
#include "stddef.h"

static void sfxalp_InitLibWork(void);
static SFXA sfxalp_SearchFreeHn(void);
static void sfxalp_InitHn(SFXA sfxa);

SFXA_WORK sfxa_work = {0};

void SFXA_Init(void)
{
    sfxalp_InitLibWork();
}

static void sfxalp_InitLibWork(void)
{
    memset(&sfxa_work, 0, sizeof(SFXA_WORK));
    sfxa_work.nhn = SFXA_HN_NUM;
}

void SFXA_Finish(void)
{
}

SFXA SFXA_Create(void)
{
    SFXA sfxa;

    sfxa = sfxalp_SearchFreeHn();
    if (sfxa == NULL) {
        return NULL;
    }
    sfxalp_InitHn(sfxa);
    sfxa_work.ncre++;
    sfxa->used = 1;
    return sfxa;
}

static SFXA sfxalp_SearchFreeHn(void)
{
    Sint32 nhn;
    SFXA sfxa;
    Sint32 i;
    SFXA hn;

    nhn = sfxa_work.nhn;
    hn = sfxa_work.hn;
    for (i = 0; i < nhn; i++) {
        sfxa = &hn[i];
        if (sfxa->used == 0) {
            return sfxa;
        }
    }
    return NULL;
}

static void sfxalp_InitHn(SFXA sfxa)
{
    SFXA_LUMIPRM *prm;

    prm = &sfxa->prm;
    prm->lumi3 = 0;
    prm->lumi1 = 31;
    prm->lumi2 = 100;
    sfxa->upd = 1;
}

void SFXA_Destroy(SFXA sfxa)
{
    if (sfxa == NULL) {
        return;
    }
    sfxa->used = 0;
    sfxa_work.ncre--;
}

void SFXA_MakeAlpLumiTbl(SFXA sfxa, Sint32 unused, void *tbl)
{
    SFXA_LUMIPRM *prm;

    prm = &sfxa->prm;
    CFT_MakeArgb8888AlpLumiTbl(prm->lumi3, prm->lumi1, prm->lumi2, tbl);
    sfxa->upd = 0;
}

void SFXA_MakeAlp3Tbl(SFXA sfxa, Sint32 unused, void *tbl)
{
    CFT_MakeArgb8888Alp3Tbl(tbl);
}

Sint32 SFXA_IsNeedUpdateLumiTbl(SFXA sfxa)
{
    return sfxa->upd;
}

void SFXA_SetLumiPrm(SFXA sfxa, Sint32 lumi1, Sint32 lumi2, Sint32 lumi3)
{
    SFXA_LUMIPRM *prm;

    prm = &sfxa->prm;
    prm->lumi3 = lumi3;
    prm->lumi1 = lumi1;
    prm->lumi2 = lumi2;
    sfxa->upd = 1;
}

void SFXA_GetLumiPrm(SFXA sfxa, Sint32 *lumi1, Sint32 *lumi2, Sint32 *lumi3)
{
    SFXA_LUMIPRM *prm;

    prm = &sfxa->prm;
    *lumi3 = prm->lumi3;
    *lumi1 = prm->lumi1;
    *lumi2 = prm->lumi2;
}
