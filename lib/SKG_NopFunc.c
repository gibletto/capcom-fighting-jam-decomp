/* CRI ADXB: one stream's decoder. It reads a header (ADX's here, the other formats' in their own modules), then
   expands the data entered into 16-bit samples, a block at a time, where its get_wr callback says. */
#include "cri_adxt.h"
#include "stddef.h"
#include "stdio.h"
#include "string.h"

#define ADXB_MAX_OBJ 16
#define ADXB_MIN(a, b) ((a) < (b) ? (a) : (b))

#define ADX_ENCTYPE_AHX 5 /* the encoding types from here on are AHX's */
#define AHX_BLKSMPL 96    /* an AHX frame's samples */
#define AHX_BLKLEN 192    /* and its bytes, a channel */
#define ADX_BLKSMPL 32    /* an ADX block's samples */

/* SKG's version string. SKG's routines come with cri_skg.h, after its table of primes. */
Char8 *skg_build = "\nSKG/PS2EE Ver.0.64 Build:Sep 18 2003 09:59:56\n";

/* the 1024 primes from 16411 */
const Sint16 skg_prim_tbl[] = {
    16411, 16417, 16421, 16427, 16433, 16447, 16451, 16453, 16477, 16481, 16487, 16493, 16519, 16529, 16547, 16553,
    16561, 16567, 16573, 16603, 16607, 16619, 16631, 16633, 16649, 16651, 16657, 16661, 16673, 16691, 16693, 16699,
    16703, 16729, 16741, 16747, 16759, 16763, 16787, 16811, 16823, 16829, 16831, 16843, 16871, 16879, 16883, 16889,
    16901, 16903, 16921, 16927, 16931, 16937, 16943, 16963, 16979, 16981, 16987, 16993, 17011, 17021, 17027, 17029,
    17033, 17041, 17047, 17053, 17077, 17093, 17099, 17107, 17117, 17123, 17137, 17159, 17167, 17183, 17189, 17191,
    17203, 17207, 17209, 17231, 17239, 17257, 17291, 17293, 17299, 17317, 17321, 17327, 17333, 17341, 17351, 17359,
    17377, 17383, 17387, 17389, 17393, 17401, 17417, 17419, 17431, 17443, 17449, 17467, 17471, 17477, 17483, 17489,
    17491, 17497, 17509, 17519, 17539, 17551, 17569, 17573, 17579, 17581, 17597, 17599, 17609, 17623, 17627, 17657,
    17659, 17669, 17681, 17683, 17707, 17713, 17729, 17737, 17747, 17749, 17761, 17783, 17789, 17791, 17807, 17827,
    17837, 17839, 17851, 17863, 17881, 17891, 17903, 17909, 17911, 17921, 17923, 17929, 17939, 17957, 17959, 17971,
    17977, 17981, 17987, 17989, 18013, 18041, 18043, 18047, 18049, 18059, 18061, 18077, 18089, 18097, 18119, 18121,
    18127, 18131, 18133, 18143, 18149, 18169, 18181, 18191, 18199, 18211, 18217, 18223, 18229, 18233, 18251, 18253,
    18257, 18269, 18287, 18289, 18301, 18307, 18311, 18313, 18329, 18341, 18353, 18367, 18371, 18379, 18397, 18401,
    18413, 18427, 18433, 18439, 18443, 18451, 18457, 18461, 18481, 18493, 18503, 18517, 18521, 18523, 18539, 18541,
    18553, 18583, 18587, 18593, 18617, 18637, 18661, 18671, 18679, 18691, 18701, 18713, 18719, 18731, 18743, 18749,
    18757, 18773, 18787, 18793, 18797, 18803, 18839, 18859, 18869, 18899, 18911, 18913, 18917, 18919, 18947, 18959,
    18973, 18979, 19001, 19009, 19013, 19031, 19037, 19051, 19069, 19073, 19079, 19081, 19087, 19121, 19139, 19141,
    19157, 19163, 19181, 19183, 19207, 19211, 19213, 19219, 19231, 19237, 19249, 19259, 19267, 19273, 19289, 19301,
    19309, 19319, 19333, 19373, 19379, 19381, 19387, 19391, 19403, 19417, 19421, 19423, 19427, 19429, 19433, 19441,
    19447, 19457, 19463, 19469, 19471, 19477, 19483, 19489, 19501, 19507, 19531, 19541, 19543, 19553, 19559, 19571,
    19577, 19583, 19597, 19603, 19609, 19661, 19681, 19687, 19697, 19699, 19709, 19717, 19727, 19739, 19751, 19753,
    19759, 19763, 19777, 19793, 19801, 19813, 19819, 19841, 19843, 19853, 19861, 19867, 19889, 19891, 19913, 19919,
    19927, 19937, 19949, 19961, 19963, 19973, 19979, 19991, 19993, 19997, 20011, 20021, 20023, 20029, 20047, 20051,
    20063, 20071, 20089, 20101, 20107, 20113, 20117, 20123, 20129, 20143, 20147, 20149, 20161, 20173, 20177, 20183,
    20201, 20219, 20231, 20233, 20249, 20261, 20269, 20287, 20297, 20323, 20327, 20333, 20341, 20347, 20353, 20357,
    20359, 20369, 20389, 20393, 20399, 20407, 20411, 20431, 20441, 20443, 20477, 20479, 20483, 20507, 20509, 20521,
    20533, 20543, 20549, 20551, 20563, 20593, 20599, 20611, 20627, 20639, 20641, 20663, 20681, 20693, 20707, 20717,
    20719, 20731, 20743, 20747, 20749, 20753, 20759, 20771, 20773, 20789, 20807, 20809, 20849, 20857, 20873, 20879,
    20887, 20897, 20899, 20903, 20921, 20929, 20939, 20947, 20959, 20963, 20981, 20983, 21001, 21011, 21013, 21017,
    21019, 21023, 21031, 21059, 21061, 21067, 21089, 21101, 21107, 21121, 21139, 21143, 21149, 21157, 21163, 21169,
    21179, 21187, 21191, 21193, 21211, 21221, 21227, 21247, 21269, 21277, 21283, 21313, 21317, 21319, 21323, 21341,
    21347, 21377, 21379, 21383, 21391, 21397, 21401, 21407, 21419, 21433, 21467, 21481, 21487, 21491, 21493, 21499,
    21503, 21517, 21521, 21523, 21529, 21557, 21559, 21563, 21569, 21577, 21587, 21589, 21599, 21601, 21611, 21613,
    21617, 21647, 21649, 21661, 21673, 21683, 21701, 21713, 21727, 21737, 21739, 21751, 21757, 21767, 21773, 21787,
    21799, 21803, 21817, 21821, 21839, 21841, 21851, 21859, 21863, 21871, 21881, 21893, 21911, 21929, 21937, 21943,
    21961, 21977, 21991, 21997, 22003, 22013, 22027, 22031, 22037, 22039, 22051, 22063, 22067, 22073, 22079, 22091,
    22093, 22109, 22111, 22123, 22129, 22133, 22147, 22153, 22157, 22159, 22171, 22189, 22193, 22229, 22247, 22259,
    22271, 22273, 22277, 22279, 22283, 22291, 22303, 22307, 22343, 22349, 22367, 22369, 22381, 22391, 22397, 22409,
    22433, 22441, 22447, 22453, 22469, 22481, 22483, 22501, 22511, 22531, 22541, 22543, 22549, 22567, 22571, 22573,
    22613, 22619, 22621, 22637, 22639, 22643, 22651, 22669, 22679, 22691, 22697, 22699, 22709, 22717, 22721, 22727,
    22739, 22741, 22751, 22769, 22777, 22783, 22787, 22807, 22811, 22817, 22853, 22859, 22861, 22871, 22877, 22901,
    22907, 22921, 22937, 22943, 22961, 22963, 22973, 22993, 23003, 23011, 23017, 23021, 23027, 23029, 23039, 23041,
    23053, 23057, 23059, 23063, 23071, 23081, 23087, 23099, 23117, 23131, 23143, 23159, 23167, 23173, 23189, 23197,
    23201, 23203, 23209, 23227, 23251, 23269, 23279, 23291, 23293, 23297, 23311, 23321, 23327, 23333, 23339, 23357,
    23369, 23371, 23399, 23417, 23431, 23447, 23459, 23473, 23497, 23509, 23531, 23537, 23539, 23549, 23557, 23561,
    23563, 23567, 23581, 23593, 23599, 23603, 23609, 23623, 23627, 23629, 23633, 23663, 23669, 23671, 23677, 23687,
    23689, 23719, 23741, 23743, 23747, 23753, 23761, 23767, 23773, 23789, 23801, 23813, 23819, 23827, 23831, 23833,
    23857, 23869, 23873, 23879, 23887, 23893, 23899, 23909, 23911, 23917, 23929, 23957, 23971, 23977, 23981, 23993,
    24001, 24007, 24019, 24023, 24029, 24043, 24049, 24061, 24071, 24077, 24083, 24091, 24097, 24103, 24107, 24109,
    24113, 24121, 24133, 24137, 24151, 24169, 24179, 24181, 24197, 24203, 24223, 24229, 24239, 24247, 24251, 24281,
    24317, 24329, 24337, 24359, 24371, 24373, 24379, 24391, 24407, 24413, 24419, 24421, 24439, 24443, 24469, 24473,
    24481, 24499, 24509, 24517, 24527, 24533, 24547, 24551, 24571, 24593, 24611, 24623, 24631, 24659, 24671, 24677,
    24683, 24691, 24697, 24709, 24733, 24749, 24763, 24767, 24781, 24793, 24799, 24809, 24821, 24841, 24847, 24851,
    24859, 24877, 24889, 24907, 24917, 24919, 24923, 24943, 24953, 24967, 24971, 24977, 24979, 24989, 25013, 25031,
    25033, 25037, 25057, 25073, 25087, 25097, 25111, 25117, 25121, 25127, 25147, 25153, 25163, 25169, 25171, 25183,
    25189, 25219, 25229, 25237, 25243, 25247, 25253, 25261, 25301, 25303, 25307, 25309, 25321, 25339, 25343, 25349,
    25357, 25367, 25373, 25391, 25409, 25411, 25423, 25439, 25447, 25453, 25457, 25463, 25469, 25471, 25523, 25537,
    25541, 25561, 25577, 25579, 25583, 25589, 25601, 25603, 25609, 25621, 25633, 25639, 25643, 25657, 25667, 25673,
    25679, 25693, 25703, 25717, 25733, 25741, 25747, 25759, 25763, 25771, 25793, 25799, 25801, 25819, 25841, 25847,
    25849, 25867, 25873, 25889, 25903, 25913, 25919, 25931, 25933, 25939, 25943, 25951, 25969, 25981, 25997, 25999,
    26003, 26017, 26021, 26029, 26041, 26053, 26083, 26099, 26107, 26111, 26113, 26119, 26141, 26153, 26161, 26171,
    26177, 26183, 26189, 26203, 26209, 26227, 26237, 26249, 26251, 26261, 26263, 26267, 26293, 26297, 26309, 26317,
    26321, 26339, 26347, 26357, 26371, 26387, 26393, 26399, 26407, 26417, 26423, 26431, 26437, 26449, 26459, 26479,
    26489, 26497, 26501, 26513, 26539, 26557, 26561, 26573, 26591, 26597, 26627, 26633, 26641, 26647, 26669, 26681,
};

