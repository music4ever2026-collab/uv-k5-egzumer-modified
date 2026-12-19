/*
 * Fixed broadband scanner profile catalogue.
 *
 * Known frequency limits are recorded as reference data. Profiles remain
 * unavailable to the start routine until their exact scan grid and receiver
 * configuration have been validated. This prevents accidental blind scans.
 */
#include "app/broadband_scanner_profiles.h"

#define PROFILE(id_, name_, low_, high_, mod_) \
    { id_, name_, low_, high_, 0, mod_, BBSCANNER_FILTER_UNSET, false }

static const BBScannerProfileInfo profiles[BBSCANNER_PROFILE_COUNT] = {
    PROFILE(BBSCANNER_PROFILE_CB_AM, "CB AM", 25615, 30105, BBSCANNER_MODULATION_AM),
    PROFILE(BBSCANNER_PROFILE_CB_FM, "CB FM", 25615, 30105, BBSCANNER_MODULATION_FM),
    PROFILE(BBSCANNER_PROFILE_CB_SSB, "CB SSB", 25615, 30105, BBSCANNER_MODULATION_USB),
    PROFILE(BBSCANNER_PROFILE_AIRBAND_LOW, "Airband LOW", 118000, 125000, BBSCANNER_MODULATION_AM),
    PROFILE(BBSCANNER_PROFILE_AIRBAND_HIGH, "Airband HIGH", 125000, 137000, BBSCANNER_MODULATION_AM),
    PROFILE(BBSCANNER_PROFILE_AIRBAND_FULL, "Airband FULL", 118000, 137000, BBSCANNER_MODULATION_AM),
    PROFILE(BBSCANNER_PROFILE_SEEFUNK, "Seefunk", 155000, 162000, BBSCANNER_MODULATION_FM),
    PROFILE(BBSCANNER_PROFILE_2M_BAND, "2M Band", 0, 0, BBSCANNER_MODULATION_FM),
    PROFILE(BBSCANNER_PROFILE_70CM_BAND, "70cm Band", 0, 0, BBSCANNER_MODULATION_FM),
    PROFILE(BBSCANNER_PROFILE_BETRIEBSFUNK_2M, "Betriebsfunk 2M", 0, 0, BBSCANNER_MODULATION_FM),
    PROFILE(BBSCANNER_PROFILE_BETRIEBSFUNK_70CM, "Betriebsfunk 70cm", 0, 0, BBSCANNER_MODULATION_FM),
    PROFILE(BBSCANNER_PROFILE_PMR446, "PMR446", 0, 0, BBSCANNER_MODULATION_FM),
    PROFILE(BBSCANNER_PROFILE_FREENET, "Freenet", 0, 0, BBSCANNER_MODULATION_FM)
};

#undef PROFILE

const BBScannerProfileInfo *BBSCANNER_PROFILES_Get(uint8_t index)
{
    if (index >= BBSCANNER_PROFILE_COUNT) {
        return 0;
    }

    return &profiles[index];
}

const BBScannerProfileInfo *BBSCANNER_PROFILES_GetById(BBScannerProfileId id)
{
    if ((uint8_t)id >= BBSCANNER_PROFILE_COUNT) {
        return 0;
    }

    return &profiles[id];
}

uint8_t BBSCANNER_PROFILES_GetCount(void)
{
    return (uint8_t)BBSCANNER_PROFILE_COUNT;
}
