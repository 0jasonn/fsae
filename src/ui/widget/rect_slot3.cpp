#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/res_player_pool.h"
#include "ui/widget/rect_slot3_api.h"

// RectSlot2_setFlag(self, flag) (0x020bbb70, provisional name): stores the flag byte at +0x28
void RectSlot2_setFlag(void *self, s32 flag) {
    ((u8 *)self)[0x28] = (u8)flag;
}

// RectSlot3_init(self) (0x020bbb78, provisional name): RectObjLink_init, the vtable rectSlot3Vtable and the word at +0x20
// cleared. Returns self.
extern "C" void *RectSlot3_init(RectSlot3 *self);
void *RectSlot3_init(RectSlot3 *self) {
    RectObjLink_init(self);
    self->vtable = rectSlot3Vtable;
    self->text = 0;
    return self;
}

// RectSlot3_setGeometry(self, owner, value) (0x020bbba0, provisional name): sets the geometry of self through
// RectObjLink_setGeometry with the position (0x80, 9), the size (0x100, 0x12) and the value of ResPlayerPool_add (owner, 0);
// stores value at +0x1c
void RectSlot3_setGeometry(RectSlot3 *self, void *owner, s32 value) {
    s16 pos[2];
    s16 size[2];
    s32 geomValue;

    size[0] = 0x100;
    size[1] = 0x12;
    pos[0] = 0x80;
    pos[1] = 9;
    geomValue = ResPlayerPool_add(owner, 0);
    RectObjLink_setGeometry(self, pos, size, geomValue);
    ((s32 *)self)[0x1c / 4] = value;
}
