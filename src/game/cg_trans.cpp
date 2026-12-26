#include "engine/functions.h"

#include "engine/palette_buff.h"

// CgTrans (0x02029dd8): uploads the changed palette slots to the BG palette memory (16 colours per slot) and runs the
// queued transfers.
void CgTrans(void) {
    u16 *source;
    u16 *dest = (u16 *)0x05000000;
    u32 mask = plttUploadFadedMask;
    u32 size;
    u8 i;

    if (mask != 0) {
        source = fadedPaletteBuffer;
    } else {
        mask = plttUploadMainMask;
        source = mainPaletteBuffer;
    }
    if (mask != 0) {
        size = 0x20;
        do {
            if (mask & 1) {
                MIi_CpuCopyFast(source, dest, size);
            }
            source += 0x10;
            dest += 0x10;
            mask >>= 1;
        } while (mask != 0);
    }
    plttUploadMainMask = 0;
    plttUploadFadedMask = 0;
    for (i = 0; i < vblankCopyCount; i++) {
        MIi_CpuCopyFast(vblankCopyQueue[i].source, vblankCopyQueue[i].dest, vblankCopyQueue[i].size);
    }
    vblankCopyCount = 0;
}
