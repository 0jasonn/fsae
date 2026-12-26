#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/uiobj_create.h"
#include "ui/widget/ui_element.h"

extern u8 manualTocPanelVtable[];   // vtable of the object

static inline void ResetItemSlots(CtrlPos16 *slot, CtrlPos16 *end, u8 *flags, s32 value) {
    do {
        slot->y = value;
        slot->x = value;
    } while (++slot < end);
    flags[0] = value;
    flags[1] = value;
    flags[2] = value;
}

// ManualTocPanel_init(self) (0x020ba004): constructor. Sets the vtable, initialises the base and the two sub-objects, and
// clears the work fields. Returns self
#pragma opt_dead_assignments off
void *ManualTocPanel_init(void *selfv) {
    ManualTocPanel *self = (ManualTocPanel *)selfv;
    s32 i;
    s32 none;

    UIElement_init(self);
    *(void **)self = manualTocPanelVtable;
    self->itemList = 0;
    self->objPool = 0;
    self->soundPool = 0;
    UIPanel_initCopy(&self->openPanel);
    UIPanel_initCopy(&self->closedPanel);
    none = -1;
    self->sideTargetX = 0x89;
    self->mode = 2;
    self->offsetTarget = -0x30;
    self->sliderList = 0;
    self->cursor = 0;
    self->showListButton = 0;
    self->showSubListButton = 0;
    self->scrollButtons = 0;
    self->pressedButton = none;
    ResetItemSlots(self->bgOffset, self->bgOffset + 3, &self->isGuideShown, 0);
    for (i = 0; i < 2; i++) {
        (&self->chapters)[i] = 0;
    }
    for (i = 0; i < 9; i++) {
        (&self->guideButton)[i] = 0;
    }
    return self;
}
#pragma opt_dead_assignments reset
