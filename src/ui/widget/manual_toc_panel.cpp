#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ctrl_release_api.h"
#include "ui/widget/ui_element.h"
#include "ui/widget/ctrl_select.h"
#include "ui/widget/tilebuf.h"
#include "ui/widget/rect_list.h"
#include "ui/widget/menu.h"
#include "ui/widget/ctrl_touch.h"
#include "ui/widget/ctrl_flags.h"
#include "ui/widget/slider.h"
#include "ui/widget/rect_slot3_api.h"
#include "ui/widget/slider_ctrl_api.h"
#include "ui/widget/slider_index_api.h"
#include "ui/widget/ctrl_scroll.h"
#include "ui/widget/menu_scroll.h"
#include "ui/widget/ctrl_items.h"
#include "ui/widget/ctrl_draw.h"
#include "ui/widget/rect_slot_api.h"
#include "ui/widget/menu_pool.h"
#include "ui/widget/rect_links.h"

// ManualTocPanel of the manual viewer's widget library (ui/widget/ui_element.h): the table of contents, with the list
// of chapters, the list of the pages of the selected chapter and the buttons beside them.

extern "C" void UIElement_release(void *self, s32 arg);

// ManualTocPanel_release(self, arg) (0x020ba80c, provisional name): calls the first virtual of subobject A (+0x3c) and
// of subobject B (+0x20) with arg, then UIElement_release(self, arg)
void ManualTocPanel_release(void *selfv, s32 arg) {
    ManualTocPanel *self = (ManualTocPanel *)selfv;
    ((UIElement *)&self->closedPanel)->release((void *)arg);
    ((UIElement *)&self->openPanel)->release((void *)arg);
    UIElement_release(self, arg);
}

// Unless hidden, places the panel at pos plus its own offset, updates its two button panels there and sets the
// background scroll offsets from where the panels and the chapter list are.
void ManualTocPanel_update(ManualTocPanel *self, s32 arg, const s16 *pos) {
    if (self->bits.hidden) return;
    s16 px = pos[0];
    s16 ox = self->offsetX;
    s16 py = pos[1];
    s16 oy = self->offsetY;
    self->screenX = px + ox;
    self->screenY = py + oy;
    Point p1;
    p1.x = self->screenX;
    p1.y = self->screenY;
    ((UIElement *)&self->openPanel)->update((void *)arg, (const CtrlPos16 *)&p1);
    Point p2;
    p2.x = self->screenX;
    p2.y = self->screenY;
    ((UIElement *)&self->closedPanel)->update((void *)arg, (const CtrlPos16 *)&p2);
    s16 y = self->openPanel.screenY - self->screenY;
    self->bgOffset[0].y = y;
    self->bgOffset[2].y = y;
    s16 sy = self->chapters->screenY - self->screenY;
    s16 sx = self->chapters->screenX - self->screenX;
    if (self->mode == 2) {
        self->bgOffset[1].x = 0x40;
        self->bgOffset[1].y = sy + 0x24;
    } else {
        self->bgOffset[1].x = sx;
        self->bgOffset[1].y = sy + 0x24;
    }
}

extern "C" void ManualTocPanel_selectChapter(void *self, s32 value);

// ManualTocPanel_setChapters(self, list) (0x020ba948, provisional name): stores list at +0x14, sets up slider A for its count, then
// resets slider A to index 0 and calls ManualTocPanel_moveCursor when the list is not empty, otherwise calls ManualTocPanel_setupSubPages; finally
// calls ManualTocPanel_updatePrevNext
void ManualTocPanel_setChapters(ManualTocPanel *self, TocChapterList *list) {
    self->itemList = list;
    ItemsPanel_setItemCount(self->chapters, list->count);
    ManualTocPanel_drawChapters(self);
    if (self->itemList->count != 0) {
        ManualTocPanel_selectChapter(self, 0);
        ManualTocPanel_moveCursor(self, 1);
    } else {
        ManualTocPanel_setupSubPages(self);
    }
    ManualTocPanel_updatePrevNext(self);
}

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

