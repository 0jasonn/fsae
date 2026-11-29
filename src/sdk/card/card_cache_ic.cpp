#include "sdk/card/card.h"
#include "sdk/os/dc_cache.h"

extern "C" void CARDi_ICInvalidateSmart(void *address, u32 size, u32 threshold) {
    if (size >= threshold) {
        IC_InvalidateAll();
    } else {
        IC_InvalidateRange(address, size);
    }
}
