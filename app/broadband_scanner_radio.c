/*
 * BK4819 hardware adapter for the broadband scanner.
 *
 * Frequency programming follows the proven Spectrum implementation:
 * program the synthesizer, select the RF filter path, then strobe REG_30.
 * RSSI is read directly from the BK4819 so carrier detection does not depend
 * on audible audio or squelch opening.
 */
#include "app/broadband_scanner_radio.h"

#include "driver/bk4819.h"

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
