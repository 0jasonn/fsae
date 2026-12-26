#include "engine/functions.h"
#include "ui/widget/ctrl_touch.h"
#include "ui/widget/menu.h"
#include "ui/widget/rect_slot_api.h"

// ManualTocPanel_handleTouch(self, result, touch) (0x020bb290, provisional name): stylus input of the table of contents. A fresh touch finds
// the button under the stylus (nine buttons) and presses it; while the stylus stays down the pressed button tracks the hit
// test; when it is released over the same button the button's action runs (the panel's own handlers, or the mode change).
// Returns 1 when the input was consumed.
s32 ManualTocPanel_handleTouch(ManualTocPanel *self, MenuEvent *result, const MenuInput *touch) {
    s32 handled = 0;
    s32 hit;
    s32 button;
    s32 value = 0;
    s16 pos[2];
    s16 pos2[2];
    ManualButton *obj;

    result->kind = 0;
    result->value = 0;
    if (touch->touching) {
        if (touch->pressed) {
            pos[0] = touch->x;
            pos[1] = touch->y;
            hit = ManualTocPanel_findHitButton((void **)&self->guideButton, 9, pos);
            if (hit != -1) {
                handled = 1;
                if (!(&self->guideButton)[hit]->bits.disabled) {
                    self->pressedButton = hit;
                    Menu_AcquirePoolEntry(self->soundPool, 0, 0x80);
                } else if (hit < 5) {
                    Menu_AcquirePoolEntry(self->soundPool, 5, 0x80);
                }
            }
        }
        if (self->pressedButton != -1) {
            pos2[0] = touch->x;
            pos2[1] = touch->y;
            handled = 1;
            UIElement_updatePressed((&self->guideButton)[self->pressedButton], pos2);
        }
    } else if (touch->released != 0 && self->pressedButton != -1) {
        button = self->pressedButton;
        self->pressedButton = -1;
        handled = 1;
        obj = (&self->guideButton)[button];
        // the const view makes the compiler load the flag byte again for the clear
        if (((const UIElementFlags *)&obj->bits)->pressed) {
            obj->bits.pressed = 0;
            switch (button) {
            case 0:
                result->kind = 3;
                if (ManualTocPanel_toggleGuide(self)) {
                    value = handled;
                }
                result->value = value;
                break;
            case 1:
                result->kind = handled;
                ManualTocPanel_pressCloseButton(self);
                break;
            case 2:
                result->kind = 2;
                if (ManualTocPanel_toggleList(self)) {
                    value = handled;
                }
                result->value = value;
                break;
            case 3:
                result->kind = ManualTocPanel_selectPrev(self);
                break;
            case 4:
                result->kind = ManualTocPanel_selectNext(self);
                break;
            case 7:
                ManualTocPanel_setMode(self, 0);
                break;
            case 8:
                ManualTocPanel_setMode(self, 1);
                break;
            }
        }
    }
    return handled;
}
