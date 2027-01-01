#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/table_set_api.h"
#include "ui/widget/rectobj_link.h"
#include "ui/widget/ui_element.h"

// ManualButton of the manual viewer's widget library (ui/widget/ui_element.h): a button of the table of contents.

ManualButton::ManualButton() : altCellSlot(-1), numberCellSlot(-1), useAltCell(0), selected(0) {}

// Places the button and gives it its cell animations: its own, the one for useAltCell and the one of its number, -1 for none
// (0x020bba38, provisional name).
void ManualButton_setup(void *self, Point pos, Point size, s32 cellSlot, s32 altCellSlot, s32 numberCellSlot) {
    ObjButton_setup(self, pos, size, cellSlot);
    ((ManualButton *)self)->altCellSlot = altCellSlot;
    ((ManualButton *)self)->numberCellSlot = numberCellSlot;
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
