#ifndef UI_WIDGET_RECT_OBJ_VIEW_H
#define UI_WIDGET_RECT_OBJ_VIEW_H

#include "ui/widget/rect_flags.h"

// RectObj record of rect_obj.cpp, with the field at +0x14 used by the RectObjLink classes (vtable rectObjLinkVtable, rectObjLink2Vtable)

#include "types.h"
#include "ui/widget/tilebuf.h"


typedef struct RectObjF {
    void *vtable;      // 0x00
    s16 offsetX;       // 0x04
    s16 offsetY;       // 0x06
    s16 sizeX;         // 0x08
    s16 sizeY;         // 0x0a
    s16 boundX;        // 0x0c
    s16 boundY;        // 0x0e
    u8 flags;          // 0x10: bit 0 freezes the bounds, bit 2 is the hit flag (RectObj_updateHitFlag)
    u8 unk_11[3];
    s32 slotIndex;        // 0x14
    u16 count;        // 0x18: RectObjLink2 only
} RectObjF;

extern "C" BOOL RectObj_updateBoundsCheck(RectObjF *self, const s16 *pos);

#endif
