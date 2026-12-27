#include "engine/functions.h"
#include "ui/widget/res_player_pool.h"
#include "global.h"
#include "types.h"
#include "ui/widget/slider.h"
#include "ui/widget/rect_create.h"
#include "ui/widget/rect_create_2.h"
#include "ui/widget/rect_list.h"
#include "ui/widget/rect_geom_copy_api.h"
#include "ui/widget/rect_links.h"
#include "engine/heap_vcall.h"
#include "ui/widget/ui_element.h"
#include "ui/widget/slider_index_api.h"
#include "ui/widget/menu.h"
#include "ui/widget/ctrl_items.h"
#include "knife/message/wstr_format.h"
#include "ui/widget/ctrl_draw.h"
#include "ui/widget/rect_slot3_api.h"
#include "ui/widget/ctrl_scroll.h"

// ItemsPanel of the manual viewer's widget library (ui/widget/ui_element.h): a list of rows that scrolls by whole pages,
// with the create helper of ManualButton, the row element.

// Spec record read by ItemsPanel_setup (the layout of a slider in the UI tables)
typedef struct SliderSpec {
    s16 x;             // 0x00: position of the slider
    s16 y;             // 0x02
    u16 ownerIndex;    // 0x04: cell index of the rows
    u16 valueIndex;    // 0x06: cell index of the second value (0xffff gives -1)
    u16 itemBase;      // 0x08: first cell index of the rows, one more for each row
    s16 itemX;         // 0x0a
    s16 itemW;         // 0x0c
    u16 count;         // 0x0e: the number of visible rows
    u16 extra;         // 0x10: extra child slots
} SliderSpec;

// One of the two arrow buttons: the cell index and the y position
typedef struct SliderArrow {
    u16 cell;
    s16 y;
} SliderArrow;

extern const SliderArrow sliderArrowParams[2];
extern s16 sliderPageButtonY[2]; // y positions of the two page buttons

// ItemsPanel_setup (0x020b8f68): places the slider, allocates the child and row arrays, and creates its children: one per
// visible row (plus one), the two arrow buttons and the two page buttons
extern "C" void ItemsPanel_setup(ItemsPanel *self, void *holder, void *owner, s32 value, const SliderSpec *spec) {
    u16 i;
    u16 j;
    void *child;
    s32 cell;
    s32 cell2;
    s16 pos[2];
    s16 size[2];
    s16 posB[2];
    s16 sizeB[2];
    s16 posC[2];
    s16 sizeC[2];
    s16 x;
    s16 y;

    y = spec->y;
    x = spec->x;
    self->offsetX = x;
    self->offsetY = y;
    self->sizeX = 0x100;
    self->sizeY = 0xc0;
    self->textSources = (void *)value;
    {
        u16 n = spec->count;
        self->rowCount = n;
        n++;
        self->childCount = spec->extra + (u16)(n + 4);
    }
    self->children = (UIElement **)UIPanel_allocChildren(holder, self->childCount);
    self->rows = (ManualButton **)ItemsPanel_allocRows(holder, (u16)(self->rowCount + 1));
    self->rowItems = (s16 *)ItemsPanel_allocRowItems(holder, (u16)(self->rowCount + 1));
    for (s32 k = 0; k < self->childCount; k++) {
        self->children[k] = NULL;
    }
    for (i = 0; i < (u16)(self->rowCount + 1); i++) {
        u16 index = spec->itemBase + i;

        self->rows[i] = (ManualButton *)ManualButton_create(holder);
        if (spec->valueIndex == 0xffff) {
            cell2 = -1;
        } else {
            cell2 = ResPlayerPool_add(owner, spec->valueIndex);
        }
        size[0] = spec->itemW;
        size[1] = 0x14;
        pos[0] = spec->itemX;
        pos[1] = i * 0x17;
        ManualButton_setup(self->rows[i], pos, size, ResPlayerPool_add(owner, spec->ownerIndex), cell2,
                                    ResPlayerPool_add(owner, index));
        self->children[4 + i] = self->rows[i];
        self->rowItems[i] = -1;
    }
    for (j = 0; j < 2; j++) {
        child = ObjButton_create(holder);
        sizeB[0] = 0x33;
        sizeB[1] = 0x14;
        posB[0] = spec->itemX;
        posB[1] = sliderArrowParams[j].y;
        cell = ResPlayerPool_add(owner, sliderArrowParams[j].cell);
        ObjButton_setup(child, posB, sizeB, cell);
        self->children[j] = (UIElement *)child;
    }
    for (j = 0; j < 2; j++) {
        child = UIStatic_create(holder);
        sizeC[0] = 0xc0;
        sizeC[1] = 0x20;
        posC[0] = -27;
        posC[1] = sliderPageButtonY[j];
        cell = ResPlayerPool_add(owner, 0x27);
        UIStatic_setup(child, posC, sizeC, cell);
        ((UIElement *)child)->setEnabled(0);
        self->children[2 + j] = (UIElement *)child;
    }
}

