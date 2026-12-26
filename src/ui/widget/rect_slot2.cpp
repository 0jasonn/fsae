#include "engine/functions.h"
#include "global.h"
#include "types.h"

// TODO(headers): this declaration of RectObjList_init differs from the shared one; see the header restructure report.
extern "C" void *RectObjList_init(void *self);

// rect_slot2: function RectSlot2_init (0x020bba00), provisional name.

extern u8 rectSlot2Vtable[];

// Record of the list family with the vtable rectSlot2Vtable: the two words at +0x20 and +0x24, the bytes at +0x28 and +0x29
typedef struct RectSlot2 {
    void *vtable;      // 0x00
    u8 unk_04[0x1c];
    s32 valueB;        // 0x20
    s32 index;        // 0x24
    u8 useB;         // 0x28
    u8 selected;         // 0x29
} RectSlot2;

// RectSlot2_init(self) (0x020bba00, provisional name): RectObjList_init, the vtable rectSlot2Vtable, the words -1 at +0x20
// and +0x24 and the bytes at +0x28 and +0x29 cleared. Returns self.
extern "C" void *RectSlot2_init(RectSlot2 *self);
void *RectSlot2_init(RectSlot2 *self) {
    RectObjList_init(self);
    self->vtable = rectSlot2Vtable;
    self->valueB = -1;
    self->index = -1;
    self->useB = 0;
    self->selected = 0;
    return self;
}
