/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR host tests
 * FileName: Oled_stub.c
 * Description: No-op implementation of the OLED calls the host-built
 *              modules make (Uds.c wipes the display on the 10 02 App->Boot
 *              handover). Nothing to observe on the host.
 *-----------------------------------------------------------------------------
 */

#include "oled.h"

void OLED_Clear(void)
{
}