// ManualTocPanel_getSelectedChapter(self) (0x020bac20, provisional name): the index of the slider at +0x5c
extern "C" s32 ManualTocPanel_getSelectedChapter(void *selfv);
s32 ManualTocPanel_getSelectedChapter(void *selfv) {
    ManualTocPanel *self = (ManualTocPanel *)selfv;
    return self->chapters->selectedIndex;
}

// ManualTocPanel_selectChapter(self, value) (0x020bac2c, provisional name): sets the index of the slider at +0x5c, and when it
// changed, its position, then calls ManualTocPanel_setupSubPages
extern "C" void ManualTocPanel_selectChapter(void *selfv, s32 value);
void ManualTocPanel_selectChapter(void *selfv, s32 value) {
    ManualTocPanel *self = (ManualTocPanel *)selfv;
    if (ItemsPanel_select(self->chapters, value) != 0) {
        ItemsPanel_showSelected(self->chapters);
        ManualTocPanel_setupSubPages(self);
    }
}

// ManualTocPanel_getSelectedSubPage(self) (0x020bac58, provisional name): the index of the slider at +0x60
extern "C" s32 ManualTocPanel_getSelectedSubPage(void *selfv);
s32 ManualTocPanel_getSelectedSubPage(void *selfv) {
    ManualTocPanel *self = (ManualTocPanel *)selfv;
    return self->subPages->selectedIndex;
}

// ManualTocPanel_selectSubPage(self, value) (0x020bac64, provisional name): sets the index of the slider at +0x60; when it
// changed and its position was set, calls ManualTocPanel_drawSubPages
extern "C" void ManualTocPanel_selectSubPage(void *selfv, s32 value);
void ManualTocPanel_selectSubPage(void *selfv, s32 value) {
    ManualTocPanel *self = (ManualTocPanel *)selfv;
    if (ItemsPanel_select(self->subPages, value) != 0) {
        if (ItemsPanel_showSelected(self->subPages) != 0) {
            ManualTocPanel_drawSubPages(self);
        }
    }
}

// ManualTocPanel_setListOpen(self, value) (0x020bac98, provisional name): stores the low byte of value in the flag at +0xad,
// then calls ManualButton_setUseAltCell with the pointer at +0x6c and 1 when that byte is zero, otherwise 0
void ManualTocPanel_setListOpen(void *selfv, s32 value) {
    ManualTocPanel *self = (ManualTocPanel *)selfv;
    self->isListOpen = (u8)value;
    ManualButton_setUseAltCell(self->listButton, ((value & 0xff) == 0) ? 1 : 0);
}

