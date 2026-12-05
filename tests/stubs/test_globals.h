/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR host tests
 * FileName: test_globals.h
 * Description: Force-included into every test translation unit (gcc
 *              -include, see tests/CMakeLists.txt). Declares the process
 *              memory backing store that -DBOOT_HANDSHAKE_ADDR points the
 *              Boot<->App handshake block at, so Uds.c can write the
 *              handover record on the host without touching 0x20006FE0.
 *-----------------------------------------------------------------------------
 */

#ifndef TEST_GLOBALS_H
#define TEST_GLOBALS_H

#include <stdint.h>

extern uint64_t g_testHandshake[4U];   /*32 bytes, 8-byte aligned*/

/*redirect the Boot<->App handshake block into process memory: defined
BEFORE Common/Boot_Handshake.h expands (this header is force-included
into every TU), whose #ifndef guard then keeps its own address*/
#define BOOT_HANDSHAKE_ADDR ((uintptr_t)g_testHandshake)

#endif /* TEST_GLOBALS_H */
