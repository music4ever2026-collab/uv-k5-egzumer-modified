/*
 * Broadband scanner controller.
 *
 * This layer connects the portable scanner state machine to the BK4819
 * adapter and guarantees that the saved VFO context is restored on stop or
 * hardware fault. User interface and key assignments remain separate.
 */
#include "app/broadband_scanner_controller.h"

#include "app/broadband_scanner_radio.h"

static BBScanner scanner;
static bool controller_active;

bool BBSCANNER_CONTROLLER_Start(const BBScannerConfig *config)
{
    BBScannerHardware hardware;

    if (controller_active || config == 0) {
        return false;
    }

    BBSCANNER_RADIO_InitHardware(&hardware);

    /*
     * BeginSession captures the user's VFO context and prepares the normal
     * receiver. The scanner engine then owns frequency changes.
     */
    if (!BBSCANNER_RADIO_BeginSession()) {
        return false;
    }

    if (!BBSCANNER_Init(&scanner, config, &hardware) ||
        !BBSCANNER_Start(&scanner)) {
        (void)BBSCANNER_RADIO_EndSession();
        return false;
    }

    controller_active = true;
    return true;
}

void BBSCANNER_CONTROLLER_Tick(void)
{
    if (!controller_active) {
        return;
    }

    BBSCANNER_Tick(&scanner);

    if (scanner.state == BBSCANNER_FAULT) {
        (void)BBSCANNER_RADIO_EndSession();
        controller_active = false;
    }
}

bool BBSCANNER_CONTROLLER_Stop(void)
{
    if (!controller_active) {
        return false;
    }

    BBSCANNER_Stop(&scanner);
    controller_active = false;
    return BBSCANNER_RADIO_EndSession();
}

BBScannerState BBSCANNER_CONTROLLER_GetState(void)
{
    return scanner.state;
}

uint32_t BBSCANNER_CONTROLLER_GetFrequency(void)
{
    return scanner.current_frequency;
}

uint16_t BBSCANNER_CONTROLLER_GetRSSI(void)
{
    return scanner.last_rssi;
}

bool BBSCANNER_CONTROLLER_IsActive(void)
{
    return controller_active;
}
