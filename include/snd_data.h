/* The sound engine's data: the SPU memory map, and each bank's sample headers (phd) and sound tables (tsb). */
#ifndef SND_DATA_H
#define SND_DATA_H

extern char SpuMap[80];

extern char phd_com_e[], phd_pl00[], phd_pl02[], phd_pl03[], phd_pl04[], phd_pl07[], phd_pl0a[], phd_pl0b[];
extern char phd_pl10[], phd_pl11[], phd_pl12[], phd_pl13[], phd_pl14[], phd_pl15[], phd_pl16[], phd_pl18[];
extern char phd_pl19[], phd_pl1a[], phd_pl1b[], phd_pl1c[], phd_pl1d[], phd_pl1f[], phd_pl22[], phd_pl2c[];
extern char phd_pl2d[], phd_coin[];

extern char tsb_com_e[], tsb_pl00[], tsb_pl02[], tsb_pl03[], tsb_pl04[], tsb_pl07[], tsb_pl0a[], tsb_pl0b[];
extern char tsb_pl10[], tsb_pl11[], tsb_pl12[], tsb_pl13[], tsb_pl14[], tsb_pl15[], tsb_pl16[], tsb_pl18[];
extern char tsb_pl19[], tsb_pl1a[], tsb_pl1b[], tsb_pl1c[], tsb_pl1d[], tsb_pl1f[], tsb_pl22[], tsb_pl2c[];
extern char tsb_pl2d[], tsb_coin[];

#endif
