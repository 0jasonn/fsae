#include "engine/functions.h"
#include "global.h"
#include "types.h"

// Functions in this file (module cg, original names from the debug build): SetCgColor (SetCgColor(unsigned long, unsigned long)),
// SetDataVBlank (SetDataVBlank(void const*, void*, unsigned long))

#include "engine/palette_buff.h"
#include "engine/pltt_upload_mask.h"

// SetCgColor (0x02029d0c): stores colour at index. With a colour adjust table, the colour is the OR of three table entries
// (5-bit fields 0..4, 5..9 and 10..14 of colour, the second and third table halves are offset by 0x20 and 0x40).
void SetCgColor(u32 index, u32 color) {
    const u16 *table;

    table = colorAdjustTable;
    if (table != NULL) {
        color = table[color & 0x1f] | table[((color & 0x3e0) >> 5) + 0x20] | table[((color & 0x7c00) >> 10) + 0x40];
    }
    mainPaletteBuffer[index] = color;
    plttUploadMainPendingMask |= 1 << (index >> 4);
}

// SetDataVBlank (0x02029d88): queues a VBlank transfer (source, destination, size) unless two are already queued.
void SetDataVBlank(const void *src, void *dst, u32 size) {
    u8 count;

    count = vblankCopyCount;
    if (count >= 2) {
        return;
    }
    vblankCopyQueue[count].source = src;
    vblankCopyQueue[count].dest = dst;
    vblankCopyQueue[count].size = size;
    vblankCopyCount = count + 1;
}
