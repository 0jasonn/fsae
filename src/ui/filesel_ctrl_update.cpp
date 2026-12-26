#include "engine/functions.h"
#include "global.h"
#include "ui/fileselui.h"
#include "engine/screen_globals.h"

static inline UIObject *GetObj(FileSelUIViewCtrl *self, u8 index) {
    return &self->uiObjects[index];
}

// fileSelUIViewCtrl::update (0x020ad87c): runs the view's update, copies the positions of four entries and updates
// the entries
#pragma opt_common_subs off
void fileSelUIViewCtrl_update(FileSelUIViewCtrl *self) {
    u32 i;

    fileSelUIViewCtrl_clearOamCount(self);
    if (self->pendingFlag != 0) {
        ChangeSubTask(self->pendingFlag & 0x7f);
        self->pendingFlag = 0;
        return;
    }
    self->base.viewStack[self->base.stackIndex]->vfunc1();
    for (i = 0; i < 4; i++) {
        UIObject *o = GetObj(self, i + 0x36);
        *(s32 *)(((u8 *)&screenResources) + i * 8 + 0x3000 + 0xd8) = o->pos.x >> 12;
        *(s32 *)(((u8 *)&screenResources) + i * 8 + 0x3000 + 0xdc) = o->pos.y >> 12;
    }
    for (i = 0; i < self->uiObjectCount; i++) {
        UIObject_update(&self->uiObjects[i]);
    }
}
#pragma opt_common_subs reset
