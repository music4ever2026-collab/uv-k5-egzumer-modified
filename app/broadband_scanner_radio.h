/*
 * BK4819 hardware adapter for the broadband scanner.
 *
 * The session helpers isolate scanner reception from the user's normal VFO
 * context and restore that context when the scanner exits.
 */
#ifndef BROADBAND_SCANNER_RADIO_H
#define BROADBAND_SCANNER_RADIO_H

#include "app/broadband_scanner.h"

void BBSCANNER_RADIO_InitHardware(BBScannerHardware *hardware);
bool BBSCANNER_RADIO_BeginSession(void);
bool BBSCANNER_RADIO_EndSession(void);

#endif /* BROADBAND_SCANNER_RADIO_H */
