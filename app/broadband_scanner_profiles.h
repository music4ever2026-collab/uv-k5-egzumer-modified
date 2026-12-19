/*
 * Fixed broadband scanner profile catalogue.
 *
 * The catalogue order is the user-facing Speed-Scan order. Frequency values
 * are expressed in kHz. A profile is marked configured only after its full
 * frequency grid and radio settings have been verified for this hardware.
 */
#ifndef BROADBAND_SCANNER_PROFILES_H
#define BROADBAND_SCANNER_PROFILES_H

#include <stdbool.h>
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

typedef enum {
    BBSCANNER_MODULATION_UNSET = 0,
    BBSCANNER_MODULATION_FM,
    BBSCANNER_MODULATION_AM,
    BBSCANNER_MODULATION_USB
} BBScannerProfileModulation;

typedef enum {
    BBSCANNER_FILTER_UNSET = 0,
    BBSCANNER_FILTER_WIDE,
    BBSCANNER_FILTER_NARROW,
    BBSCANNER_FILTER_NARROWER
} BBScannerProfileFilter;

typedef struct {
    BBScannerProfileId id;
    const char *name;
    uint32_t start_frequency_khz;
    uint32_t stop_frequency_khz;
    uint32_t step_hz;
    BBScannerProfileModulation modulation;
    BBScannerProfileFilter filter;
    bool configured;
} BBScannerProfileInfo;

const BBScannerProfileInfo *BBSCANNER_PROFILES_Get(uint8_t index);
const BBScannerProfileInfo *BBSCANNER_PROFILES_GetById(BBScannerProfileId id);
uint8_t BBSCANNER_PROFILES_GetCount(void);

#endif /* BROADBAND_SCANNER_PROFILES_H */
