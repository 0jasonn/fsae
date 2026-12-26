#include "engine/functions.h"
#include "global.h"
#include "knife/message/selectiondialog.h"
#include "ui/msgwin.h"

// selectionDialog::clearFrame() (0x020a1ebc): clears the frame that dispFrame draws at the current animation time, the
// border through MessageFrameClear and the inside here. msgScrn starts with the screen buffer; byte 0x13 of it (object
// +0x3b) holds the frame flags.
void Knife_Message_selectionDialog_clearFrame(void *a) {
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
    MessageFrameClear(tiles, cols, rows, 0);
    tiles++;
    while (rows-- > 0) {
        u16 *ptr;
        s32 n;

        tiles += 32;
        ptr = tiles;
        n = cols;
        while (n-- > 0) {
            *ptr++ = 0;
        }
    }
}
