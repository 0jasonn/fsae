#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/record_cursor.h"

// Work block: a top pointer at +0x14, a base at +0x18, sixteen slots from +0x1c, an offset at +0x60, a mask halfword at
// +0x68 and a flag byte at +0x6a.
// Slot_RestoreFromStack(self) (0x0200c93c): with the stack words that end at base + offset (16 bytes less when flag is
// set), walks down from the top and stores each word into the slot selected by its bit in mask, from slot 15 down. Then
// top becomes base + offset. Returns the word at +0x54.
u32 Slot_RestoreFromStack(RecordCursor *self, RangeLookup *lookup) {
    u32 offset;
    u32 *stackWord;
    s32 i;

    offset = self->value1;
    stackWord = (u32 *)(self->base + offset - (self->flag6a != 0 ? 0x10 : 0));
    for (i = 15; i >= 0; i--) {
        if (self->mask & (1 << i)) {
            stackWord--;
            self->slots[i] = *stackWord;
        }
    }
    self->top = self->base + offset;
    return self->slots[14];
}
