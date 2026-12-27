#include "engine/functions.h"
#include "global.h"
#include "knife/app/twl.h"

// Resource control, 0x02082c64 to 0x02082d68: ResourceCtrl runs the callback in twlState[0], calls bgTrans for
// each of the four BG entries that have a flag and a pointer set, then copies the buffer that is not current
// (objAffineSet) to VRAM 0x07000000 when its flag in oamTransferPending is set.

#include "engine/vblank_request.h"
extern u8 oamTransferPending[];
#include "engine/display_state.h"

// Display transfers: runs the resource callback, moves the BG buffers that ask for it and, when a transfer is pending,
// copies the finished OAM and affine buffers.
void ResourceCtrl(void) {
    void (*callback)(DISP_CTRL_ *);
    s32 other;

    callback = GetTwlState().resourceCallback;
    if (callback != 0) {
        callback(&displayStateLatched);
    }
    if (displayStateLatched.bg[0].transRequest != 0 && displayStateLatched.bg[0].buffer != 0) {
        bgTrans(&displayStateLatched.bg[0]);
    }
    if (displayStateLatched.bg[1].transRequest != 0 && displayStateLatched.bg[1].buffer != 0) {
        bgTrans(&displayStateLatched.bg[1]);
    }
    if (displayStateLatched.bg[2].transRequest != 0 && displayStateLatched.bg[2].buffer != 0) {
        bgTrans(&displayStateLatched.bg[2]);
    }
    if (displayStateLatched.bg[3].transRequest != 0 && displayStateLatched.bg[3].buffer != 0) {
        bgTrans(&displayStateLatched.bg[3]);
    }
    other = drawBufferIndex ^ 1;
    if (oamTransferPending[other] == 0) {
        return;
    }
    if ((displayStateLatched.displayFlags & 0x1000) == 0) {
        return;
    }
    MIi_CpuCopyFast(objAffineSet + (other << 10), (void *)0x7000000, 0x400);
    oamTransferPending[drawBufferIndex ^ 1] = 0;
}