#include "cri_skg.h"

void (*ahxsetextfunc)(void *ahx, Sint16 *key) = NULL;
void (*pl2encodefunc)(ADXB adxb, Sint16 smpl, Sint16 *l, Sint16 *r) = NULL;
void (*pl2resetfunc)() = NULL;
Sint16 adxb_def_k0 = 0; /* the key ADXB_SetDefExtString makes, for data scrambled with no string of its own */
Sint16 adxb_def_km = 0;
Sint16 adxb_def_ka = 0;
ADXB_OBJ adxb_obj[ADXB_MAX_OBJ] = {0};

void ADXB_Init(void)
{
    ADXPD_Init();
    SKG_Init();
    memset(adxb_obj, 0, sizeof(adxb_obj));
}

void ADXB_Finish(void)
{
    ADXPD_Finish();
    SKG_Finish();
    memset(adxb_obj, 0, sizeof(adxb_obj));
}

/* the default callbacks: the samples go round pcmbuf, as many as the header says */
Sint16 *adxb_DefGetWr(void *obj, Sint32 *wpos, Sint32 *nroom, Sint32 *nreq)
{
    ADXB adxb;

    adxb = obj;
    *wpos = adxb->wpos;
    *nroom = adxb->pcmbsize - adxb->wpos;
    *nreq = adxb->nsmpl - adxb->ndecsmpl;
    return adxb->pcmbuf;
}

