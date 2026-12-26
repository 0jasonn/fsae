#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ctrl_select.h"

// ctrl_select: function ManualTocPanel_moveCursor (0x020bb898), provisional name ManualTocPanel_moveCursor.
// Called with flag 1 by ManualTocPanel_setChapters and with flag 0 by the list cursor code (ManualTocPanel_selectNext).

// ManualTocPanel_moveCursor(self, flag) (0x020bb898, provisional name): when the current index is inside the visible window
// and its item has children, moves the cursor view to that row and selects it. The mode is 1 when flag is 0 and 0 when
// it is not; with nothing selected it is 2. Then the cursor and the second slider get the selected flag and the mode is
// passed to ManualTocPanel_setMode (ManualTocPanel_setMode).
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
