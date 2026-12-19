/*
 * Fixed broadband scanner profile catalogue.
 *
 * The catalogue order is the user-facing Speed-Scan order. Frequency,
 * channel-grid and demodulator settings are deliberately kept out of this
 * name-only layer until each profile has a hardware-verified configuration.
 */
#ifndef BROADBAND_SCANNER_PROFILES_H
#define BROADBAND_SCANNER_PROFILES_H

#include <stdint.h>

typedef enum {
    BBSCANNER_PROFILE_CB_AM = 0,
    BBSCANNER_PROFILE_CB_FM,
    BBSCANNER_PROFILE_CB_SSB,
    BBSCANNER_PROFILE_AIRBAND_LOW,
    BBSCANNER_PROFILE_AIRBAND_HIGH,
    BBSCANNER_PROFILE_AIRBAND_FULL,
    BBSCANNER_PROFILE_SEEFUNK,
    BBSCANNER_PROFILE_2M_BAND,
    BBSCANNER_PROFILE_70CM_BAND,
    BBSCANNER_PROFILE_BETRIEBSFUNK_2M,
    BBSCANNER_PROFILE_BETRIEBSFUNK_70CM,
    BBSCANNER_PROFILE_PMR446,
    BBSCANNER_PROFILE_FREENET,
    BBSCANNER_PROFILE_COUNT
} BBScannerProfileId;

typedef struct {
    BBScannerProfileId id;
    const char *name;
} BBScannerProfileInfo;

const BBScannerProfileInfo *BBSCANNER_PROFILES_Get(uint8_t index);
uint8_t BBSCANNER_PROFILES_GetCount(void);

#endif /* BROADBAND_SCANNER_PROFILES_H */