void adxb_DefAddWr(void *obj, Sint32 len, Sint32 nsmpl)
{
    ADXB adxb;

    adxb = obj;
    adxb->wpos += nsmpl;
    adxb->ndecsmpl += nsmpl;
}

ADXB ADXB_Create(Sint32 maxnch, Sint16 *pcmbuf, Sint32 pcmbsize, Sint32 pcmbdist)
{
    ADXB adxb;
    ADXPD xpd;
    Sint32 i;

    for (i = 0; i < ADXB_MAX_OBJ; i++) {
        if (adxb_obj[i].used == 0) {
            break;
        }
    }
    if (i == ADXB_MAX_OBJ) {
        return NULL;
    }
    adxb = &adxb_obj[i];
    memset(adxb, 0, sizeof(ADXB_OBJ));
    adxb->used = 1;
    xpd = ADXPD_Create();
    adxb->xpd = xpd;
    if (xpd == NULL) {
        ADXB_Destroy(adxb);
        return NULL;
    }
    adxb->maxnch = maxnch;
    adxb->pcmbuf = pcmbuf;
    adxb->pcmbsize = pcmbsize;
    adxb->pcmbdist = pcmbdist;
    adxb->get_wr = adxb_DefGetWr;
    adxb->get_wr_obj = adxb;
    adxb->add_wr = adxb_DefAddWr;
    adxb->add_wr_obj = adxb;
    adxb->ainflen = 0;
    adxb->defoutvol = 0;
    adxb->defpan[0] = ADXT_PAN_AUTO;
    adxb->defpan[1] = ADXT_PAN_AUTO;
    memset(adxb->dataid, 0, sizeof(adxb->dataid));
    return adxb;
}

