/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR host tests
 * FileName: oled.h (stub)
 * Description: Stand-in for the Hal oled.h on the host: Uds.c calls
 *              OLED_Clear() when the App hands the flashing session over
 *              to Boot (10 02, Uds_RequestBootFlashing). The real driver
 *              is hardware-bound (SPI/I2C display) and not part of the
 *              host build, so the stub is a plain declaration - the call
 *              is a display wipe with no observable UDS effect.
 *-----------------------------------------------------------------------------
 */

#ifndef OLED_H_STUB_H
#define OLED_H_STUB_H

void OLED_Clear(void);

#endif /* OLED_H_STUB_H */