// ManualTocPanel_animate(self) (0x020bacb8, provisional name): per-frame animation of a table of contents. Panel A slides in or out
// (y moves by 0x20 towards 0x96 while opening is clear, towards 0 while it is set), panel B follows it mirrored, the side
// pane eases towards sideTargetX (by at most 0x20 a frame) and drags the list pane with it, the vertical offset eases
// towards its target, and the cursor/side pane get the selected flag when the list slider has settled. Finally the four
// countdown lists tick.
void ManualTocPanel_animate(ManualTocPanel *self) {
    CtrlPos16 posOpen;
    CtrlPos16 posClose;
    CtrlPos16 posB;
    CtrlPos16 posSide;
    CtrlPos16 posList;
    UIElement *panelA = &self->openPanel;
    UIElement *panelB = &self->closedPanel;
    s16 mainCoord;
    s16 auxCoord;
    s32 dir;
    s16 step;
    s32 diff;
    s32 flag;

    auxCoord = panelA->offsetX;
    mainCoord = panelA->offsetY;
    if (self->isListOpen) {
        if (mainCoord > 0) {
            diff = mainCoord - 0x20;
            if (diff < 0) {
                diff = 0;
            }
            mainCoord = (s16)diff;
            posOpen.x = auxCoord;
            posOpen.y = mainCoord;
            panelA->setOffset(&posOpen);
        }
    } else if (mainCoord < 0x96) {
        mainCoord = (s16)(mainCoord + 0x20);
        if (mainCoord > 0x96) {
            mainCoord = 0x96;
        }
        posClose.x = auxCoord;
        posClose.y = mainCoord;
        panelA->setOffset(&posClose);
    }
    posB.x = panelB->offsetX;
    posB.y = 0xec - mainCoord;
    panelB->setOffset(&posB);

    mainCoord = self->subPages->offsetX;
    s16 sideY = self->subPages->offsetY;
    if (mainCoord != self->sideTargetX) {
        dir = mainCoord > self->sideTargetX;
        diff = self->sideTargetX - mainCoord;
        if (diff < 0) {
            diff = -diff;
        }
        step = diff;
        if (step > 0x20) {
            step = 0x20;
        }
        if (dir) {
            step = -step;
        }
        mainCoord += step;
        posSide.y = sideY;
        posSide.x = mainCoord;
        self->subPages->setOffset(&posSide);
        diff = mainCoord - 0x89;
        posList.y = self->chapters->offsetY;
        if (diff > 0) {
            diff = 0;
        }
        posList.x = diff;
        self->chapters->setOffset(&posList);
        if (mainCoord == self->sideTargetX) {
            ManualTocPanel_updateOffsetTarget(self);
        }
    }
    if (self->offsetTarget != self->bgOffset[0].x) {
        dir = self->bgOffset[0].x > self->offsetTarget;
        diff = self->offsetTarget - self->bgOffset[0].x;
        if (diff < 0) {
            diff = -diff;
        }
        step = diff;
        if (step > 0x20) {
            step = 0x20;
        }
        if (dir) {
            step = -step;
        }
        self->bgOffset[0].x += step;
    }
    if (ItemsPanel_stepScroll(self->chapters, ManualTocPanel_getChapterRow, self->itemList) && self->hasSubPages) {
        flag = 1;
        if (self->chapters->scrollY != self->chapters->scrollTargetY) {
            flag = 0;
        }
        self->cursor->setEnabled(flag);
        self->subPages->setEnabled(flag);
    }
    ObjButton_countDown(self->closeButton);
    ObjButton_countDown(self->listButton);
    ObjButton_countDown(self->prevButton);
    ObjButton_countDown(self->nextButton);
}

// ManualTocPanel_applyBgOffsets (0x020baef4): sets the layer bits of DISPCNT from the object flag, then the scroll
// registers of BG0, BG1 and BG2 (9-bit x/y for BG0 and BG1, x 8-bit for BG2) from the object's scroll values.
void ManualTocPanel_applyBgOffsets(ManualTocPanel *self) {
    u32 layers = (*(u32 *)0x04000000 & 0x1f00) >> 8;
    u32 bits;
    if (self->bits.hidden == 0) {
        bits = layers | 7;
    } else {
        bits = layers & ~7;
    }
    *(volatile u32 *)0x04000000 = (*(volatile u32 *)0x04000000 & ~0x1f00) | (bits << 8);
    *(u32 *)0x04000010 = ((0x200 - self->bgOffset[0].x) & 0x1ff) | ((((u32)(0x200 - self->bgOffset[0].y) << 23) >> 7) & 0x1ff0000);
    *(u32 *)0x04000014 = ((0x200 - self->bgOffset[1].x) & 0x1ff) | ((((u32)(0x200 - self->bgOffset[1].y) << 23) >> 7) & 0x1ff0000);
    *(u32 *)0x04000018 = ((0x100 - self->bgOffset[2].x) & 0xff) | ((((u32)(0x200 - self->bgOffset[2].y) << 23) >> 7) & 0x1ff0000);
}