void ADXB_Destroy(ADXB adxb)
{
    ADXPD xpd;

    if (adxb != NULL) {
        xpd = adxb->xpd;
        adxb->xpd = NULL;
        ADXPD_Destroy(xpd);
        memset(adxb, 0, sizeof(ADXB_OBJ));
        adxb->used = 0;
    }
}

/* An ADX header: its format, then the key, the predictor, the loop and AINF. AHX's is ADX's with another encoding
   type: it needs the AHX decoder attached, which gets the key with a zero before it. Gives the header's length. */
Sint32 ADXB_DecodeHeaderAdx(ADXB adxb, Uint8 *buf, Sint32 bsize)
{
    Sint16 dly1[ADXT_MAX_NCH];
    Sint16 dly2[ADXT_MAX_NCH];
    Sint16 ahxkey[4];
    Sint16 hdrlen;
    Uint8 ver;
    Uint8 flag;
    Sint16 k0;
    Sint16 km;
    Sint16 ka;

    adxb->hdrdec = 1;
    if (ADX_DecodeInfo(buf, bsize, &hdrlen, &adxb->enctype, &adxb->nbits, &adxb->blklen, &adxb->nch, &adxb->sfreq,
                       &adxb->nsmpl, &adxb->blksmpl) < 0) {
        return 0;
    }
    if (adxb->enctype >= ADX_ENCTYPE_AHX) {
        if (adxb->ahx == NULL) {
            ADXERR_CallErrFunc2("E1060101 ADXB_DecodeHeaderAdx: ", "can't play AHX data by this handle");
            return -1;
        }
        adxb->nbits = 8;
        adxb->blklen = adxb->nch * AHX_BLKLEN;
        adxb->blksmpl = AHX_BLKSMPL;
        adxb->format = ADXB_FMT_AHX;
        adxb->cof = 0;
        adxb->nloop = 0;
        adxb->lptype = 0;
        adxb->lpinsnsmpl = 0;
        adxb->lpspos = 0;
        adxb->lpsofst = 0;
        adxb->lpepos = 0;
        adxb->lpeofst = 0;
        adxb->ndecsmpl = 0;
        if (ADX_DecodeInfoExVer(buf, bsize, &ver, &flag) < 0) {
            return 0;
        }
        ahxkey[0] = 0;
        if (adxb_get_key(adxb, ver, flag, adxb->nsmpl, &ahxkey[1], &ahxkey[2], &ahxkey[3]) < 0) {
            return -1;
        }
        if (ahxsetextfunc != NULL) {
            ahxsetextfunc(adxb->ahx, ahxkey);
        }
    } else {
        if (ADX_DecodeInfoExVer(buf, bsize, &ver, &flag) < 0) {
            return 0;
        }
        if (adxb_get_key(adxb, ver, flag, adxb->nsmpl, &k0, &km, &ka) < 0) {
            return -1;
        }
        ADXPD_SetExtPrm(adxb->xpd, k0, km, ka);
        if (ADX_DecodeInfoExADPCM2(buf, bsize, &adxb->cof) < 0) {
            return 0;
        }
        if (ADX_DecodeInfoExIdly(buf, bsize, dly1, dly2) < 0) {
            return 0;
        }
        ADXPD_SetCoef(adxb->xpd, adxb->sfreq, adxb->cof);
        ADXPD_SetDly(adxb->xpd, dly1, dly2);
        ADX_DecodeInfoExLoop(buf, bsize, &adxb->lpinsnsmpl, &adxb->nloop, &adxb->lptype, &adxb->lpspos,
                             &adxb->lpsofst, &adxb->lpepos, &adxb->lpeofst);
        ADX_DecodeInfoAinf(buf, bsize, &adxb->ainflen, adxb->dataid, &adxb->defoutvol, adxb->defpan);
        adxb->format = ADXB_FMT_ADX;
    }
    adxb->ent.nch = adxb->nch;
    adxb->ent.blklen = adxb->blklen;
    adxb->ent.blksmpl = adxb->blksmpl;
    adxb->ent.pcmbuf = adxb->pcmbuf;
    adxb->ent.pcmbsize = adxb->pcmbsize;
    adxb->ent.pcmbdist = adxb->pcmbdist;
    adxb->wpos = 0;
    return hdrlen;
}

