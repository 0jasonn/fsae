#include "engine/functions.h"
#include "ui/widget/uiobj_create.h"
#include "engine/heap_vcall.h"
#include "global.h"
#include "types.h"
#include "ui/widget/rect_list.h"

// rect_list_2: functions ObjButton_init (0x020b826c), ObjButton_initCopy (0x020b829c) and ObjButton_setup (0x020b82cc),
// all matching.

extern "C" void UIElement_release(void *self, void *arg);
extern "C" BOOL UIElement_updateIsOnScreen(void *self, s16 *pos);
extern "C" void ResPlayerPool_seek(void *owner, void *value, s32 kind);
extern "C" void ResPlayerPool_draw(void *owner, void *value, s32 x, s32 y);

// ObjButton_init(self) (0x020b826c, provisional name): UIElement_init, the vtable objButtonVtable, the value -1 at
// +0x14 and a zero count. Returns self.
extern "C" void *ObjButton_init(ObjButton *self);
void *ObjButton_init(ObjButton *self) {
    UIElement_init(self);
    *(void **)self = objButtonVtable;
    self->cellSlot = -1;
    self->pressTimer = 0;
    return self;
}

// ObjButton_initCopy(self) (0x020b829c, provisional name): the same code as ObjButton_init
extern "C" void *ObjButton_initCopy(ObjButton *self);
void *ObjButton_initCopy(ObjButton *self) {
    UIElement_init(self);
    *(void **)self = objButtonVtable;
    self->cellSlot = -1;
    self->pressTimer = 0;
    return self;
}

// ObjButton_setup(self, pos, size, value) (0x020b82cc, provisional name): the same code as
// UIStatic_setup
extern "C" void ObjButton_setup(ObjButton *self, s16 *pos, s16 *size, s32 value);
void ObjButton_setup(ObjButton *self, s16 *pos, s16 *size, s32 value) {
    self->offsetX = pos[0];
    self->offsetY = pos[1];
    self->sizeX = size[0];
    self->sizeY = size[1];
    self->cellSlot = value;
}
