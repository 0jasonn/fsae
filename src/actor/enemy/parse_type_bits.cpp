#include "engine/functions.h"

// ParseTypeBits (0x020460e8): the flag bits for a type code: the top three bits of the code pick a run of 1 to 8
// bits, the low five bits shift it into place.
u32 ParseTypeBits(u8 type) {
    u32 runs[8] = {1, 3, 7, 0xf, 0x1f, 0x3f, 0x7f, 0xff};
    return runs[(type & 0xe0) >> 5] << (type & 0x1f);
}
