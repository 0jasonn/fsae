#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ui_element.h"

// ctrl_state: function ManualTocPanel_updateOffsetTarget (0x020bb85c), provisional name.

// ManualTocPanel_updateOffsetTarget(self) (0x020bb85c, provisional name): state 0 sets the value -0x60, state 1 sets 0 and state 2 sets
// -0x30; other states leave it unchanged
extern "C" void ManualTocPanel_updateOffsetTarget(ManualTocPanel *self);
void ManualTocPanel_updateOffsetTarget(ManualTocPanel *self) {
    switch (self->mode) {
    case 0:
        self->offsetTarget = -0x60;
        break;
    case 1:
        self->offsetTarget = 0;
        break;
    case 2:
        self->offsetTarget = -0x30;
        break;
    }
}
