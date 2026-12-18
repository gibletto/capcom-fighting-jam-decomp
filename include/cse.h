/* The Capcom sound engine's driver. */
#ifndef CSE_H
#define CSE_H

int cseInitSndDrv(void);
int cseGetBdSize(void *pPhd);
int cseSendBd2SpuWithId(void *ee_addr, unsigned int size, unsigned int bank, unsigned int id);
int cseCheckVTransStatus(unsigned int vtrans_check_type);
int cseTsbRequest(unsigned short bank, unsigned short code, int NumArgSets, ...);
int cseExecServer(void);

#endif
