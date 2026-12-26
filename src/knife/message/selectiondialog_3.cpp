#include "engine/functions.h"
#include "global.h"
#include "ui/messageselect_api.h"
#include "knife/message/selectiondialog.h"

// Functions in this file (original names from the debug build):
//   selectionDialog::stop (0x020a20e0), close (0x020a2108), setVisible (0x020a2138), update_move (0x020a2154)

extern "C" void SoundReq(u32 sound);
extern u8 pauseDialogBuffer[];

// selectionDialog::stop() (0x020a20e0): clears the frame and the state when the dialog is shown
void Knife_Message_selectionDialog_stop(void *a) {
    KnifeSelectDialog *self = (KnifeSelectDialog *)a;

    if (self->state == 0) {
        return;
    }
    Knife_Message_selectionDialog_clearFrame(self);
    self->state = 0;
    self->timer = 0;
}

// selectionDialog::close() (0x020a2108): moves the dialog to the closing state (5), and plays the close sound when the
// dialog was modal and is visible
void Knife_Message_selectionDialog_close(void *a) {
    KnifeSelectDialog *self = (KnifeSelectDialog *)a;

    if (Knife_Message_selectionDialog_isModal(self)) {
        self->state = 5;
        if (self->visibleRequest != 0) {
            SoundReq(0x44);
        }
    }
}

// selectionDialog::setVisible(bool) (0x020a2138): stores the request and the visible flag
void Knife_Message_selectionDialog_setVisible(void *a, s32 visible) {
    KnifeSelectDialog *self = (KnifeSelectDialog *)a;

    self->visibleRequest = visible;
    self->visible = self->visibleRequest != 0;
}

#pragma opt_common_subs off
// selectionDialog::update_move() (0x020a2154): writes the entries of the dialog to the tile buffer. The selected entry
// gets the two-row highlight (base tile + 5 and + 6), the others the tile found at the first unselected entry. Returns 1
// once the choice is made (state 3).
BOOL Knife_Message_selectionDialog_update_move(void *a) {
    KnifeSelectDialog *self = (KnifeSelectDialog *)a;
    u16 *tiles;
    u32 i;
    u16 otherTile;
    u16 highlight;

    KnifeApp_getInstance();
    tiles = self->entryTiles;
    for (i = 0; i < self->count; i++) {
        if (i != self->selected) {
            otherTile = tiles[self->entries[i].cellX + (self->entries[i].cellY << 5)];
            break;
        }
    }
    Knife_Message_MessageSelect_update(self);
    if (self->selectState != 3) {
        s32 attr;
        s32 pal = self->highlightPalette;
        if (self->unk_69 != 0) {
            attr = *(u16 *)&self->msgScrn[0x10] & 0x3ff;
        } else {
            attr = (*(u16 *)&self->msgScrn[0x10] & 0x3ff) - 8;
        }
        highlight = attr | (pal << 12);
        highlight += 5;
        for (i = 0; i < self->count; i++) {
            s32 index = self->entries[i].cellX + (self->entries[i].cellY << 5);
            if (i == self->selected) {
                tiles[index] = highlight;
                tiles[index + 0x20] = highlight + 1;
            } else {
                tiles[index] = otherTile;
                tiles[index + 0x20] = otherTile;
            }
        }
        return 0;
    }
    return 1;
}
#pragma opt_common_subs reset
