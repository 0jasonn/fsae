#include "engine/functions.h"
#include "ui/nameentryui.h"
#include "ui/view_construction.h"
#include "global.h"
#include "types.h"
#include "ui/shared_menu_state.h"

// Functions in this file (provisional name for a func_ address):
//   nameEntryUIView_clampGroup nameEntryUIView_clampGroup (0x020af380)

// nameEntryUIView_clampGroup (0x020af380): when the group is 1 to 4, moves the value at *group into the
// range of that group (0 to 2, 3 to 6, 7 to 9, 10 to 12) by setting it to the first value of the range if it is outside
void nameEntryUIView_clampGroup(void *selfv, s8 *group) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    switch (self->group) {
    case 1:
        if (*group < 0 || *group > 2) {
            *group = 0;
        }
        break;
    case 2:
        if (*group < 3 || *group > 6) {
            *group = 3;
        }
        break;
    case 3:
        if (*group < 7 || *group > 9) {
            *group = 7;
        }
        break;
    case 4:
        if (*group < 10 || *group > 12) {
            *group = 10;
        }
        break;
    }
}

// Functions in this file (original names from the debug build, or provisional names for func_ addresses):
//   nameEntryUIView::entryCheck (0x020af424), nameEntryUIView::entry_regist (0x020af4a0)

extern "C" {
void fsCreateFile(s32 a);
void subtask_dialogDelete(void);
extern "C" void clearSaveData(s32 a);
}

#include "engine/multisio_save.h"
#include "knife/subtask/subtask_dialog.h"
#include "ui/fileselui.h"

// Copies the entered name to the selected save slot and starts the registration delay.
void nameEntryUIView_entryCheck(void *selfv) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    u32 i;
    MultiSioEntry *slot;
    u8 selectedSlot;

    i = 0;
    selectedSlot = fileSelCtrl.selectedSlot;
    if ((u32)self->nameLength <= i) {
        goto copyDone;
    }
    {
        slot = &saveSlots[selectedSlot];
        do {
            slot->str08[i] = self->name[i];
            i++;
        } while (i < (u32)*(volatile s8 *)&self->nameLength);
    }
copyDone:
    subtask_dialogCreate(8, 0, 0, 0);
    self->exitState = 5;
    self->registerTimer = 0x1e;
}

// nameEntryUIView::entry_regist (0x020af4a0): counts down the registration timer; at zero it clears the
// selected slot when it holds a name (state 6) or leaves the screen (state 7)
void nameEntryUIView_entry_regist(void *selfv) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    u8 sel;
    u8 timer;

    sel = fileSelCtrl.selectedSlot;
    if (self->registerTimer == 0xf) {
        fsCreateFile(sel);
    }
    timer = self->registerTimer;
    self->registerTimer = timer - 1;
    if (timer != 0) {
        return;
    }
    subtask_dialogDelete();
    if (saveSlots[sel].status != 0) {
        clearSaveData(sel);
        subtask_dialogCreate(6, 0, 0, 0);
        self->exitState = 6;
        self->messageTimer = 0x78;
    } else {
        self->exitState = 7;
        nameEntryUIView_moveOut(self);
        SoundReq(0x44);
    }
}