// ManualButton_create(holder) (0x020b9258): allocates the 0x2c bytes from the heap in the first word of holder, returns
// NULL when the allocation fails and otherwise returns the object initialised in place. The explicit null-return block
// after the call is what keeps the compiler from folding the check into a conditional move.
void *ManualButton_create(void *holder) {
    void *obj = NNS_FndAllocFromAllocator(*(void **)holder, 0x2c);
    if (obj == NULL) {
        goto null;
    }
    if (obj == NULL) {
        return obj;
    }
    return ManualButton_init(obj);
null:
    return NULL;
}

extern "C" void UIPanel_release(void *self, void *holder);

// ItemsPanel_allocRowItems(holder, count) (0x020b9284, provisional name): allocates count halfwords (at least one) from the
// heap of holder and clears them. Returns NULL when the allocation fails.
u16 *ItemsPanel_allocRowItems(void *holder, s32 count) {
    u16 *array;
    u16 *slot;
    u32 i;

    array = (u16 *)NNS_FndAllocFromAllocator(*(void **)holder, (count == 0 ? 1 : count) << 1);
    if (array == NULL) {
        return NULL;
    }
    for (i = 0; i < (u32)count; i++) {
        slot = &array[i];
        if (slot != NULL) {
            *slot = 0;
        }
    }
    return array;
}

// ItemsPanel_allocRows(holder, count) (0x020b92d0, provisional name): allocates count words (at least one) from the
// heap of holder and clears them. Returns NULL when the allocation fails.
u32 *ItemsPanel_allocRows(void *holder, s32 count) {
    u32 *array;
    u32 *slot;
    u32 i;

    array = (u32 *)NNS_FndAllocFromAllocator(*(void **)holder, (count == 0 ? 1 : count) << 2);
    if (array == NULL) {
        return NULL;
    }
    for (i = 0; i < (u32)count; i++) {
        slot = &array[i];
        if (slot != NULL) {
            *slot = 0;
        }
    }
    return array;
}

// ItemsPanel_release(self, holder) (0x020b931c, provisional name): frees the two blocks, then releases the list
extern "C" void ItemsPanel_release(ItemsPanel *self, void *holder);
void ItemsPanel_release(ItemsPanel *self, void *holder) {
    ItemsPanel_freeRowItems(holder, self->rowItems);
    ItemsPanel_freeRows(holder, self->rows);
    UIPanel_release(self, holder);
}

// ItemsPanel_freeRows(holder, block) (0x020b9350, provisional name): frees block when it is not NULL
void ItemsPanel_freeRows(void *holder, void *block) {
    if (block == NULL) {
        return;
    }
    NNS_FndFreeToAllocator(*(void **)holder, block);
}

// ItemsPanel_freeRowItems(holder, block) (0x020b9368, provisional name): the same code as ItemsPanel_freeRows
void ItemsPanel_freeRowItems(void *holder, void *block) {
    if (block == NULL) {
        return;
    }
    NNS_FndFreeToAllocator(*(void **)holder, block);
}

// Set the item count, reset the page and selection state, and initialize each visible row.
void ItemsPanel_setItemCount(void *selfv, s32 value) {
    ItemsPanel *self = (ItemsPanel *)selfv;
    s32 i;

    self->itemCount = value;
    self->pageCount = (s16)_s32_div_f(self->itemCount + self->rowCount - 1, self->rowCount);
    ItemsPanel_showArrows(self);
    ItemsPanel_setPage(self, 0);
    self->selectedIndex = -1;
    self->heldChild = -1;
    for (i = 0; i < (u16)(self->rowCount + 1); i++) {
        self->rows[i]->selected = 0;
        self->rows[i]->setEnabled(0);
    }
}

// ItemsPanel_select(self, value) (0x020b9424, provisional name): returns 0 when value is already the index and the flag is
// set; otherwise sets the flag, updates both sides through ItemsPanel_markSelectedRow around the new index and returns 1
s32 ItemsPanel_select(void *selfv, s32 value) {
    ItemsPanel *self = (ItemsPanel *)selfv;
    if (self->selectedIndex == value) {
        if (self->enabled != 0) {
            return 0;
        }
    }
    self->enabled = 1;
    ItemsPanel_markSelectedRow(self, 0);
    self->selectedIndex = value;
    ItemsPanel_markSelectedRow(self, 1);
    return 1;
}

