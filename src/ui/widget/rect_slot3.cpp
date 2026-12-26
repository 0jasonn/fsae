#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/res_player_pool.h"
#include "ui/widget/rect_slot3_api.h"

// ManualButton_setUseAltCell(self, flag) (0x020bbb70, provisional name): stores the flag byte at +0x28
void ManualButton_setUseAltCell(void *self, s32 flag) {
    ((ManualButton *)self)->useAltCell = (u8)flag;
}

// PageHeaderPanel_init(self) (0x020bbb78, provisional name): UIStatic_init, the vtable pageHeaderPanelVtable and the word at +0x20
// cleared. Returns self.
extern "C" void *PageHeaderPanel_init(PageHeaderPanel *self);
void *PageHeaderPanel_init(PageHeaderPanel *self) {
    UIStatic_init(self);
    *(void **)self = pageHeaderPanelVtable;
    self->text = 0;
    return self;
}

// PageHeaderPanel_setup(self, owner, value) (0x020bbba0, provisional name): sets the geometry of self through
// UIStatic_setup with the position (0x80, 9), the size (0x100, 0x12) and the value of ResPlayerPool_add (owner, 0);
// stores value at +0x1c
void PageHeaderPanel_setup(PageHeaderPanel *self, void *owner, s32 value) {
    s16 pos[2];
    s16 size[2];
    s32 geomValue;

    size[0] = 0x100;
    size[1] = 0x12;
    pos[0] = 0x80;
    pos[1] = 9;
    geomValue = ResPlayerPool_add(owner, 0);
    UIStatic_setup(self, pos, size, geomValue);
    self->textSources = (void *)value;
}