/* whichever format the header is; -1 when none */
Sint32 ADXB_DecodeHeader(ADXB adxb, Uint8 *buf, Sint32 bsize)
{
    if (ADX_GET_BE16(buf) == ADX_HEADER_ID) {
        return ADXB_DecodeHeaderAdx(adxb, buf, bsize);
    }
    if (ADXB_CheckSpsd(buf) != 0) {
        return ADXB_DecodeHeaderSpsd(adxb, buf, bsize);
    }
    if (ADXB_CheckWav(buf) != 0) {
        return ADXB_DecodeHeaderWav(adxb, buf, bsize);
    }
    if (ADXB_CheckAiff(buf) != 0) {
        return ADXB_DecodeHeaderAiff(adxb, buf, bsize);
    }
    if (ADXB_CheckAu(buf) != 0) {
        return ADXB_DecodeHeaderAu(adxb, buf, bsize);
    }
    if (ADXB_CheckAc3(buf) != 0) {
        return ADXB_DecodeHeaderAc3(adxb, buf, bsize);
    }
    return -1;
}

void ADXB_EntryGetWrFunc(ADXB adxb, ADXB_GETWRFN func, void *obj)
{
    adxb->get_wr = func;
    adxb->get_wr_obj = obj;
}

void ADXB_EntryAddWrFunc(ADXB adxb, ADXB_ADDWRFN func, void *obj)
{
    adxb->add_wr = func;
    adxb->add_wr_obj = obj;
}

Sint16 *ADXB_GetPcmBuf(ADXB adxb)
{
    return adxb->pcmbuf;
}

Sint32 ADXB_GetFormat(ADXB adxb)
{
    return adxb->format;
}

Sint32 ADXB_GetSfreq(ADXB adxb)
{
    return adxb->sfreq;
}

/* Pro Logic II makes mono data two channels */
Sint32 ADXB_GetNumChan(ADXB adxb)
{
    if (adxb->nch == 1 && adxb->pl2 != 0) {
        return 2;
    }
    return adxb->nch;
}

Sint32 ADXB_GetFmtBps(ADXB adxb)
{
    return adxb->nbits;
}

/* the bits a sample of the output: 16, but for SPSD's and WAV's narrower ones */
Sint32 ADXB_GetOutBps(ADXB adxb)
{
    Sint16 format;

    format = adxb->format;
    if (format == ADXB_FMT_ADX) {
        return 16;
    }
    if (format == ADXB_FMT_SPSD) {
        if (adxb->pcmtype == 2) {
            return 4;
        }
        return adxb->pcmtype == 1 ? 8 : 16;
    }
    if (format == ADXB_FMT_WAV) {
        return adxb->pcmtype == 2 ? 4 : 16;
    }
    return 16;
}

Sint32 ADXB_GetBlkSmpl(ADXB adxb)
{
    return adxb->blksmpl;
}

Sint32 ADXB_GetBlkLen(ADXB adxb)
{
    return adxb->blklen;
}

Sint32 ADXB_GetTotalNumSmpl(ADXB adxb)
{
    return adxb->nsmpl;
}

Sint32 ADXB_GetCof(ADXB adxb)
{
    return adxb->cof;
}

Sint32 ADXB_GetLpInsNsmpl(ADXB adxb)
{
    return adxb->lpinsnsmpl;
}

Sint32 ADXB_GetNumLoop(ADXB adxb)
{
    return adxb->nloop;
}

