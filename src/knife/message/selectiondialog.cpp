#include "engine/functions.h"
#include "global.h"
#include "ui/messageselect_api.h"
#include "knife/message/selectiondialog.h"
#include "knife/message/seldialog.h"
#include "engine/message_request.h"
#include "ui/msgwin.h"
#include "knife/message/knife_message.h"
#include "knife/app/knife_app.h"

// Knife::Message::selectionDialog (0x020a1a1c to 0x020a237c): a message window with choices. Set up and doModal, the
// size and drawing of the frame, the message and choice display, and the open, move and close states.

extern u8 pauseDialogBuffer[];

// Knife_Message_selectionDialog_clear (0x020a1a1c, C++ symbol _Z35Knife_Message_selectionDialog_clearPv, declared in functions.h): clears 0x7c bytes at a
void Knife_Message_selectionDialog_clear(void *a) {
    MI_CpuFill8(a, 0, 0x7c);
}

// selectionDialog::initWithMsgScrn(KNIFE_MSGSCRN const*) (0x020a1a30): resets the state and copies the message screen
void Knife_Message_selectionDialog_initWithMsgScrn(void *a, const void *msgScrn) {
    KnifeSelectDialog *self = (KnifeSelectDialog *)a;

    self->msgId = 0;
    self->state = 2;
    self->widthCells = 1;
    self->heightCells = 1;
    self->timer = 0;
    self->speed = 0x200;
    self->fillColor = 0;
    self->initialSelection = 0;
    self->highlightPalette = 0;
    Knife_Message_MessageSelect_init(self);
    MIi_CpuCopy32(msgScrn, self->msgScrn, 0x38);
}

// Knife::Message::selectionDialog::doModal(unsigned short, long, unsigned char, unsigned char) (0x020a1a88): opens the dialog
// for the message index: sets the animation state, loads the frame graphics for the dialog kind into the character buffer
// (the right part for a pointer dialog, the left part otherwise), measures the text to get the size and starts the choices
extern "C" void Knife_Message_selectionDialog_doModal(void *dialog, u16 msgId, s32 a, u8 b, u8 c) {
    KnifeSelectDialog *self = (KnifeSelectDialog *)dialog;
    TextRenderMsgScrn *scrn = (TextRenderMsgScrn *)self->msgScrn;
    SelDialogCharTable table = selectDialog_fillColorTable;
    s32 frameSize;
    u8 *frame;
    u32 width;
    s32 w;
    s32 rows;
    s32 height;
    s32 cols;

    self->initialSelection = b;
    self->state = 2;
    self->unk_69 = c;
    self->msgId = msgId;
    self->timer = 0;
    *(s16 *)((u8 *)self + 0x6c) = 0x10;
    self->speed = 0x200;
    self->offsetY = a;
    if (*((u8 *)scrn + 0x12) & 1) {
        frame = (u8 *)KnifeApp_getZeldaResource_08dde0(KnifeApp_getInstance(), &frameSize, 0x200 - 0x4a);
        self->fillColor = table.v[*((u8 *)scrn + 0x17)];
        if (self->unk_69 != 0) {
            MIi_CpuCopyFast(frame + ((u32)((*((u8 *)scrn + 0x12) & 0xe) * frameSize) >> 1), scrn->charBase, 0xe0);
            MI_CpuFill8(scrn->charBase + 0xe0, (u8)self->fillColor, 0x20);
            scrn->charBase = scrn->charBase + 0x100;
        } else {
            MIi_CpuCopyFast(frame + 0x300, scrn->charBase + 0x1100, 0x100);
            MI_CpuFill8(scrn->charBase + 0x2e0 + 0x1000, (u8)self->fillColor, 0x20);
            scrn->charBase = scrn->charBase + 0x1300;
        }
        w = knife_GetFontStrWidth_04c2e0(msgId, 1, scrn->appWork);
        cols = *((u8 *)scrn + 0x14);
        {s32 lines = (w >> 16) & 0xff;
        rows = (w >> 24) * *((u8 *)scrn + 0x16);
        if (cols == 0) {
            cols = (u16)w;
        }
        height = rows + (lines << 1);}

        if (scrn->widthPx < cols) {
            cols = scrn->widthPx;
        }
        self->widthCells = (cols + 7) / 8;
        scrn->heightCells = height;
        self->heightCells = height;
    }
    Knife_Message_MessageSelect_init(self);
    self->visible = (self->visibleRequest != 0) ? 1 : 0;
    if (self->visibleRequest != 0) {
        SoundReq(0x43);
    }
    messageRequest.phase = 3;
}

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

