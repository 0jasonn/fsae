#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/slot_group_api.h"

// slot_group: function Ctrl_isSlotGroup (0x020bc528), provisional name.

extern s32 GXi_DmaId;

// Ctrl_isSlotGroup() (0x020bc528, provisional name): reads the word GXi_DmaId. Returns 1 when it is 0..3, or 4..7
// (after subtracting 4), otherwise 0. The goto labels keep the branch shape of the original.
s32 Ctrl_isSlotGroup(void) {
    s32 v = GXi_DmaId;
    s32 t = -1;

    if ((u32)v <= 3) {
        t = v;
    }
    if ((u32)t <= 3) {
        return 1;
    }
    if ((u32)v <= 3) {
        goto set_neg;
    }
    if ((u32)v <= 7) {
        v = v - 4;
        goto done;
    }
set_neg:
    v = -1;
done:
    return ((u32)v <= 3) ? 1 : 0;
}