Sint32 ADXB_GetLpStartPos(ADXB adxb)
{
    return adxb->lpspos;
}

Sint32 ADXB_GetLpStartOfst(ADXB adxb)
{
    if (adxb == NULL) {
        return 0;
    }
    return adxb->lpsofst;
}

Sint32 ADXB_GetLpEndPos(ADXB adxb)
{
    return adxb->lpepos;
}

Sint32 ADXB_GetLpEndOfst(ADXB adxb)
{
    return adxb->lpeofst;
}

Sint32 ADXB_GetAinfLen(ADXB adxb)
{
    return adxb->ainflen;
}

Sint16 ADXB_GetDefOutVol(ADXB adxb)
{
    return adxb->defoutvol;
}

Sint16 ADXB_GetDefPan(ADXB adxb, Sint32 ch)
{
    return adxb->defpan[ch];
}

Uint8 *ADXB_GetDataId(ADXB adxb)
{
    return adxb->dataid;
}

/* the expander's key and history, to go back to */
void ADXB_TakeSnapshot(ADXB adxb)
{
    ADXPD_GetDly(adxb->xpd, adxb->snap_dly1, adxb->snap_dly2);
    ADXPD_GetExtPrm(adxb->xpd, &adxb->snap_k0, &adxb->snap_km, &adxb->snap_ka);
}

void ADXB_RestoreSnapshot(ADXB adxb)
{
    ADXPD_SetDly(adxb->xpd, adxb->snap_dly1, adxb->snap_dly2);
    ADXPD_SetExtPrm(adxb->xpd, adxb->snap_k0, adxb->snap_km, adxb->snap_ka);
}

/* the key from str, for this stream's data */
void ADXB_SetExtString(ADXB adxb, Char8 *str)
{
    Sint16 k0;
    Sint16 km;
    Sint16 ka;

    SKG_GenerateKey(str, strlen(str), &k0, &km, &ka);
    adxb->k0 = k0;
    adxb->km = km;
    adxb->ka = ka;
}

void ADXB_SetDefExtString(Char8 *str)
{
    SKG_GenerateKey(str, strlen(str), &adxb_def_k0, &adxb_def_km, &adxb_def_ka);
}

/* From version 4 a header's flags say how the data is scrambled: 0x10, with a key from its sample count; 0x08, with
   the stream's key (the default when it has none). Anything else isn't. */
Sint32 adxb_get_key(ADXB adxb, Uint8 ver, Uint8 flag, Sint32 nsmpl, Sint16 *k0, Sint16 *km, Sint16 *ka)
{
    Char8 str[16];

    if (ver >= 4) {
        if (flag >= 0x10) {
            sprintf(str, "%08X", nsmpl);
            SKG_GenerateKey(str, 8, k0, km, ka);
        } else if (flag >= 0x08) {
            if (adxb->k0 == 0 && adxb->km == 0 && adxb->ka == 0) {
                adxb->k0 = adxb_def_k0;
                adxb->km = adxb_def_km;
                adxb->ka = adxb_def_ka;
            }
            *k0 = adxb->k0;
            *km = adxb->km;
            *ka = adxb->ka;
        } else {
            *k0 = 0;
            *km = 0;
            *ka = 0;
        }
    } else {
        *k0 = 0;
        *km = 0;
        *ka = 0;
    }
    return 0;
}

Sint32 ADXB_GetStat(ADXB adxb)
{
    return adxb->stat;
}

/* ADX's data is whole blocks; the others' whole samples */
void ADXB_EntryData(ADXB adxb, Sint8 *data, Sint32 len)
{
    if (adxb->format == ADXB_FMT_ADX) {
        adxb->ent.data = data;
        adxb->ent.nblk = len / adxb->blklen;
        adxb->nblkdec = 0;
        adxb->decnsmpl = 0;
        adxb->decdtlen = 0;
    } else {
        adxb->ent.data = data;
        adxb->ent.nblk = len / (adxb->nbits / 8 * adxb->nch);
        adxb->nblkdec = 0;
        adxb->decnsmpl = 0;
        adxb->decdtlen = 0;
    }
}

void ADXB_Start(ADXB adxb)
{
    if (adxb->stat == ADXB_STAT_STOP) {
        adxb->stat = ADXB_STAT_START;
    }
}

void ADXB_Stop(ADXB adxb)
{
    if (adxb->pl2 != 0) {
        pl2resetfunc();
    }
    ADXPD_Stop(adxb->xpd);
    adxb->stat = ADXB_STAT_STOP;
}

