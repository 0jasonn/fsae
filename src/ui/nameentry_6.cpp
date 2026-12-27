#include "engine/functions.h"
#include "ui/nameentryui.h"
#include "global.h"
#include "types.h"
#include "knife/subtask/subtask.h"
#include "ui/view_construction.h"

// Functions in this file (original names from the debug build, or provisional names for func_ addresses):
//   nameEntryUIView::backspace() (0x020af104), nameEntryUIView_changeCharSet nameEntryUIView_changeCharSet (0x020af17c)

extern "C" {
void nameEntryUIView_keybord_disp(void *self);
}

// nameEntryUIView::backspace (0x020af104): removes the last character of the name and redraws the entries
void nameEntryUIView_backspace(void *selfv) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    u32 i;

    if (self->nameLength == 0) {
        return;
    }
    self->nameLength = self->nameLength - 1;
    if (self->nameLength < 0) {
        self->nameLength = 0;
    }
    self->name[self->nameLength] = 0;
    i = 0;
    while (i < (u32)(self->nameLength + 1)) {
        Knife_Message_RedrawText(i, 0);
        i++;
    }
    SoundReq(0x94);
}

// nameEntryUIView_changeCharSet (0x020af17c): switches the character table of the keyboard (mode 1 or 2) and reloads it
void nameEntryUIView_changeCharSet(void *selfv) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    s32 mode;

    mode = self->group;
    switch (mode) {
    case 1:
        if (self->charSet != 0) {
            self->charSet = 0;
            nameEntryUIView_loadScreen(self);
            nameEntryUIView_keybord_disp(self);
            SoundReq(0x3e);
        }
        break;
    case 2:
        if (self->charSet != 1) {
            self->charSet = 1;
            nameEntryUIView_loadScreen(self);
            nameEntryUIView_keybord_disp(self);
            SoundReq(0x3e);
        }
        break;
    }
}
