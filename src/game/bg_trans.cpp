#include "engine/functions.h"
#include "engine/vblank_request.h"
#include "engine/pltt_upload_mask.h"
#include "engine/bg_buff.h"
#include "engine/palette_buff.h"
#include "game/ending.h"
#include "global.h"
#include "engine/display_state.h"

// Vertical blank hand-over: the background character transfer and the double buffer flip.


// bgTrans (0x02082d68): copies the pending character data of one BG entry to its VRAM block. The order of the
// local declarations matters for the match.
void bgTrans(void *bg) {
    static u16 bgScreenSizeTable[4] = {0x800, 0x1000, 0x1000, 0x2000}; // transfer sizes by BG size index
    DispBg *entry = (DispBg *)bg;
    u16 control = entry->cnt;
    u32 size = bgScreenSizeTable[(control >> 14) & 3];
    u32 vram = 0x6000000 + (((control >> 8) << 11) & 0xf800);
    u16 frames = entry->transRequest;
    if (frames != 0xffff) {
        entry->transRequest = frames - 1;
    }
    MIi_CpuCopyFast(entry->buffer, (void *)vram, size);
}

static inline u8 *getObjAttrBuffer(u8 bank) { return objAffineSet + (bank << 10); }
static inline u8 *getColorBuffer(u8 bank) { return mdmaQueue + (bank << 8); }

// Change_Buffer (0x02082dbc): waits until the last buffer was shown, flips the double buffer (OAM and palette halves),
// hands the pending requests to the vertical blank, copies the display state and marks the new buffer ready.
void Change_Buffer(void) {
    u8 bank;

    while (*(volatile u8 *)&frameReady != 0) {
    }
    bank = drawBufferIndex ^= 1;
    objOamWritePtr = (u32)(getObjAttrBuffer(bank) + 0xc0);
    mdmaQueueEnd = mdmaQueueWritePtr;
    mdmaQueueWritePtr = (u32)getColorBuffer(bank);
    plttUploadMainMask = plttUploadMainPendingMask;
    plttUploadFadedMask = plttUploadFadedPendingMask;
    plttUploadFadedPendingMask = 0;
    plttUploadMainPendingMask = 0;
    cgSubTransMask = cgSubTransPendingMask;
    cgSubTransPendingMask = 0;
    MIi_CpuCopy32(displayStatePtr, &displayStateLatched, 0x6c);
    displayStatePtr->bg[0].transRequest = displayStatePtr->bg[1].transRequest = displayStatePtr->bg[2].transRequest =
        displayStatePtr->bg[3].transRequest = 0;
    frameReady = 1;
}
