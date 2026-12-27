#include "engine/functions.h"
#include "global.h"
#include "engine/bitstream.h"
#include "knife/message/knife_canvas.h"

// BitStream_ReadBits (provisional name): reads bits from the stream record. The record holds the byte cursor at +0, the
// signed count of unread bits in the current byte at +4 and the current byte at +5. When fewer bits are left the next byte is
// loaded and the rest is read recursively. The result is masked to the requested bits.
u32 BitStream_ReadBits(u8 *selfv, s32 bits) {
    NNSiG2dBitReader *self = (NNSiG2dBitReader *)selfv;
    s32 avail;
    u32 cur;
    u32 value;
    s32 need;
    u8 *cursor;

    avail = self->bitsLeft;
    cur = self->bitBuf;
    if (avail < bits) {
        need = bits - avail;
        cursor = self->ptr;
        self->ptr = cursor + 1;
        self->bitBuf = *cursor;
        self->bitsLeft = 8;
        value = BitStream_ReadBits((u8 *)self, need) | (cur << need);
    } else {
        value = cur >> (avail - bits);
        self->bitsLeft = (s8)(avail - bits);
    }
    return value & (0xff >> (8 - bits));
}
