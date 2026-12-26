#include "types.h"
#include "ui/widget/rect_list.h"
#include "engine/functions.h"
#include "ui/widget/menu.h"
#include "ui/widget/ctrl_select.h"
#include "ui/widget/ctrl_touch.h"
#include "ui/widget/ctrl_flags.h"
#include "ui/widget/slider.h"

// ManualTocPanel_handleInput (0x020ba9a4, provisional name): input handling of the list control. A touch on the list, the two sliders and their
// buttons are tried in turn; the event tells what was chosen. Returns nonzero when the input was used.
#pragma opt_dead_assignments off
s32 ManualTocPanel_handleInput(void *obj, MenuEvent *event, MenuInput *input) {
    ManualTocPanel *self = (ManualTocPanel *)obj;
    SliderEvent events[2];
    MenuEvent touch;
    s16 pos[2];
    s32 handled;
    s32 i;

    event->kind = 0;
    event->value = 0;
    if (self->bits.hidden || ManualTocPanel_isMoving(self) != 0) {
        return 0;
    }
    events[0].select = 0;
    events[0].cancel = 0;
    events[0].back = 0;
    events[1].select = 0;
    events[1].cancel = 0;
    events[1].back = 0;
    handled = ManualTocPanel_handleTouch(self, &touch, input);
    if (handled != 0) {
        event->kind = touch.kind;
        event->value = touch.value;
    } else {
        for (i = 0; i < 2; i++) {
            if (ItemsPanel_handleInput((&self->chapters)[i], &events[i], input)) {
                handled = 1;
                if (events[i].moved) {
                    Menu_AcquirePoolEntry(self->soundPool, events[i].wrapped ? 0 : 5, 0x80);
                }
            }
        }
        if (handled != 0) {
            if (events[0].select) {
                ManualTocPanel_moveCursor(self, 1);
                Menu_AcquirePoolEntry(self->soundPool, 3, 0x80);
            } else if (events[1].select) {
                ManualTocPanel_drawSubPages(self);
                Menu_AcquirePoolEntry(self->soundPool, 3, 0x80);
            } else if (events[0].cancel) {
                ManualTocPanel_setGuideShown(self, 0);
                ManualTocPanel_moveCursor(self, 0);
                ManualTocPanel_setupSubPages(self);
                ManualTocPanel_updatePrevNext(self);
                event->kind = 4;
                Menu_AcquirePoolEntry(self->soundPool, 2, 0x80);
            } else if (events[1].cancel) {
                ManualTocPanel_setGuideShown(self, 0);
                ManualTocPanel_updatePrevNext(self);
                event->kind = 5;
                Menu_AcquirePoolEntry(self->soundPool, 2, 0x80);
            } else if (events[0].back) {
                TocChapter *item;
                ManualTocPanel_setGuideShown(self, 0);
                item = &self->itemList->items[self->chapters->selectedIndex];
                if (item->count != 0) {
                    ManualTocPanel_moveCursor(self, 0);
                    s32 status = TocChapter_getFirstSubPage(item);
                    if (status != self->subPages->selectedIndex) {
                        ManualTocPanel_setupSubPages(self);
                        ManualTocPanel_updatePrevNext(self);
                        event->kind = 4;
                        Menu_AcquirePoolEntry(self->soundPool, 2, 0x80);
                    }
                } else {
                    Menu_AcquirePoolEntry(self->soundPool, 1, 0x80);
                }
            } else if (events[1].back) {
                Menu_AcquirePoolEntry(self->soundPool, 1, 0x80);
            }
        } else {
            if (input->pressed || input->released) {
                s16 x = input->x;
                s16 y = input->y;
                pos[0] = x;
                pos[1] = y;
                if (UIElement_hitTest(&self->openPanel, pos)) {
                    handled = 1;
                }
            }
        }
    }
    return handled;
}
#pragma opt_dead_assignments reset
