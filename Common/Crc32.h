/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Common
 * FileName: Crc32.h
 * Author: Ethan_z
 * CreateDate: 2026-12-07
 * Description: CRC-32 (reflected, poly 0xEDB88320 = ISO-HDLC/zlib), shared by
 *              Boot image validation, the Fl download manager (checkMemory)
 *              and the post-build image patcher (cmake/scripts/patch_crc.py).
 *-----------------------------------------------------------------------------
 */

#ifndef CRC32_H
#define CRC32_H

#include "typedefs.h"

/*Streaming form: begin with Crc32_Init, feed Crc32_Update per chunk, close
with Crc32_Final. Crc32_Calc is the one-shot helper over a single buffer.*/
void Crc32_Init(uint32* state);
void Crc32_Update(uint32* state, const uint8* data, uint32 length);
uint32 Crc32_Final(const uint32* state);
uint32 Crc32_Calc(const uint8* data, uint32 length);

#endif /* CRC32_H */