// ItemsPanel_showSelected(self) (0x020b9478, provisional name): returns 0 while the index is -1, otherwise sets the
// position from the index divided by the count
s32 ItemsPanel_showSelected(void *selfv) {
    ItemsPanel *self = (ItemsPanel *)selfv;
    if (self->selectedIndex == -1) {
        return 0;
    }
    return ItemsPanel_scrollToPage(self, (s16)_s32_div_f(self->selectedIndex, self->rowCount));
}

// number of rows in the ring
static inline u16 Slider_getRingSize(const ItemsPanel *slider) { return *(volatile const u16 *)&slider->rowCount + 1; }
// whether the pen was last over the child (UIElement_updatePressed)
static inline BOOL Child_isPressed(const UIElement *child) { return child->bits.pressed; }

// ItemsPanel_handleInput (0x020b94ac, provisional name): one frame of pen input. A tap picks the child under the pen (the two
// arrows and the two page buttons are only picked when enabled); lifting on an arrow steps the position, lifting on a
// visible row selects it. Returns nonzero when a child was involved.
s32 ItemsPanel_handleInput(ItemsPanel *self, SliderEvent *event, const MenuInput *input) {
    s32 ret;
    s32 idx;
    s32 sel;
    s16 newPos;
    s16 pos[2];
    s16 hitPos[2];
    UIElement *child;

    ret = 0;
    event->select = 0;
    event->cancel = 0;
    event->back = 0;
    event->moved = 0;
    event->wrapped = 0;
    if (self->bits.hidden != 0 || self->scrollY != self->scrollTargetY) {
        return 0;
    }
    if (input->touching != 0) {
        if (input->pressed != 0) {
            pos[0] = input->x;
            pos[1] = input->y;
            idx = ItemsPanel_findHit(self, pos);
            if (idx != -1) {
                child = self->children[idx];
                ret = 1;
                if (child->bits.disabled == 0) {
                    self->heldChild = idx;
                    event->wrapped = 1;
                    event->moved = 1;
                } else if (idx < 2 || idx >= 4) {
                    event->moved = 1;
                }
            }
        }
        if (self->heldChild != -1) {
            hitPos[0] = input->x;
            hitPos[1] = input->y;
            ret = 1;
            UIElement_updatePressed(self->children[self->heldChild], hitPos);
        }
    } else {
        if (input->released != 0) {
            sel = self->heldChild;
            if (sel != -1) {
                self->heldChild = -1;
                child = self->children[sel];
                ret = 1;
                if (Child_isPressed(child)) {
                    child->bits.pressed = 0;
                    if (sel < 2) {
                        if (sel == 0) {
                            newPos = self->page - 1;
                        } else {
                            newPos = self->page + 1;
                        }
                        event->select = ItemsPanel_scrollToPage(self, (s16)newPos);
                    } else if (sel >= 4) {
                        s32 ringSize = Slider_getRingSize(self);
                        s32 first = self->firstItem;

                        event->back = 1;
                        idx = (sel - 4 + ringSize - (first % ringSize)) % ringSize;
                        event->cancel = ItemsPanel_select(self, (s16)(first + idx));
                    }
                }
            }
        }
    }
    return ret;
}

// ItemsPanel_showArrows(self) (0x020b9688, provisional name): calls slot 4 of the first two items with the flag (count
// >= 2), then calls slot 4 of the items 2 and 3 with the same flag and sets bit 1 of their flags
void ItemsPanel_showArrows(ItemsPanel *self) {
    s32 flag;
    u16 i;

    i = 0;
    flag = self->pageCount >= 2;
    for (; i < 2; i++) {
        self->children[i]->setEnabled(flag);
    }
    for (i = 0; i < 2; i++) {
        self->children[i + 2]->setEnabled(flag);
        self->children[i + 2]->flags |= 2;
    }
}

extern "C" void ItemsPanel_updateArrows(ItemsPanel *self);

// ItemsPanel_setPage(self, position) (0x020b9720, provisional name): stores the position, scales it by the step and
// updates the child flags
void ItemsPanel_setPage(ItemsPanel *self, s16 position) {
    self->page = position;
    self->firstItem = self->page * self->rowCount;
    ItemsPanel_updateArrows(self);
}

