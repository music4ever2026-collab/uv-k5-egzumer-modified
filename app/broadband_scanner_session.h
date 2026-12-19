/*
 * Broadband scanner radio session.
 *
 * Saves the user's VFO/channel context before entering scanner mode and
 * restores it through the normal radio configuration path on exit.
 */
#ifndef BROADBAND_SCANNER_SESSION_H
#define BROADBAND_SCANNER_SESSION_H

#include <stdbool.h>

/* Capture the current radio/VFO context. Returns false if already active. */
bool BBSCANNER_SESSION_Begin(void);

/* Restore the captured context and return the display to the main screen. */
bool BBSCANNER_SESSION_Restore(void);

/* True while a saved radio context is available. */
bool BBSCANNER_SESSION_IsActive(void);

#endif /* BROADBAND_SCANNER_SESSION_H */
