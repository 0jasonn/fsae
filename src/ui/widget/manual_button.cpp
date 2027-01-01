#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/table_set_api.h"
#include "ui/widget/rectobj_link.h"
#include "ui/widget/ui_element.h"

// ManualButton of the manual viewer's widget library (ui/widget/ui_element.h): a button of the table of contents.

ManualButton::ManualButton() : altCellSlot(-1), numberCellSlot(-1), useAltCell(0), selected(0) {}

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

// Draws the button when it is on screen (0x020bba88): the cell with the number when there is one, then the button itself.
// Frame 0 is normal, 1 pressed or with the press timer running, 2 disabled and 3 selected.
void ManualButton::update(void *owner, CtrlPos16 *parentPos) {
    s16 localPos[2];
    s32 kind;
    s32 value;

    localPos[0] = parentPos->x;
    localPos[1] = parentPos->y;
    if (!UIElement_updateIsOnScreen(this, localPos)) {
        return;
    }
    kind = 0;
    if (pressTimer != 0) {
        kind = 1;
    } else if (!bits.disabled) {
        if (bits.pressed) {
            kind = 1;
        } else if (selected != 0) {
            kind = 3;
        }
    } else {
        kind = 2;
    }
    if (useAltCell != 0) {
        value = altCellSlot;
    } else {
        value = cellSlot;
    }
    if (numberCellSlot != -1) {
        ResPlayerPool_seek(*(u8 **)owner, numberCellSlot, kind);
        ResPlayerPool_draw(*(ResPlayerPool **)owner, numberCellSlot, screenX << 12, screenY << 12);
    }
    ResPlayerPool_seek(*(u8 **)owner, value, kind);
    ResPlayerPool_draw(*(ResPlayerPool **)owner, value, screenX << 12, screenY << 12);
}

// ManualButton_setUseAltCell(self, flag) (0x020bbb70, provisional name): stores the flag byte at +0x28
void ManualButton_setUseAltCell(void *self, s32 flag) {
    ((ManualButton *)self)->useAltCell = (u8)flag;
}