// ItemsPanel_scrollToPage(self, position) (0x020b9740, provisional name): returns 0 when the position is unchanged,
// otherwise sets it and stores the position times 0x17 in +0x3a, returning 1
s32 ItemsPanel_scrollToPage(ItemsPanel *self, s16 position) {
    if (self->page == position) {
        return 0;
    }
    ItemsPanel_setPage(self, position);
    self->scrollTargetY = self->firstItem * 0x17;
    return 1;
}

// Provisional name. Set the selected item's row flag while it lies in the visible window.
void ItemsPanel_markSelectedRow(ItemsPanel *self, s32 selected) {
    s32 firstIndex;
    s32 slot;

    if (self->selectedIndex == -1 || self->enabled == 0) {
        return;
    }
    firstIndex = self->firstItem;
    if (self->selectedIndex < firstIndex) {
        return;
    }
    if (self->selectedIndex >= firstIndex + self->rowCount) {
        return;
    }
    slot = self->selectedIndex % (u16)(*(volatile u16 *)&self->rowCount + 1);
    self->rows[slot]->selected = selected;
}

// ItemsPanel_updateArrows(self) (0x020b97d4, provisional name): does nothing when count is 1 or less; otherwise the bit
// unk_bit1 of child 0 is set when position <= 0 and that of child 1 when position + 1 >= count
void ItemsPanel_updateArrows(ItemsPanel *self) {
    UIElement *child;

    if (self->pageCount <= 1) {
        return;
    }
    child = self->children[0];
    child->bits.disabled = (self->page <= 0);
    child = self->children[1];
    child->bits.disabled = (self->page + 1 >= self->pageCount);
}

static inline u16 RowTotal(const ItemsPanel *panel) {
    return panel->rowCount + 1;
}

// ItemsPanel_drawChapterRows (0x020b9844): for each of the rowCount + 1 positions from start, draws the list row of the item
// (while below limit) or deselects the row panel that the item maps to
void ItemsPanel_drawChapterRows(void *slider, const CtrlItemEntry *entries, u16 limit, s32 start) {
    ItemsPanel *panel = (ItemsPanel *)slider;
    s32 i;

    if (panel->rowCount <= limit) {
        limit = panel->rowCount;
    }
    for (i = 0; i < RowTotal(panel); i++) {
        s16 index = start + i;
        s32 row = index % RowTotal(panel);
        if (i < limit) {
            ItemsPanel_drawChapterRow(panel, entries[i], index);
        } else {
            panel->rows[row]->setEnabled(0);
        }
    }
}

#define SOURCE(slider) (((CtrlSourcePool *)(slider)->textSources)->source)

extern const u16 ctrlListNumberFormat[]; // L"%u" format string in .data

// ItemsPanel_drawChapterRow (0x020b98f8): shows one entry in a row of a list pane: draws the entry number and the entry text into two
// canvases laid out by the row, sets the flag of the row, selects it and records which item the row holds
void ItemsPanel_drawChapterRow(ItemsPanel *slider, const CtrlItemEntry &entry, s32 index) {
    s32 slot;
    s16 y;
    const u16 *text;
    s16 numberPos[2];
    s16 numberSize[2];
    s16 textPos[2];
    TclCanvas numberCanvas;
    s16 textSize[2];
    u16 number[10];
    TclCanvas textCanvas;

    slot = index % (u16)(slider->rowCount + 1);
    y = slot * 3;
    numberSize[0] = 4;
    numberSize[1] = 4;
    numberPos[0] = 0;
    numberPos[1] = y;
    TclCanvas_initObj(&numberCanvas, 0, numberPos, numberSize, SOURCE(slider), 0);
    Wstr_Snprintf(number, 10, ctrlListNumberFormat, index + 1);
    TextCanvas_DrawTextRect(&numberCanvas.drawer, 0, 0, 0x20, 0x20, 1, 0x480, number, StepOf(&numberCanvas));
    textSize[0] = 0x14;
    textSize[1] = 4;
    textPos[0] = 0x10;
    textPos[1] = y;
    TclCanvas_initObj(&textCanvas, 0, textPos, textSize, SOURCE(slider), 0);
    text = (const u16 *)entry.obj;
    TextCanvas_DrawText(&textCanvas.drawer, 0, 0x10, 1, 0x20a, text, StepOf(&textCanvas));
    ManualButton_setUseAltCell(slider->rows[slot], entry.flag);
    slider->rows[slot]->setEnabled(1);
    slider->rowItems[slot] = index;
}

