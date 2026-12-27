#include "sdk/card/card.h"
#include "sdk/os/dc_cache.h"

// Makes the data cache safe for a card transfer into the range: flushes the whole cache when size reaches threshold,
// otherwise stores the shared end lines of an unaligned range and invalidates the range.
void CARDi_DCInvalidateSmart(void *address, u32 size, u32 threshold) {
    u32 offset;
    if (size >= threshold) {
        DC_FlushAll();
        return;
    }
    offset = (u32)address & 0x1f;
    if (offset != 0) {
        address = (void *)((u32)address - offset);
        DC_StoreRange(address, 0x20);
        DC_StoreRange((void *)((u32)address + size), 0x20);
        size += 0x20;
    }
    DC_InvalidateRange(address, size);
    DC_WaitWriteBufferEmpty();
}
