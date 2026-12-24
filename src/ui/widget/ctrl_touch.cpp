#include "engine/functions.h"
#include "ui/widget/ctrl_touch.h"
#include "ui/widget/menu.h"
#include "ui/widget/rect_slot_api.h"

// Ctrl_handleTouch(self, result, touch) (0x020bb290, provisional name): stylus input of the list Ctrl. A fresh touch finds
// the button under the stylus (nine buttons) and presses it; while the stylus stays down the pressed button tracks the hit
// test; when it is released over the same button the button's action runs (the Ctrl's own handlers, or the mode change).
// Returns 1 when the input was consumed.
s32 Ctrl_handleTouch(CtrlTouchObj *self, CtrlTouchResult *result, const CtrlTouchState *touch) {
    s32 handled = 0;
    s32 hit;
    s32 button;
    s32 value = 0;
    s16 pos[2];
    s16 pos2[2];
    CtrlButtonObj *obj;

    result->action = 0;
    result->value = 0;
    if (touch->touching) {
        if (touch->pressed) {
            pos[0] = touch->x;
            pos[1] = touch->y;
            hit = RectObjList_findHit2((void **)self->buttons, 9, pos);
            if (hit != -1) {
                handled = 1;
                if (!self->buttons[hit]->flags.unk_bit1) {
                    self->pressedButton = hit;
                    Menu_AcquirePoolEntry(self->pool, 0, 0x80);
                } else if (hit < 5) {
                    Menu_AcquirePoolEntry(self->pool, 5, 0x80);
                }
            }
        }
        if (self->pressedButton != -1) {
            pos2[0] = touch->x;
            pos2[1] = touch->y;
            handled = 1;
            RectObj_updateHitFlag(self->buttons[self->pressedButton], pos2);
        }
    } else if (touch->released != 0 && self->pressedButton != -1) {
        button = self->pressedButton;
        self->pressedButton = -1;
        handled = 1;
        obj = self->buttons[button];
        // the const view makes the compiler load the flag byte again for the clear
        if (((const RectFlagBits *)&obj->flags)->hit) {
            obj->flags.hit = 0;
            switch (button) {
            case 0:
                result->action = 3;
                if (Ctrl_updateAc(self)) {
                    value = handled;
                }
                result->value = value;
                break;
            case 1:
                result->action = handled;
                Ctrl_setCounterA(self);
                break;
            case 2:
                result->action = 2;
                if (Ctrl_updateAd(self)) {
                    value = handled;
                }
                result->value = value;
                break;
            case 3:
                result->action = Ctrl_retreatSelection(self);
                break;
            case 4:
                result->action = Ctrl_advanceSelection(self);
                break;
            case 7:
                func_020bb788(self, 0);
                break;
            case 8:
                func_020bb788(self, 1);
                break;
            }
        }
    }
    return handled;
}
