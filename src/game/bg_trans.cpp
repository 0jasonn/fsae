// ROUND 19 (T3): matched. Transfer size read through the u16 table with an indexed load; control, then size, vram, frames declared in that order (bf.py decl 0231).
#include "engine/functions.h"
#include "engine/vblank_request.h"
#include "engine/em2f_map_flag.h"
#include "engine/bg_buff.h"
#include "engine/palette_buff.h"
#include "game/ending.h"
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

static inline u8 *getObjAttrBuffer(u8 bank) { return objAffineSet + (bank << 10); }
static inline u8 *getColorBuffer(u8 bank) { return data_0212ccb0 + (bank << 8); }

// Change_Buffer (0x02082dbc): waits until the last buffer was shown, flips the double buffer (OAM and palette halves),
// hands the pending requests to the vertical blank, copies the display state and marks the new buffer ready.
void Change_Buffer(void) {
    u8 bank;

    while (*(volatile u8 *)&data_0212c4e0 != 0) {
    }
    bank = data_0212c4c8 ^= 1;
    data_0212c528 = (u32)(getObjAttrBuffer(bank) + 0xc0);
    data_0212c570 = data_0212c56c;
    data_0212c56c = (u32)getColorBuffer(bank);
    data_02134918 = em2f_mapFlag;
    data_02134904 = data_02134910;
    data_02134910 = 0;
    em2f_mapFlag = 0;
    data_02134928 = data_02134908;
    data_02134908 = 0;
    MIi_CpuCopy32(data_0212c568, &data_0212c6f0, 0x6c);
    data_0212c568->bg[0].transRequest = data_0212c568->bg[1].transRequest = data_0212c568->bg[2].transRequest =
        data_0212c568->bg[3].transRequest = 0;
    data_0212c4e0 = 1;
}
