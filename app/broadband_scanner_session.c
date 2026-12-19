/*
 * Broadband scanner radio session.
 *
 * VFO_Info_t contains self-referential pRX/pTX pointers, so the snapshot
 * stores the structures and rebuilds those pointers after restoring them.
 */
#include "app/broadband_scanner_session.h"

#include <string.h>

#include "radio.h"
#include "misc.h"
#include "settings.h"
#include "ui/ui.h"

typedef struct {
    VFO_Info_t vfo_info[2];
    uint8_t screen_channel[2];
    uint8_t frequency_channel[2];
    uint8_t memory_channel[2];
    uint8_t tx_vfo;
    uint8_t rx_vfo;
    uint8_t cross_band;
    uint8_t dual_watch;
    bool valid;
} BBScannerRadioSnapshot;

static BBScannerRadioSnapshot snapshot;

static void BBSCANNER_SESSION_RebuildVfoPointers(VFO_Info_t *vfo)
{
    if (vfo->FrequencyReverse) {
        vfo->pRX = &vfo->freq_config_TX;
        vfo->pTX = &vfo->freq_config_RX;
    } else {
        vfo->pRX = &vfo->freq_config_RX;
        vfo->pTX = &vfo->freq_config_TX;
    }
}

bool BBSCANNER_SESSION_Begin(void)
{
    if (snapshot.valid) {
        return false;
    }

    memcpy(snapshot.vfo_info, gEeprom.VfoInfo, sizeof(snapshot.vfo_info));
    memcpy(snapshot.screen_channel, gEeprom.ScreenChannel,
           sizeof(snapshot.screen_channel));
    memcpy(snapshot.frequency_channel, gEeprom.FreqChannel,
           sizeof(snapshot.frequency_channel));
    memcpy(snapshot.memory_channel, gEeprom.MrChannel,
           sizeof(snapshot.memory_channel));

    snapshot.tx_vfo = gEeprom.TX_VFO;
    snapshot.rx_vfo = gEeprom.RX_VFO;
    snapshot.cross_band = gEeprom.CROSS_BAND_RX_TX;
    snapshot.dual_watch = gEeprom.DUAL_WATCH;
    snapshot.valid = true;

    return true;
}

bool BBSCANNER_SESSION_Restore(void)
{
    if (!snapshot.valid) {
        return false;
    }

    memcpy(gEeprom.VfoInfo, snapshot.vfo_info, sizeof(snapshot.vfo_info));
    memcpy(gEeprom.ScreenChannel, snapshot.screen_channel,
           sizeof(snapshot.screen_channel));
    memcpy(gEeprom.FreqChannel, snapshot.frequency_channel,
           sizeof(snapshot.frequency_channel));
    memcpy(gEeprom.MrChannel, snapshot.memory_channel,
           sizeof(snapshot.memory_channel));

    gEeprom.TX_VFO = snapshot.tx_vfo;
    gEeprom.RX_VFO = snapshot.rx_vfo;
    gEeprom.CROSS_BAND_RX_TX = snapshot.cross_band;
    gEeprom.DUAL_WATCH = snapshot.dual_watch;

    BBSCANNER_SESSION_RebuildVfoPointers(&gEeprom.VfoInfo[0]);
    BBSCANNER_SESSION_RebuildVfoPointers(&gEeprom.VfoInfo[1]);

    /* Re-select pointers and rebuild the BK4819 configuration from the
       restored VFO data instead of restoring scanner-modified registers. */
    RADIO_SelectVfos();
    RADIO_SetupRegisters(true);

    snapshot.valid = false;

    gRequestDisplayScreen = DISPLAY_MAIN;
    gUpdateDisplay = true;
    gUpdateStatus = true;

    return true;
}

bool BBSCANNER_SESSION_IsActive(void)
{
    return snapshot.valid;
}
