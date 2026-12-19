/*
 * BK4819 hardware adapter for the broadband scanner.
 *
 * The caller is responsible for putting the radio into a suitable RX state
 * and restoring the previous radio configuration when the scanner exits.
 */
#ifndef BROADBAND_SCANNER_RADIO_H
#define BROADBAND_SCANNER_RADIO_H

#include "app/broadband_scanner.h"

void BBSCANNER_RADIO_InitHardware(BBScannerHardware *hardware);

#endif /* BROADBAND_SCANNER_RADIO_H */
