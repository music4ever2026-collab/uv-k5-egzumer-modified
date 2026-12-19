/*
 * Broadband scanner controller.
 *
 * Owns the scanner engine and the radio session, but deliberately has no
 * menu, key mapping or display dependencies.
 */
#ifndef BROADBAND_SCANNER_CONTROLLER_H
#define BROADBAND_SCANNER_CONTROLLER_H

#include <stdbool.h>
#include <stdint.h>

#include "app/broadband_scanner.h"

bool BBSCANNER_CONTROLLER_Start(const BBScannerConfig *config);
void BBSCANNER_CONTROLLER_Tick(void);
bool BBSCANNER_CONTROLLER_Stop(void);
BBScannerState BBSCANNER_CONTROLLER_GetState(void);
uint32_t BBSCANNER_CONTROLLER_GetFrequency(void);
uint16_t BBSCANNER_CONTROLLER_GetRSSI(void);

#endif /* BROADBAND_SCANNER_CONTROLLER_H */