// ManualTocPanel_drawChapters (0x020bafb4): builds the visible entries of the item list (from the slider's first index,
// at most visible + 1 of them, each with its first child or ctrlEmptyItemText and a flag) and refreshes slider A with them.
void ManualTocPanel_drawChapters(void *self) {
    CtrlItemEntry entries[7];
    s32 i;
    u16 n;
    s32 first;
    ItemsPanel *slider;
    TocChapter *item;

    n = 0;
    first = 0;
    if (((ManualTocPanel *)self)->itemList->count != 0) {
        slider = ((ManualTocPanel *)self)->chapters;
        first = slider->firstItem;
        u16 vis = slider->rowCount;
        u16 limit = (u16)(vis + 1);
        u16 remain = (u16)(((ManualTocPanel *)self)->itemList->count - first);
        n = limit;
        if (remain <= limit) {
            n = remain;
        }
    }
    for (i = 0; i < n; i++) {
        item = &((ManualTocPanel *)self)->itemList->items[first + i];
        entries[i].obj = item->title;
        if (*(u16 *)entries[i].obj == 0) {
            entries[i].obj = ctrlEmptyItemText;
        }
        entries[i].flag = (item->count != 0) ? 1 : 0;
    }
    ItemsPanel_drawChapterRows(((ManualTocPanel *)self)->chapters, entries, n, first);
}

static inline u16 MinU16(u16 a, u16 b) {
    return a > b ? b : a;
}

// ManualTocPanel_drawSubPages(self) (0x020bb080, provisional name): collects the visible items of the selected page and draws them into the list pane's rows
void ManualTocPanel_drawSubPages(void *self) {
    ManualTocPanel *obj = (ManualTocPanel *)self;
    CtrlItemEntry rows[7];
    s32 count = 0;
    s16 start = 0;
    TocChapter *items = NULL;
    s32 index = obj->chapters->selectedIndex;
    s32 i;

    if (index != -1) {
        ItemsPanel *panel = obj->subPages;
        items = &obj->itemList->items[(s16)index];
        start = panel->firstItem;
        count = MinU16(items->count - start, panel->rowCount + 1);
    }
    for (i = 0; i < count; i++) {
        rows[i].obj = (void *)items->subTitles[start + i];
        if (*(const u16 *)rows[i].obj == 0) {
            rows[i].obj = ctrlEmptyItemText;
        }
        rows[i].flag = 0;
    }
    ItemsPanel_drawSubPageRows(obj->subPages, rows, count, start);
}

// Refresh the second slider after the first slider's selected item changes.
void ManualTocPanel_setupSubPages(void *selfv) {
    ManualTocPanel *self = (ManualTocPanel *)selfv;
    s32 count = 0;
    s32 reset = 0;
    s16 index = self->chapters->selectedIndex;

    if (index != -1) {
        TocChapter *item = self->itemList->items + index;
        count = item->count;
        if (count && !item->pageName) {
            reset = 1;
        }
    }
    ItemsPanel_setItemCount(self->subPages, count);
    ManualTocPanel_drawSubPages(self);
    if (reset) {
        ManualTocPanel_selectSubPage(self, 0);
    }
}

// ManualTocPanel_enablePrevNext(self, a, b) (0x020bb1bc, provisional name): bit 1 of the flags of child A is set when a is zero,
// and bit 1 of the flags of child B is set when b is zero (the other bits are kept)
void ManualTocPanel_enablePrevNext(ManualTocPanel *self, s32 a, s32 b) {
    ManualButton *child;

    child = self->prevButton;
    child->bits.disabled = (a == 0);
    child = self->nextButton;
    child->bits.disabled = (b == 0);
}

