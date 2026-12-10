#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/record_cursor.h"

// Record reader: src holds a pointer to a packed block whose first byte carries three flags (0x20, 0x40, 0x80). The
// second byte becomes the shifted 16-bit field at +0x68; func_0200b24c (Packed_readU32) reads the packed values that
// follow. The base value at +0x14 is copied to +0x18, or one of the alternates at +0x38 and +0x48 when the 0x40 flag
// is set (0x80 picks the first).
// Parses one record. The flags at +0x6a, +0x6b and +0x6c are the 0x20, 0x40 and 0x80 bits as 0 or 1.
void PackedRec_Parse(RecordCursor *self, RangeLookup *src) {
    const u8 *data;
    const u8 *p;
    u8 flags;

    data = src->data;
    flags = data[0];
    self->flag6b = (flags & 0x40) ? 1 : 0;
    self->flag6a = (flags & 0x20) ? 1 : 0;
    self->flag6c = (flags & 0x80) ? 1 : 0;
    self->mask = data[1] << 4;
    self->mask |= 0x4000;
    p = func_0200b24c(data + 2, &self->value1);
    if (flags & 0x40) {
        p = func_0200b24c(p, &self->value2);
    }
    if (flags & 0x40) {
        if (flags & 0x80) {
            self->base = self->slots[7];
        } else {
            self->base = self->slots[11];
        }
    } else {
        self->base = self->top;
    }
}
