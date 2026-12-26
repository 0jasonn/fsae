#include "engine/functions.h"
#include "ui/msgwin.h"
#include "global.h"
#include "ui/messageselect_api.h"
#include "knife/message/selectiondialog.h"

// Functions in this file (original names from the debug build):
//   selectionDialog::getFrameSize (0x020a1c60), isModal (0x020a1d08), getResult (0x020a1d20), update_open (0x020a1d34),
//   dispFrame (0x020a1d78)

extern "C" void SoundReq(u32 sound);
extern u8 pauseDialogBuffer[];

// selectionDialog::getFrameSize(long*, long*, long*, long*) (0x020a1c60): the size of the frame at the current
// animation time, and its position. Flag 0x10 centres the frame on the middle of the screen; flag 1 gives x.
void Knife_Message_selectionDialog_getFrameSize(void *a, s32 *x, s32 *y, s32 *z, s32 *w) {
    KnifeSelectDialog *self = (KnifeSelectDialog *)a;
    s16 cols = ScaleSize(self->widthCells, self->timer);
    s16 rows = ScaleSize(self->heightCells, self->timer);

    if (cols < 3) {
        cols = 2;
    }
    if (rows < 3) {
        rows = 2;
    }
    if (self->msgScrn[0x13] & 0x10) {
        *y = 12 - HalfCells(rows);
    } else {
        *y = self->offsetY + (self->heightCells - rows) / 2;
    }
    if (self->msgScrn[0x13] & 0x01) {
        *x = 16 - HalfCells((cols + 1) & 0xfe);
    }
    *w = rows + 2;
    *z = rows + 2;
}

// selectionDialog::isModal() const (0x020a1d08): true unless the dialog is idle or finished
BOOL Knife_Message_selectionDialog_isModal(const void *a) {
    const KnifeSelectDialog *self = (const KnifeSelectDialog *)a;

    if (self->state == 0 || self->state == 6) {
        return 0;
    }
    return 1;
}

// selectionDialog::getResult() const (0x020a1d20): the choice once the dialog is finished, else 0
extern "C" u8 Knife_Message_selectionDialog_getResult(const void *a);
u8 Knife_Message_selectionDialog_getResult(const void *a) {
    const KnifeSelectDialog *self = (const KnifeSelectDialog *)a;

    if (self->state != 6) {
        return 0;
    }
    return self->result;
}

// selectionDialog::update_open() (0x020a1d34): opens the dialog by 0x200 per frame, returns true when it is fully open
BOOL Knife_Message_selectionDialog_update_open(void *a) {
    KnifeSelectDialog *self = (KnifeSelectDialog *)a;

    self->timer += self->speed;
    if (self->timer >= 0x1000) {
        self->timer = 0x1000;
    }
    Knife_Message_selectionDialog_dispFrame(self);
    return self->timer == 0x1000;
}

// selectionDialog::dispFrame() (0x020a1d78): draws the frame at the size given by the animation scale, the top row
// through MessageFrameDisp and the rows below it filled with the base tile plus 7
void Knife_Message_selectionDialog_dispFrame(void *a) {
    KnifeSelectDialog *self = (KnifeSelectDialog *)a;
    s16 cols = ScaleSize(self->widthCells, self->timer);
    s16 rows = ScaleSize(self->heightCells, self->timer);
    u16 *tiles;

    if (cols < 3) {
        cols = 2;
    }
    if (rows < 3) {
        rows = 2;
    }
    tiles = *(u16 **)self->msgScrn;
    if (self->msgScrn[0x13] & 0x10) {
        tiles += (12 - HalfCells(rows)) * 32;
    } else {
        tiles += ((self->heightCells - rows) / 2) * 32;
    }
    if (self->msgScrn[0x13] & 0x01) {
        cols = (s16)((cols + 1) & 0xfe);
        tiles += 16 - HalfCells(cols);
    }
    u16 attr;
    if (self->unk_69 != 0) {
        attr = *(u16 *)&self->msgScrn[0x10] & 0x3ff;
    } else {
        attr = (*(u16 *)&self->msgScrn[0x10] & 0x3ff) - 8;
    }
    MessageFrameDisp(tiles, cols, rows, attr | ((self->msgScrn[0x12] & 0xf0) << 8));
    u16 fill = *(u16 *)&self->msgScrn[0x10] + 7;
    tiles++;
    while (rows-- > 0) {
        u16 *ptr;
        s32 n;

        tiles += 32;
        ptr = tiles;
        n = cols;
        while (n-- > 0) {
            *ptr++ = fill;
        }
    }
}