void ADXB_Reset(ADXB adxb)
{
    if (adxb->stat == ADXB_STAT_DECEND) {
        ADXPD_Reset(adxb->xpd);
        adxb->wpos = 0;
        adxb->stat = ADXB_STAT_STOP;
    }
}

Sint32 ADXB_GetDecDtLen(ADXB adxb)
{
    return adxb->decdtlen;
}

Sint32 ADXB_GetDecNumSmpl(ADXB adxb)
{
    return adxb->decnsmpl;
}

ADXPD ADXB_GetAdxpd(ADXB adxb)
{
    return adxb->xpd;
}

void ADXB_EvokeExpandMono(ADXB adxb, Sint32 nblk)
{
    struct _adxb_ent *ent;
    ADXPD xpd;

    ent = &adxb->ent;
    xpd = adxb->xpd;
    ADXPD_EntryMono(xpd, ent->data, nblk, ent->pcmbuf + ent->wpos, NULL);
    ADXPD_Start(xpd);
}

/* the blocks interleave the channels: nblk a channel is twice as many */
void ADXB_EvokeExpandSte(ADXB adxb, Sint32 nblk)
{
    struct _adxb_ent *ent;
    ADXPD xpd;
    Sint16 *obuf;

    ent = &adxb->ent;
    xpd = adxb->xpd;
    obuf = ent->pcmbuf + ent->wpos;
    ADXPD_EntrySte(xpd, ent->data, nblk * 2, obuf, obuf + ent->pcmbdist);
    ADXPD_Start(xpd);
}

void ADXB_EvokeExpandPl2(ADXB adxb, Sint32 nblk)
{
    struct _adxb_ent *ent;
    ADXPD xpd;
    Sint16 *obuf;

    ent = &adxb->ent;
    xpd = adxb->xpd;
    obuf = ent->pcmbuf + ent->wpos;
    ADXPD_EntryPl2(xpd, ent->data, nblk, obuf, obuf + ent->pcmbdist);
    ADXPD_Start(xpd);
}

/* Expands as many blocks as the data has, the buffer has room for and the stream still wants. */
void ADXB_EvokeDecode(ADXB adxb)
{
    struct _adxb_ent *ent;
    Sint32 ndata;
    Sint32 pcmbsize;
    Sint32 blksmpl;
    Sint32 wpos;
    Sint32 nreq;
    Sint32 nreqblk;
    Sint32 nendblk;
    Sint32 nendsmpl;
    Sint32 rest;
    Sint32 nroom;
    Sint32 nblk;

    ent = &adxb->ent;
    ndata = ent->nblk / ent->nch;
    pcmbsize = ent->pcmbsize;
    blksmpl = ent->blksmpl;
    wpos = ent->wpos;
    nreq = ent->nreq;
    nreqblk = (nreq + blksmpl - 1) / blksmpl;
    nendblk = (pcmbsize - wpos + blksmpl - 1) / blksmpl;
    rest = blksmpl - (nreq + blksmpl - 1) % blksmpl - 1;
    nroom = ent->nroom;
    nendsmpl = nendblk * blksmpl;
    if (nreqblk < nendblk) {
        if (wpos + nendsmpl - rest < pcmbsize) {
            nendblk++;
        }
    }
    if (nreq < nroom) {
        nroom += rest;
    }
    nblk = ADXB_MIN(nroom / blksmpl, ndata);
    nblk = ADXB_MIN(nreqblk, nblk);
    nblk = ADXB_MIN(nendblk, nblk);
    if (ent->nch == 2) {
        ADXB_EvokeExpandSte(adxb, nblk);
    } else if (adxb->pl2 != 0) {
        ADXB_EvokeExpandPl2(adxb, nblk);
    } else {
        ADXB_EvokeExpandMono(adxb, nblk);
    }
}

/* copies n samples, one at a time */
void memcpy2(Sint16 *dst, Sint16 *src, Sint32 n)
{
    while (n > 0) {
        *dst++ = *src++;
        n--;
    }
}

/* the samples decoded past the buffer's end go back to its start */
void ADXB_CopyExtraBufSte(Sint16 *buf, Sint32 bsize, Sint32 bdist, Sint32 nsmpl)
{
    memcpy2(buf, buf + bsize, nsmpl);
    memcpy2(&buf[bdist], &buf[bdist + bsize], nsmpl);
}

