/*
 * net_report.h  The matches finished in a netplay session, as whole numbers for the lobby's stats (net_report.c)
 */

#ifndef NET_REPORT_H
#define NET_REPORT_H

#include "host.h"

enum { REPORT_TEXT = 400 };

void net_report_begin(void);                            /* a new session */
void net_report_frame(unsigned frame, const HOST_FIGHT* f);     /* after each frame, those run again too */
int net_report_take(char text[REPORT_TEXT]);            /* the next finished match's numbers: 1, or 0 for none */

#endif
