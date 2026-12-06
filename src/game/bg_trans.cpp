// ROUND 19 (T3): matched. Transfer size read through the u16 table with an indexed load; control, then size, vram, frames declared in that order (bf.py decl 0231).
#include "engine/functions.h"
#include "global.h"
#include "engine/display_state.h"

extern const u16 data_02117e64[4]; // transfer sizes by BG size index (rodata)

// bgTrans (0x02082d68): copies the pending character data of one BG entry to its VRAM block.
void bgTrans(void *bg) {
    DispBg *entry = (DispBg *)bg;
    u16 control = entry->cnt;
    u32 size = data_02117e64[(control >> 14) & 3];
    u32 vram = 0x6000000 + (((control >> 8) << 11) & 0xf800);
    u16 frames = entry->transRequest;
    if (frames != 0xffff) {
        entry->transRequest = frames - 1;
    }
    MIi_CpuCopyFast(entry->buffer, (void *)vram, size);
}