void ADXB_CopyExtraBufMono(Sint16 *buf, Sint32 bsize, Sint32 bdist, Sint32 nsmpl)
{
    memcpy2(buf, buf + bsize, nsmpl);
}

/* Counts what the expander did: of the last block wanted, only the samples up to nreq. Samples past the buffer's
   end go back to its start. */
void ADXB_EndDecode(ADXB adxb)
{
    struct _adxb_ent *ent;
    Sint16 *pcmbuf;
    Sint32 bsize;
    Sint32 bdist;
    Sint32 blklen;
    Sint32 blksmpl;
    Sint32 wpos;
    Sint32 nreqblk;
    Sint32 rest;
    Sint32 ndecblk;
    Sint32 nsmpl;

    ent = &adxb->ent;
    pcmbuf = ent->pcmbuf;
    blklen = ent->blklen;
    blksmpl = ent->blksmpl;
    wpos = ent->wpos;
    bdist = adxb->pcmbdist;
    bsize = adxb->pcmbsize;
    nreqblk = (ent->nreq + blksmpl - 1) / blksmpl;
    rest = blksmpl - (ent->nreq + blksmpl - 1) % blksmpl - 1;
    ndecblk = ADXPD_GetNumBlk(adxb->xpd);
    nsmpl = ndecblk * blksmpl / ent->nch;
    adxb->decnsmpl = ndecblk < nreqblk * ent->nch ? nsmpl : nsmpl - rest;
    adxb->decdtlen = ndecblk * blklen;
    wpos += adxb->decnsmpl;
    if (wpos >= bsize) {
        wpos -= bsize;
        if (ent->nch == 2 || adxb->pl2 != 0) {
            ADXB_CopyExtraBufSte(pcmbuf, bsize, bdist, wpos);
        } else {
            ADXB_CopyExtraBufMono(pcmbuf, bsize, bdist, wpos);
        }
    }
}

/* Starts the expander once it's free, then waits for it. With Pro Logic II on, the mono samples are encoded into
   both channels. */
void ADXB_ExecOneAdx(ADXB adxb)
{
    ADXPD xpd;
    Sint32 i;

    if (adxb->stat == ADXB_STAT_START) {
        if (ADXPD_GetStat(adxb->xpd) == ADXPD_STAT_STOP) {
            adxb->get_wr(adxb->get_wr_obj, &adxb->ent.wpos, &adxb->ent.nroom, &adxb->ent.nreq);
            ADXB_EvokeDecode(adxb);
            adxb->stat = ADXB_STAT_EXEC;
        }
    }
    if (adxb->stat == ADXB_STAT_EXEC) {
        ADXPD_ExecHndl(adxb->xpd);
        if (ADXPD_GetStat(adxb->xpd) == ADXPD_STAT_END) {
            if (adxb->pl2 != 0) {
                xpd = adxb->xpd;
                for (i = 0; i < xpd->ndecblk * ADX_BLKSMPL; i++) {
                    pl2encodefunc(adxb, xpd->obuf[0][i], &xpd->obuf[0][i], &xpd->obuf[1][i]);
                }
            }
            ADXB_EndDecode(adxb);
            ADXPD_Reset(adxb->xpd);
            adxb->add_wr(adxb->add_wr_obj, adxb->decdtlen, adxb->decnsmpl);
            adxb->stat = ADXB_STAT_DECEND;
        }
    }
}

void ADXB_ExecHndl(ADXB adxb)
{
    if (adxb->format == ADXB_FMT_ADX) {
        ADXB_ExecOneAdx(adxb);
    } else if (adxb->format == ADXB_FMT_AHX) {
        ADXB_ExecOneAhx(adxb);
    } else if (adxb->format == ADXB_FMT_SPSD) {
        ADXB_ExecOneSpsd(adxb);
    } else if (adxb->format == ADXB_FMT_AIFF) {
        ADXB_ExecOneAiff(adxb);
    } else if (adxb->format == ADXB_FMT_AU) {
        ADXB_ExecOneAu(adxb);
    } else if (adxb->format == ADXB_FMT_WAV) {
        ADXB_ExecOneWav(adxb);
    } else if (adxb->format == ADXB_FMT_AC3) {
        ADXB_ExecOneAc3(adxb);
    }
}

void ADXB_ExecServer(void)
{
    Sint32 i;

    for (i = 0; i < ADXB_MAX_OBJ; i++) {
        if (adxb_obj[i].used == 1) {
            ADXB_ExecHndl(&adxb_obj[i]);
        }
    }
}
