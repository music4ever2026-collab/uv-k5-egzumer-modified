/*
 * Fixed broadband scanner profile catalogue.
 *
 * This file contains labels and stable IDs only. Scan ranges, channel grids,
 * modulation and BK4819 filter selections will be attached in a separate
 * validated configuration layer; the UI must not invent those values.
 */
#include "app/broadband_scanner_profiles.h"

static const BBScannerProfileInfo profiles[BBSCANNER_PROFILE_COUNT] = {
    { BBSCANNER_PROFILE_CB_AM,             "CB AM" },
    { BBSCANNER_PROFILE_CB_FM,             "CB FM" },
    { BBSCANNER_PROFILE_CB_SSB,            "CB SSB" },
    { BBSCANNER_PROFILE_AIRBAND_LOW,       "Airband LOW" },
    { BBSCANNER_PROFILE_AIRBAND_HIGH,      "Airband HIGH" },
    { BBSCANNER_PROFILE_AIRBAND_FULL,      "Airband FULL" },
    { BBSCANNER_PROFILE_SEEFUNK,           "Seefunk" },
    { BBSCANNER_PROFILE_2M_BAND,            "2M Band" },
    { BBSCANNER_PROFILE_70CM_BAND,          "70cm Band" },
    { BBSCANNER_PROFILE_BETRIEBSFUNK_2M,    "Betriebsfunk 2M" },
    { BBSCANNER_PROFILE_BETRIEBSFUNK_70CM,  "Betriebsfunk 70cm" },
    { BBSCANNER_PROFILE_PMR446,             "PMR446" },
    { BBSCANNER_PROFILE_FREENET,            "Freenet" }
};

const BBScannerProfileInfo *BBSCANNER_PROFILES_Get(uint8_t index)
{
    if (index >= BBSCANNER_PROFILE_COUNT) {
        return 0;
    }

    return &profiles[index];
}

uint8_t BBSCANNER_PROFILES_GetCount(void)
{
    return (uint8_t)BBSCANNER_PROFILE_COUNT;
}
