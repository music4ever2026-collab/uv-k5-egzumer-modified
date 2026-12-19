/*
 * BK4819 hardware adapter for the broadband scanner.
 *
 * Frequency programming follows the proven Spectrum implementation:
 * program the synthesizer, select the RF filter path, then strobe REG_30.
 * RSSI is read directly from the BK4819 so carrier detection does not depend
 * on audible audio or squelch opening.
 */
#include "app/broadband_scanner_radio.h"

#include "app/broadband_scanner_session.h"
#include "driver/bk4819.h"
#include "radio.h"
#include "settings.h"

static bool BBSCANNER_RADIO_SetFrequency(uint32_t frequency, void *context)
{
    uint16_t reg;

    (void)context;

    BK4819_SetFrequency(frequency);
    BK4819_PickRXFilterPathBasedOnFrequency(frequency);

    /* Match the synthesizer update sequence used by app/spectrum.c. */
    reg = BK4819_ReadRegister(BK4819_REG_30);
    BK4819_WriteRegister(BK4819_REG_30, 0);
    BK4819_WriteRegister(BK4819_REG_30, reg);

    return true;
}

static uint16_t BBSCANNER_RADIO_ReadRSSI(void *context)
{
    (void)context;
    return BK4819_GetRSSI();
}

void BBSCANNER_RADIO_InitHardware(BBScannerHardware *hardware)
{
    if (hardware == 0) {
        return;
    }

    hardware->set_frequency = BBSCANNER_RADIO_SetFrequency;
    hardware->read_rssi = BBSCANNER_RADIO_ReadRSSI;
    hardware->context = 0;
}

bool BBSCANNER_RADIO_BeginSession(void)
{
    if (!BBSCANNER_SESSION_Begin()) {
        return false;
    }

    /*
     * The broadband scanner owns the receiver while active. Disable the
     * normal VFO alternation modes, then initialise the BK4819 receive path
     * from the saved foreground VFO. The snapshot restores these settings
     * when the scanner session ends.
     */
    gEeprom.CROSS_BAND_RX_TX = CROSS_BAND_OFF;
    gEeprom.DUAL_WATCH = DUAL_WATCH_OFF;

    RADIO_SelectVfos();
    RADIO_SetupRegisters(true);

    return true;
}

bool BBSCANNER_RADIO_EndSession(void)
{
    return BBSCANNER_SESSION_Restore();
}
