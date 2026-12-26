#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ui_element.h"

// rect_obj_5: functions UIStatic_advance (0x020b8004), UIPanel_init (0x020b8020) and UIPanel_initCopy
// (0x020b804c), all matching. UIStatic_seek (0x020b7fec) is parked in scratch/agentF/nonmatching.
// uiPanelVtable is the vtable of UIPanel.

extern u8 uiPanelVtable[];

extern "C" void UIElement_init(UIElement *self);
extern "C" void ResPlayerPool_advance(void *arg, s32 value, s32 scale);

// UIStatic_advance(self, arg) (0x020b8004, provisional name): ResPlayerPool_advance(arg, field at +0x14, 0x1000)
extern "C" void UIStatic_advance(UIStatic *self, void *arg);
void UIStatic_advance(UIStatic *self, void *arg) {
    ResPlayerPool_advance(arg, self->cellSlot, 0x1000);
}

// UIPanel_init(self) (0x020b8020, provisional name): UIElement_init with the vtable uiPanelVtable, the field at +0x14
// and the halfword at +0x18 cleared. Returns self.
extern "C" void *UIPanel_init(UIPanel *self);
void *UIPanel_init(UIPanel *self) {
    UIElement_init(self);
    *(void **)self = uiPanelVtable;
    self->children = 0;
    self->childCount = 0;
    return self;
}

// UIPanel_initCopy(self) (0x020b804c, provisional name): the same code as UIPanel_init (a second copy)
extern "C" void *UIPanel_initCopy(UIPanel *self);
void *UIPanel_initCopy(UIPanel *self) {
    UIElement_init(self);
    *(void **)self = uiPanelVtable;
    self->children = 0;
    self->childCount = 0;
    return self;
}
