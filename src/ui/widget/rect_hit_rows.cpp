#include "types.h"
#include "engine/functions.h"
#include "ui/widget/rect_list.h"

typedef struct RectHitRows {
    /* 00 */ u8 unk_00[0x14];
    /* 14 */ void **items;
    /* 18 */ u8 unk_18[0x0c];
    /* 24 */ u16 count;
} RectHitRows;

extern "C" s32 func_020b9d58(const RectHitRows *self, s16 *pos);

// func_020b9d58(self, pos) (0x020b9d58): index of the first of the object's count + 5 items that RectObj_hitTest accepts at
// pos, or -1 when none does. Same loop as RectObjList_findHit. The const self matters for the order of the items load.
s32 func_020b9d58(const RectHitRows *self, s16 *pos) {
    s16 point[2];
    s16 i;

    for (i = 0; i < (u16)((u16)(self->count + 1) + 4); i++) {
        point[0] = pos[0];
        point[1] = pos[1];
        if (RectObj_hitTest(self->items[i], point) != FALSE) {
            return i;
        }
    }
    return -1;
}
