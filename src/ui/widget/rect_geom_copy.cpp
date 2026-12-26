#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/rect_geom_copy_api.h"
#include "ui/widget/ui_element.h"

// rect_geom_copy: function ManualButton_setup (0x020bba38), provisional name.

// ManualButton_setup(self, pos, size, value, a20, a24) (0x020bba38, provisional name): copies the size and the
// position (two halfwords each) into locals, calls ObjButton_setup with them and value, then stores a20 at +0x20
// and a24 at +0x24. The last two arguments are on the stack.
void ManualButton_setup(void *self, s16 *pos, s16 *size, s32 value, s32 a20, s32 a24) {
    s16 posCopy[2];
    s16 sizeCopy[2];

    sizeCopy[0] = size[0];
    sizeCopy[1] = size[1];
    posCopy[0] = pos[0];
    posCopy[1] = pos[1];
    ObjButton_setup(self, posCopy, sizeCopy, value);
    ((ManualButton *)self)->altCellSlot = a20;
    ((ManualButton *)self)->numberCellSlot = a24;
}
