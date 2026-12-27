#include "sdk/card/card.h"
#include "sdk/os/dc_cache.h"

// Invalidates the instruction cache for the range, or all of it when size reaches threshold.
void CARDi_ICInvalidateSmart(void *address, u32 size, u32 threshold) {
    if (size >= threshold) {
        IC_InvalidateAll();
    } else {
        IC_InvalidateRange(address, size);
    }
}