// Enables the previous and next buttons according to whether a page exists before or after the selected one.
void ManualTocPanel_updatePrevNext(void *ptr) {
    ManualTocPanel *self = (ManualTocPanel *)ptr;
    s32 flag = 0, flagFirst = 0;
    s32 index = self->chapters->selectedIndex;
    if (index >= 0) {
        TocChapterList *list = self->itemList;
        s32 indexB = self->subPages->selectedIndex;
        TocChapter *item = &list->items[index];
        if ((index + 1 < list->count) || (indexB + 1 < item->count)) {
            flag = 1;
        }
        flagFirst = flag;
        if (index > 0 || indexB > TocChapter_getFirstSubPage(item)) {
            flag = 1;
        } else {
            flag = 0;
        }
    }
    ManualTocPanel_enablePrevNext(self, flag, flagFirst);
}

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

static inline TocChapter *Ctrl_itemAt(ManualTocPanel *self, s16 index) {
    return &self->itemList->items[index];
}

#pragma opt_common_subs off

// ManualTocPanel_selectPrev (0x020bb450, provisional name): the counterpart of ManualTocPanel_selectNext. Returns 0 when the
// flag at +0xad is set or the list slider is before the first item. Otherwise it moves the second slider back inside
// the current item when that is possible, else it moves the list slider to the previous item (setting the second
// slider to its last entry and selecting it). It returns 5 when something moved (pool entry 2 is acquired and 10 is
// stored at +0x18 of the object at +0x70), otherwise 0 (pool entry 5 is acquired).
s32 ManualTocPanel_selectPrev(void *selfv) {
    ManualTocPanel *self = (ManualTocPanel *)selfv;
    TocChapter *item;
    TocChapter *prev;
    s32 result = 0;
    s32 index;
    s32 sliderBIndex;
    s16 prevIndex;

    if (self->isListOpen != 0) {
        return result;
    }
    index = self->chapters->selectedIndex;
    if (index >= 0) {
        item = self->itemList->items + index;
        sliderBIndex = self->subPages->selectedIndex;
        if (item->count == 0 || sliderBIndex == TocChapter_getFirstSubPage(item)) {
            if (index <= 0) {
                goto done;
            }
            prevIndex = (s16)(index - 1);
            ManualTocPanel_selectChapter(self, prevIndex);
            prev = Ctrl_itemAt(self, prevIndex);
            if (prev->count != 0) {
                ManualTocPanel_selectSubPage(self, (s16)(prev->count - 1));
            }
            ManualTocPanel_moveCursor(self, 0);
        } else {
            ManualTocPanel_selectSubPage(self, (s16)(sliderBIndex - 1));
        }
        result = 5;
    }
done:
    if (result != 0) {
        ManualTocPanel_setGuideShown(self, 0);
        ManualTocPanel_updatePrevNext(self);
        self->prevButton->pressTimer = 10;
        Menu_AcquirePoolEntry(self->soundPool, 2, 0x80);
    } else {
        Menu_AcquirePoolEntry(self->soundPool, 5, 0x80);
    }
    return result;
}

#pragma opt_common_subs reset

// ManualTocPanel_selectNext moves the selection to the next item: first the second slider inside the current item, then
// the list slider to the next item.

// ManualTocPanel_selectNext(self) (0x020bb56c, provisional name): returns 0 when the flag at +0xad is set or nothing could
// move, 5 when the second slider moved, 4 when the list slider moved to the next item (and the item was selected).
// The pool entry 2 or 5 is then acquired, with 10 stored at +0x18 of the object at +0x74 when something moved.
s32 ManualTocPanel_selectNext(void *selfv) {
    ManualTocPanel *self = (ManualTocPanel *)selfv;
    TocChapter *item;
    s32 result = 0;
    s32 index;

    if (self->isListOpen != 0) {
        return result;
    }
    index = self->chapters->selectedIndex;
    if (index == -1 || (item = self->itemList->items + index)->count == 0 ||
        self->subPages->selectedIndex + 1 >= item->count) {
        if ((s32)self->itemList->count > (s16)(index + 1)) {
            ManualTocPanel_selectChapter(self, (s16)(index + 1));
            ManualTocPanel_moveCursor(self, 0);
            result = 4;
        }
    } else {
        ManualTocPanel_selectSubPage(self, (s16)(self->subPages->selectedIndex + 1));
        result = 5;
    }
    if (result != 0) {
        ManualTocPanel_setGuideShown(self, 0);
        ManualTocPanel_updatePrevNext(self);
        self->nextButton->pressTimer = 10;
        Menu_AcquirePoolEntry(self->soundPool, 2, 0x80);
    } else {
        Menu_AcquirePoolEntry(self->soundPool, 5, 0x80);
    }
    return result;
}

