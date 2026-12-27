#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/view_construction.h"

// Functions in this file (provisional name for a func_ address):
//   nameEntryUIView_getCursorGroup nameEntryUIView_getCursorGroup (0x020af050)
//   nameEntryUIView_setRowCursor (0x020af0b0)

// nameEntryUIView_getCursorGroup (0x020af050): maps the index r2 of the entry to a group 1 to 4 when the mode is 5,
// otherwise returns the group
s32 nameEntryUIView_getCursorGroup(void *selfv, s32 mode, s32 index) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    if (mode == 5) {
        if (index >= 0 && index <= 2) {
            return 1;
        }
        if (index >= 3 && index <= 6) {
            return 2;
        }
        if (index >= 7 && index <= 9) {
            return 3;
        }
        if (index >= 10 && index <= 12) {
            return 4;
        }
    }
    return self->group;
}

// Moves the cursor to the final column of the current row.
void nameEntryUIView_setRowCursor(void *selfv) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    s32 position;
    s32 row;

    if (self->group == 4) {
        return;
    }
    position = self->selIndex;
    row = position / 5;
    self->column = row;
    *(volatile s8 *)&self->row = 4;
    self->selIndex = (s16)(self->column * 5 + 4);
    self->cursorMove = 1;
    *(volatile s8 *)&self->group = 4;
}
