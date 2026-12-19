/*
 * Broadband scanner state machine.
 *
 * This module is deliberately independent from the radio driver and UI.
 * Hardware tuning, RSSI measurement and display are supplied by the caller.
 */
#ifndef BROADBAND_SCANNER_H
#define BROADBAND_SCANNER_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    BBSCANNER_STOPPED = 0,
    BBSCANNER_SCANNING,
    BBSCANNER_HOLDING,
    BBSCANNER_PAUSED,
    BBSCANNER_FAULT
} BBScannerState;

typedef struct {
    uint32_t start_frequency;
    uint32_t stop_frequency;
    uint32_t step;
    uint16_t signal_threshold;
    uint16_t release_threshold;
    uint8_t release_confirmations;
} BBScannerConfig;

typedef struct {
    bool (*set_frequency)(uint32_t frequency, void *context);
    uint16_t (*read_rssi)(void *context);
    void *context;
} BBScannerHardware;

typedef struct {
    BBScannerConfig config;
    BBScannerHardware hardware;
    BBScannerState state;
    BBScannerState resume_state;
    uint32_t current_frequency;
    uint16_t last_rssi;
    uint8_t release_count;
    bool frequency_needs_tuning;
} BBScanner;

bool BBSCANNER_Init(BBScanner *scanner,
                    const BBScannerConfig *config,
                    const BBScannerHardware *hardware);
bool BBSCANNER_Start(BBScanner *scanner);
void BBSCANNER_Stop(BBScanner *scanner);
void BBSCANNER_Pause(BBScanner *scanner);
void BBSCANNER_Resume(BBScanner *scanner);
void BBSCANNER_Skip(BBScanner *scanner);
void BBSCANNER_Tick(BBScanner *scanner);

#endif /* BROADBAND_SCANNER_H */