// ManualTocPanel_toggleGuide(self) (0x020bb660, provisional name): ManualTocPanel_setGuideShown with 1 when flagAc is zero (otherwise 0), then
// Menu_AcquirePoolEntry on the pointer at +0x1c with 2 and 0x80; returns flagAc
u8 ManualTocPanel_toggleGuide(ManualTocPanel *self) {
    ManualTocPanel_setGuideShown(self, self->isGuideShown == 0);
    Menu_AcquirePoolEntry(self->soundPool, 2, 0x80);
    return self->isGuideShown;
}

// ManualTocPanel_tryToggleGuide(self, out) (0x020bb698, provisional name): returns 0 when ManualTocPanel_isMoving (self, out) reports a change,
// otherwise stores the result of ManualTocPanel_toggleGuide at out and returns 1
s32 ManualTocPanel_tryToggleGuide(ManualTocPanel *self, u8 *out) {
    if (ManualTocPanel_isMoving(self) != 0) {
        return 0;
    }
    *out = ManualTocPanel_toggleGuide(self);
    return 1;
}

// ManualTocPanel_toggleList(self) (0x020bb6c8, provisional name): ManualTocPanel_setListOpen with 1 when flagAd is zero (otherwise 0),
// the halfword at +0x18 of the pointer at +0x6c set to 10, then Menu_AcquirePoolEntry on the pointer at +0x1c with 8 and 0x80;
// returns flagAd
u8 ManualTocPanel_toggleList(ManualTocPanel *self) {
    ManualTocPanel_setListOpen((void *)self, (self->isListOpen == 0) ? 1 : 0);
    self->listButton->pressTimer = 10;
    Menu_AcquirePoolEntry(self->soundPool, 8, 0x80);
    return self->isListOpen;
}

// ManualTocPanel_pressCloseButton(self) (0x020bb70c, provisional name): the halfword at +0x18 of the pointer at +0x68 set to 10, then
// Menu_AcquirePoolEntry on the pointer at +0x1c with 4 and 0x80
extern "C" void ManualTocPanel_pressCloseButton(void *selfv);
void ManualTocPanel_pressCloseButton(void *selfv) {
    ManualTocPanel *self = (ManualTocPanel *)selfv;
    self->closeButton->pressTimer = 10;
    Menu_AcquirePoolEntry(self->soundPool, 4, 0x80);
}

// ManualTocPanel_isMoving(self) (0x020bb730, provisional name): 0 when the halfword at +0x26 is in 1..0x95 and the flag is set,
// the halfword at +0x9a equals the one at +4 of the pointer at +0x60 (outside that range) and the two halfwords of the
// slider at +0x5c are equal; otherwise 1
s32 ManualTocPanel_isMoving(void *selfObj) {
    ManualTocPanel *self = (ManualTocPanel *)selfObj;
    s32 result = 1;
    s32 flag = 1;
    s32 inRange = 0;
    s16 pos = self->openPanel.offsetY;

    if (pos > 0) {
        if (pos < 0x96) {
            inRange = 1;
        }
    }
    if (inRange == 0) {
        if (self->sideTargetX == self->subPages->offsetX) {
            flag = 0;
        }
    }
    if (flag == 0) {
        if (self->chapters->scrollY == self->chapters->scrollTargetY) {
            result = 0;
        }
    }
    return result;
}

