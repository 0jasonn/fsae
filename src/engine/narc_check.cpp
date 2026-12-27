#include "engine/functions.h"
#include "global.h"
#include "engine/narc_check_api.h"
#include "engine/nns_g2d.h"

// Narc_IsValidHeader (Narc_IsValidHeader, provisional name): 1 when the data starts with the NARC magic, the byte order mark
// 0xfffe at +4 and the version 0x100 at +6.
s32 Narc_IsValidHeader(u8 *data) {
    if (((const NNSG2dBinaryFileHeader *)data)->signature != 0x4352414e) {
        return 0;
    }
    if (((const NNSG2dBinaryFileHeader *)data)->byteOrder != 0xfffe) {
        return 0;
    }
    return ((const NNSG2dBinaryFileHeader *)data)->version == 0x100;
}
