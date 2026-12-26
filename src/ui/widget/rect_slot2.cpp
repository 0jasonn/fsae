#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ui_element.h"

// TODO(headers): this declaration of ObjButton_init differs from the shared one; see the header restructure report.
extern "C" void *ObjButton_init(void *self);

// rect_slot2: function ManualButton_init (0x020bba00), provisional name.

extern u8 manualButtonVtable[];

// ManualButton_init(self) (0x020bba00, provisional name): ObjButton_init, the vtable manualButtonVtable, the words -1 at +0x20
// and +0x24 and the bytes at +0x28 and +0x29 cleared. Returns self.
extern "C" void *ManualButton_init(ManualButton *self);
void *ManualButton_init(ManualButton *self) {
    ObjButton_init(self);
    *(void **)self = manualButtonVtable;
    self->altCellSlot = -1;
    self->numberCellSlot = -1;
    self->useAltCell = 0;
    self->selected = 0;
    return self;
}
