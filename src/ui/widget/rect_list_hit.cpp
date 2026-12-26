#include "types.h"
#include "ui/widget/ctrl_touch.h"
#include "ui/widget/menu.h"
#include "ui/widget/rect_flags.h"
#include "ui/widget/rect_list.h"

typedef struct RectHitItem {
    u8 unk_00[0x10];
    RectFlagBits flags;
} RectHitItem;

typedef struct RectHitList {
    void *vtable;
    u8 unk_04[0xc];
    RectFlagBits flags;
    RectHitItem **items;
    u16 count;
    s16 hitIndex;
} RectHitList;

// RectObjList_handleInput(obj, event, input) (0x020b8554, provisional name): tracks the pressed item. While the pen is down
// the event reports which of the two items it is on; the release clears the hit flag. Returns TRUE when it was handled.
s32 RectObjList_handleInput(void *obj, MenuEventB *event, const MenuInput *input) {
    RectHitList *self = (RectHitList *)obj;
    BOOL ret = FALSE;
    s32 index;

    if (self->flags.frozen) {
        return ret;
    }
    event->kind = 0;
    if (input->touching) {
        if (input->pressed) {
            s16 searchPos[2];
            searchPos[0] = input->x;
            searchPos[1] = input->y;
            index = RectObjList_findHit((void **)self->items, self->count, searchPos);
            if (index != -1) {
                ret = TRUE;
                if (!self->items[index]->flags.unk_bit1) {
                    self->hitIndex = index;
                }
            }
        }
        if (self->hitIndex != -1) {
            ret = TRUE;
            if (!self->items[self->hitIndex]->flags.unk_bit1) {
                s16 testPos[2];
                testPos[0] = input->x;
                testPos[1] = input->y;
                RectObj_updateHitFlag(self->items[self->hitIndex], testPos);
                if (self->items[self->hitIndex]->flags.hit) {
                    event->kind = 1;
                    event->a = (self->hitIndex == 1);
                    event->b = (self->hitIndex == 0);
                }
            }
        }
    } else {
        if (input->released && self->hitIndex != -1) {
            ((RectHitItem *)self->items[self->hitIndex])->flags.hit = FALSE;
            self->hitIndex = -1;
            ret = TRUE;
        }
    }
    return ret;
}
