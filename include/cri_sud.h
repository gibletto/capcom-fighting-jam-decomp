/* CRI SUD: reads the user data of Sofdec's pictures */
#ifndef CRI_SUD_H
#define CRI_SUD_H

#include "cri_xpt.h"

void SUD_Init(void);
void SUD_Finish(void);
Sint32 SUD_AnalyTypeDivField(Sint8 *buf, Sint32 len);
Sint32 SUD_AnalyTypeCcs(Sint8 *buf, Sint32 len);
Sint32 SUD_AnalyTypeInterlace(Sint8 *buf, Sint32 len);
void SUD_MakePicUsrDat(Sint8 *buf, Sint32 len, Sint32 *type);
void SUD_SetFmtTypeToBuf(Sint8 *buf, Sint32 *type);
void SUD_SearchSudDat(Sint8 *buf, Sint32 len, Sint8 **dat, Sint32 *size);
Sint32 SUD_GetSudDatSize(Sint8 *buf);

#endif
