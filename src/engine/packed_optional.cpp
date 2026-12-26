#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/packed_optional_api.h"

// Packed_ReadOptional(src) (0x0200ca58): the first byte of src holds the flags. The packed value after the two-byte header
// is read into a local; with bit 0x40 set a second packed value follows it and is read the same way.
void Packed_ReadOptional(const u8 *src) {
    u32 value;
    u8 flags;
    const u8 *next;

    flags = *src;
    next = ReadPackedU32(src + 2, &value);
    if (flags & 0x40) {
        ReadPackedU32(next, &value);
    }
}
