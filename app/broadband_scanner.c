/*
 * Broadband scanner state machine.
 *
 * One Tick performs at most one hardware operation. This keeps the engine
 * cooperative: the application controls the cadence and remains responsive.
 */
#include "app/broadband_scanner.h"

#include <stddef.h>

static bool BBSCANNER_LoadIndexedFrequency(BBScanner *scanner)
{
    if (scanner->config.frequency_source == NULL) {
        return false;
    }

    if (!scanner->config.frequency_source(scanner->frequency_index,
                                          &scanner->current_frequency,
                                          scanner->config.frequency_context)) {
        scanner->state = BBSCANNER_FAULT;
        return false;
    }

    return true;
}

static void BBSCANNER_AdvanceFrequency(BBScanner *scanner)
{
    if (scanner->config.frequency_source != NULL) {
        if (scanner->frequency_index + 1 >= scanner->config.frequency_count) {
            scanner->frequency_index = 0;
        } else {
            scanner->frequency_index++;
        }

        if (!BBSCANNER_LoadIndexedFrequency(scanner)) {
            return;
        }
    } else {
        const uint32_t remaining =
            scanner->config.stop_frequency - scanner->current_frequency;

        if (scanner->config.step > remaining) {
            scanner->current_frequency = scanner->config.start_frequency;
        } else {
            scanner->current_frequency += scanner->config.step;
        }
    }

    scanner->frequency_needs_tuning = true;
    scanner->release_count = 0;
}

bool BBSCANNER_Init(BBScanner *scanner,
                    const BBScannerConfig *config,
                    const BBScannerHardware *hardware)
{
    uint32_t first_frequency;

    if (scanner == NULL || config == NULL || hardware == NULL ||
        hardware->set_frequency == NULL || hardware->read_rssi == NULL ||
        config->signal_threshold < config->release_threshold ||
        config->release_confirmations == 0) {
        return false;
    }

    if (config->frequency_source != NULL) {
        if (config->frequency_count == 0 ||
            !config->frequency_source(0, &first_frequency,
                                     config->frequency_context)) {
            return false;
        }
    } else {
        if (config->start_frequency > config->stop_frequency ||
            config->step == 0) {
            return false;
        }
        first_frequency = config->start_frequency;
    }

    scanner->config = *config;
    scanner->hardware = *hardware;
    scanner->state = BBSCANNER_STOPPED;
    scanner->resume_state = BBSCANNER_SCANNING;
    scanner->current_frequency = first_frequency;
    scanner->frequency_index = 0;
    scanner->last_rssi = 0;
    scanner->release_count = 0;
    scanner->frequency_needs_tuning = true;

    return true;
}

bool BBSCANNER_Start(BBScanner *scanner)
{
    if (scanner == NULL || scanner->hardware.set_frequency == NULL ||
        scanner->hardware.read_rssi == NULL) {
        return false;
    }

    scanner->frequency_index = 0;
    if (scanner->config.frequency_source != NULL) {
        if (!BBSCANNER_LoadIndexedFrequency(scanner)) {
            return false;
        }
    } else {
        scanner->current_frequency = scanner->config.start_frequency;
    }

    scanner->last_rssi = 0;
    scanner->release_count = 0;
    scanner->frequency_needs_tuning = true;
    scanner->state = BBSCANNER_SCANNING;
    scanner->resume_state = BBSCANNER_SCANNING;
    return true;
}

void BBSCANNER_Stop(BBScanner *scanner)
{
    if (scanner == NULL) {
        return;
    }

    scanner->state = BBSCANNER_STOPPED;
    scanner->release_count = 0;
}

void BBSCANNER_Pause(BBScanner *scanner)
{
    if (scanner == NULL ||
        (scanner->state != BBSCANNER_SCANNING &&
         scanner->state != BBSCANNER_HOLDING)) {
        return;
    }

    scanner->resume_state = scanner->state;
    scanner->state = BBSCANNER_PAUSED;
}

void BBSCANNER_Resume(BBScanner *scanner)
{
    if (scanner == NULL || scanner->state != BBSCANNER_PAUSED) {
        return;
    }

    scanner->state = scanner->resume_state;
    scanner->release_count = 0;
}

void BBSCANNER_Skip(BBScanner *scanner)
{
    if (scanner == NULL ||
        (scanner->state != BBSCANNER_HOLDING &&
         scanner->state != BBSCANNER_PAUSED)) {
        return;
    }

    BBSCANNER_AdvanceFrequency(scanner);
    if (scanner->state == BBSCANNER_FAULT) {
        return;
    }

    scanner->state = BBSCANNER_SCANNING;
    scanner->resume_state = BBSCANNER_SCANNING;
}

void BBSCANNER_Tick(BBScanner *scanner)
{
    uint16_t rssi;

    if (scanner == NULL) {
        return;
    }

    if (scanner->state == BBSCANNER_SCANNING) {
        if (scanner->frequency_needs_tuning) {
            if (!scanner->hardware.set_frequency(
                    scanner->current_frequency,
                    scanner->hardware.context)) {
                scanner->state = BBSCANNER_FAULT;
                return;
            }

            scanner->frequency_needs_tuning = false;
            return;
        }

        rssi = scanner->hardware.read_rssi(scanner->hardware.context);
        scanner->last_rssi = rssi;

        if (rssi >= scanner->config.signal_threshold) {
            scanner->state = BBSCANNER_HOLDING;
            scanner->release_count = 0;
            return;
        }

        BBSCANNER_AdvanceFrequency(scanner);
        return;
    }

    if (scanner->state == BBSCANNER_HOLDING) {
        rssi = scanner->hardware.read_rssi(scanner->hardware.context);
        scanner->last_rssi = rssi;

        if (rssi <= scanner->config.release_threshold) {
            if (scanner->release_count < scanner->config.release_confirmations) {
                scanner->release_count++;
            }

            if (scanner->release_count >=
                scanner->config.release_confirmations) {
                scanner->state = BBSCANNER_SCANNING;
                scanner->release_count = 0;
                scanner->frequency_needs_tuning = true;
            }
        } else {
            /* Any reading above the release threshold resets the debounce. */
            scanner->release_count = 0;
        }
    }
}