// Knife::Message::selectionDialog::dispMessage() (0x020a1fbc): shows the message of the dialog. The message screen info of
// the dialog is copied, moved to the middle of the screen (by the size of the choices) and given to the text render of the
// application, which draws the text; then the choice list is set up from the result
void Knife_Message_selectionDialog_dispMessage(void *dialog) {
    KnifeSelectDialog *self = (KnifeSelectDialog *)dialog;
    TextRenderMsgScrn info;
    KnifeApp *app;

    MI_CpuCopy8(self->msgScrn, &info, 0x38);
    if (info.unk_12[1] & 0x10) {
        info.screenBuffer += (0xc - (self->heightCells / 2 + 1)) << 6;
    }
    info.screenBuffer += 0x40;
    info.charInfo += 8;
    if (info.unk_12[1] & 1) {
        knife_GetFontStrWidth_04c2e0(self->msgId, 0, info.appWork);
        info.screenBuffer += (0x10 - self->widthCells / 2) << 1;
        info.widthPx = self->widthCells << 3;
    }
    app = KnifeApp_getInstance();
    Knife_Message_TextRender_setOffsetY(&app->textRender, 2);
    Knife_Message_TextRender_setLineHeight(&app->textRender, 0x10);
    Knife_Message_TextRender_setupCanvas(&app->textRender, &info, self->msgId);
    Knife_Message_TextRender_clearCanvas(&app->textRender, self->fillColor);
    KnifeApp_MessageRequest(KnifeApp_getInstance(), self->msgId, info.appWork, &app->textRender, 0);
    *(u32 *)&self->entryTiles = (u32)app->textRender.screenBuffer;
    Knife_Message_MessageSelect_setup(self, app->textRender.selectCount, app->textRender.selectTable, 1);
    self->selected = self->initialSelection;
}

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

// selectionDialog::update_close() (0x020a2268): clears the frame buffer, closes the dialog step by step, returns true
// once it is fully closed
BOOL Knife_Message_selectionDialog_update_close(void *a) {
    KnifeSelectDialog *self = (KnifeSelectDialog *)a;

    MI_CpuFill(pauseDialogBuffer, 0, 0x800);
    self->timer = self->timer - self->speed;
    if (self->timer <= 0) {
        Knife_Message_selectionDialog_clearFrame(self);
        self->timer = 0;
    } else {
        Knife_Message_selectionDialog_dispFrame(self);
    }
    return self->timer == 0;
}

// selectionDialog::update() (0x020a22cc): runs the state machine of the dialog, returns true once it has finished
BOOL Knife_Message_selectionDialog_update(void *a) {
    KnifeSelectDialog *self = (KnifeSelectDialog *)a;
    BOOL finished = 0;

    switch (self->state) {
    case 2:
        if (Knife_Message_selectionDialog_update_open(self)) {
            self->state = 3;
        }
        break;
    case 3:
        Knife_Message_selectionDialog_dispMessage(self);
        self->state = 4;
        break;
    case 4:
        if (Knife_Message_selectionDialog_update_move(self)) {
            self->state = 5;
            if (self->visibleRequest != 0) {
                SoundReq(0x44);
            }
        }
        break;
    case 5:
        if (Knife_Message_selectionDialog_update_close(self)) {
            self->state = 6;
        }
        break;
    case 6:
        self->state = 0;
        messageRequest.phase = 0;
        finished = 1;
        break;
    default:
        break;
    }
    return finished;
}
