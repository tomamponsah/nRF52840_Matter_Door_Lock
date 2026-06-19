/*
 * Battery voltage / percentage for the Seeed XIAO nRF52840.
 * Reads the single-cell LiPo on AIN7 (P0.31) via the onboard divider.
 */

#pragma once

namespace Battery
{
/* Initialize the battery ADC channel + divider-enable GPIO. Returns true on success. */
bool Init();

/* Read the battery voltage in millivolts (>= 0), or -1 on error. */
int ReadMilliVolts();

/* Convert a millivolt reading to a single-cell LiPo percentage (0-100). */
int PercentFromMilliVolts(int milliVolts);

/* Convenience: read and convert in one call. Returns 0-100, or -1 on error. */
int Percent();
} /* namespace Battery */