// Sets the list mode: 0 chapters with the sub page list opening, 1 sub page list in front, 2 no sub page list; plays a
// sound while the side list still has to move.
extern "C" void ManualTocPanel_setMode(void *ptr, u16 mode) {
    ManualTocPanel *self = (ManualTocPanel *)ptr;
    self->mode = mode;
    switch (mode) {
    case 0:
        self->sideTargetX = 0x89;
        self->showListButton->setEnabled(0);
        self->showSubListButton->setEnabled(1);
        break;
    case 2:
        self->sideTargetX = 0x89;
        self->showListButton->setEnabled(0);
        self->showSubListButton->setEnabled(0);
        break;
    case 1:
        self->sideTargetX = 0;
        self->showListButton->setEnabled(1);
        self->showSubListButton->setEnabled(0);
        break;
    }
    if (self->sideTargetX != self->subPages->offsetX)
        Menu_AcquirePoolEntry(self->soundPool, 3, 0x80);
    else
        ManualTocPanel_updateOffsetTarget(self);
}

// ManualTocPanel_updateOffsetTarget(self) (0x020bb85c, provisional name): state 0 sets the value -0x60, state 1 sets 0 and state 2 sets
// -0x30; other states leave it unchanged
extern "C" void ManualTocPanel_updateOffsetTarget(void *selfv);
void ManualTocPanel_updateOffsetTarget(void *selfv) {
    ManualTocPanel *self = (ManualTocPanel *)selfv;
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

// Called with flag 1 by ManualTocPanel_setChapters and with flag 0 by the list cursor code (ManualTocPanel_selectNext).

// ManualTocPanel_moveCursor(self, flag) (0x020bb898, provisional name): when the current index is inside the visible window
// and its item has children, moves the cursor view to that row and selects it. The mode is 1 when flag is 0 and 0 when
// it is not; with nothing selected it is 2. Then the cursor and the second slider get the selected flag and the mode is
// passed to ManualTocPanel_setMode.
void ManualTocPanel_moveCursor(void *selfv, s32 flag) {
    ManualTocPanel *self = (ManualTocPanel *)selfv;
    ItemsPanel *slider;
    TocChapter *item;
    s16 pos[2];
    s32 rel;
    u16 mode;
    s32 sel;
    s32 index;

    slider = self->chapters;
    index = slider->selectedIndex;
    sel = 0;
    mode = 2;
    self->hasSubPages = sel;
    if (index >= 0) {
        rel = index - slider->firstItem;
        if (rel >= 0 && rel < slider->rowCount) {
            item = self->itemList->items + index;
            if (item->count != 0) {
                pos[0] = self->cursor->offsetX;
                pos[1] = (s16)((rel + 1) * 0x17);
                self->cursor->setOffset((const CtrlPos16 *)pos);
                UIStatic_seek(self->cursor, self->objPool, sel);
                self->hasSubPages = 1;
                if (flag == 0) {
                    sel = 1;
                }
                mode = (u16)sel;
            }
        }
    }
    self->cursor->setEnabled(self->hasSubPages);
    self->subPages->setEnabled(self->hasSubPages);
    ManualTocPanel_setMode(self, mode);
}

// ManualTocPanel_setGuideShown(self, flag) (0x020bb980, provisional name): stores flag in self and in the record at +0x64, then
// with flag set, clears both items' selected-row flags and state bytes, and otherwise sets them.
void ManualTocPanel_setGuideShown(ManualTocPanel *self, u8 flag) {
    self->isGuideShown = flag;
    self->guideButton->selected = flag;
    if (self->isGuideShown) {
        ItemsPanel_markSelectedRow(self->chapters, 0);
        self->chapters->enabled = 0;
        ItemsPanel_markSelectedRow(self->subPages, 0);
        self->subPages->enabled = 0;
    } else {
        self->chapters->enabled = 1;
        ItemsPanel_markSelectedRow(self->chapters, 1);
        self->subPages->enabled = 1;
        ItemsPanel_markSelectedRow(self->subPages, 1);
    }
}
