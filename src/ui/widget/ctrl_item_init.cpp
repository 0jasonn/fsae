#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/uiobj_create.h"

extern u8 data_02126e88[];   // vtable of the object

typedef struct CtrlItemSlot {
    s16 x;
    s16 y;
} CtrlItemSlot;

// The object CtrlItem_create allocates (not the small CtrlItem record of ctrl_entry.cpp)
typedef struct CtrlItemObj {
    void *vtbl;                 // 0x00
    u8 unk_04[0x14 - 0x04];
    s32 itemList;                 // 0x14: cleared by CtrlItem_init
    s32 objPool;                 // 0x18: cleared
    s32 soundPool;                 // 0x1c: cleared
    u8 subA[0x3c - 0x20];       // 0x20: first sub-object, initialised by RectObjLink2_initCopy
    u8 subB[0x58 - 0x3c];       // 0x3c: second sub-object, initialised by RectObjLink2_initCopy
    s32 sliderList;                 // 0x58: cleared
    s32 sliders[2];              // 0x5c: cleared
    s32 buttons[9];              // 0x64..0x84: cleared
    s32 unk_88[4];              // 0x88..0x94: cleared
    s16 pressedButton;                 // 0x98: set to -1
    u16 sideTargetX;                 // 0x9a: set to 0x89
    u16 mode;                 // 0x9c: set to 2
    s16 offsetTarget;                 // 0x9e: set to -0x30
    CtrlItemSlot bgScroll[3];      // 0xa0: cleared
    u8 flags[3];                // 0xac: cleared
} CtrlItemObj;

static inline void ResetItemSlots(CtrlItemSlot *slot, CtrlItemSlot *end, u8 *flags, s32 value) {
    do {
        slot->y = value;
        slot->x = value;
    } while (++slot < end);
    flags[0] = value;
    flags[1] = value;
    flags[2] = value;
}

// CtrlItem_init(self) (0x020ba004): constructor. Sets the vtable, initialises the base and the two sub-objects, and
// clears the work fields. Returns self
#pragma opt_dead_assignments off
void *CtrlItem_init(void *selfv) {
    CtrlItemObj *self = (CtrlItemObj *)selfv;
    s32 i;
    s32 none;

    RectObj_init(self);
    self->vtbl = data_02126e88;
    self->itemList = 0;
    self->objPool = 0;
    self->soundPool = 0;
    RectObjLink2_initCopy(self->subA);
    RectObjLink2_initCopy(self->subB);
    none = -1;
    self->sideTargetX = 0x89;
    self->mode = 2;
    self->offsetTarget = -0x30;
    self->sliderList = 0;
    self->unk_88[0] = 0;
    self->unk_88[1] = 0;
    self->unk_88[2] = 0;
    self->unk_88[3] = 0;
    self->pressedButton = none;
    ResetItemSlots(self->bgScroll, self->bgScroll + 3, self->flags, 0);
    for (i = 0; i < 2; i++) {
        self->sliders[i] = 0;
    }
    for (i = 0; i < 9; i++) {
        self->buttons[i] = 0;
    }
    return self;
}
#pragma opt_dead_assignments reset