// ItemsPanel_drawSubPageRows (0x020b9b58): shows count entries, starting at item number start, in the rows of a list pane: every row
// that has an entry is drawn like ItemsPanel_drawChapterRow (without the number), the rows behind the last entry are deselected
void ItemsPanel_drawSubPageRows(ItemsPanel *slider, const CtrlItemEntry *entries, s32 count, s16 start) {
    TclCanvas canvas;
    s16 textPos[2];
    s16 textSize[2];
    s32 i;
    s32 slot;
    s16 index;
    const u16 *text;

    // the ROM reads the row count again at each use: the casts keep mwcc from sharing the loads
    if (*(u16 *)&slider->rowCount <= (u32)count) {
        count = *(u16 *)&slider->rowCount;
    }
    for (i = 0; i < (u16)(slider->rowCount + 1); i++) {
        index = start + i;
        slot = index % (u16)(*(u16 *)&slider->rowCount + 1);
        if (i < count) {
            textSize[0] = 0x18;
            textSize[1] = 4;
            textPos[0] = 0;
            textPos[1] = slot * 3 + 0x12;
            TclCanvas_initObj(&canvas, 0, textPos, textSize, SOURCE(slider), 0);
            text = (const u16 *)entries[i].obj;
            TextCanvas_DrawText(&canvas.drawer, 0, 0x10, 1, 0x20a, text, StepOf(&canvas));
            ManualButton_setUseAltCell(slider->rows[slot], entries[i].flag);
            slider->rows[slot]->setEnabled(1);
            slider->rowItems[slot] = index;
        } else {
            slider->rows[slot]->setEnabled(0);
        }
    }
}

// ItemsPanel_setExtraChild(self, index, value) (0x020b9d30, provisional name): stores value in the pointer array at
// index + count + 5 (the sum is taken as 16 bits)
extern "C" void ItemsPanel_setExtraChild(ItemsPanel *self, s32 index, void *value);
void ItemsPanel_setExtraChild(ItemsPanel *self, s32 index, void *value) {
    u16 slot;

    slot = self->rowCount + 1;
    slot += 4;
    self->children[index + slot] = (UIElement *)value;
}

// ItemsPanel_findHit(self, pos) (0x020b9d58): index of the first of the slider's children (step + 5) that UIElement_hitTest accepts at
// pos, or -1 when none does. Same loop as ScrollButton_findHit. The const self matters for the order of the items load.
s32 ItemsPanel_findHit(const ItemsPanel *self, s16 *pos) {
    s16 point[2];
    s16 i;

    for (i = 0; i < (u16)((u16)(self->rowCount + 1) + 4); i++) {
        point[0] = pos[0];
        point[1] = pos[1];
        if (UIElement_hitTest(self->children[i], point) != FALSE) {
            return i;
        }
    }
    return -1;
}

static inline BOOL HasSelection(const ItemsPanel *pane) { return pane->selectedIndex != -1 && pane->enabled; }
static inline BOOL IsSelected(const ItemsPanel *pane, s32 item) {
    return HasSelection(pane) && item == pane->selectedIndex;
}

// ItemsPanel_stepScroll (0x020b9df0): one step of the list scroll animation. Moves the scroll offset up to 0xc pixels towards its
// target, then places the row panels, marks the selected one and redraws the rows that show a new item. The rows are 0x17
// pixels high. Returns 0 when the list is already at its target.
s32 ItemsPanel_stepScroll(ItemsPanel *self, CtrlItemEntry (*getter)(void *, s16), void *itemList) {
    if (self->scrollY == self->scrollTargetY) {
        return 0;
    }
    s16 next;
    if (self->scrollY < self->scrollTargetY) {
        next = self->scrollY + 0xc;
        self->scrollY = self->scrollTargetY < next ? self->scrollTargetY : next;
    } else {
        next = self->scrollY - 0xc;
        self->scrollY = self->scrollTargetY > next ? self->scrollTargetY : next;
    }
    s32 base = self->scrollY / 23;
    for (s32 i = 0; i < self->getRowTotal(); i++) {
        s16 item = base + i;
        BOOL visible = item < self->itemCount;
        s32 slot = item % self->getRowTotal();
        self->rows[slot]->setEnabled(visible);
        if (visible) {
            const CtrlPos16 &rowPos = self->rows[slot]->getOffset();
            s16 y = item * 0x17 - self->scrollY;
            CtrlPos16 pos = {rowPos.x, rowPos.y};
            pos.y = y;
            self->rows[slot]->setOffset(&pos);
            self->rows[slot]->selected = IsSelected(self, item);
            if (item != self->rowItems[slot]) {
                ItemsPanel_drawChapterRow(self, getter(itemList, item), item);
            }
        }
    }
    return 1;
}
