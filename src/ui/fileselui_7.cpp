#include "engine/functions.h"
#include "engine/screen_globals.h"
#include "ui/modeselui.h"
#include "game/fs_api.h"
#include "knife/message/fileselui.h"
#include "global.h"
#include "ui/fileselui_view.h"

// Functions in this file (plain names from the debug build, C linkage):
//   fileSelUIView_errorFileInit (0x020a88a8), fileSelUIView_updateFileselScreen (0x020a8904)

extern "C" void *Knife_Message_getCESObject_021770b4(void);
extern "C" void clearSaveData(u8 index);
extern "C" void fileSelUIView_errorFileInit(void *self);
void Knife_InitialSaveFile(u8 index);
s32 Knife_mediaWrite(void);
#include "engine/multisio_save.h"

// fileSelUIView::errorFileInit() (0x020a88a8): the save entries in state 6 (initial file, then clear) and 8 (clear)
// are cleared to idle, then the media is written
void fileSelUIView_errorFileInit(void *self) {
    MultiSioEntry *base;
    u32 i;
    MultiSioEntry *entry;
    s8 state;

    base = saveSlots;
    for (i = 0; i < 3; i++) {
        entry = &base[i];
        state = entry->status;
        switch (state) {
        case 6:
            Knife_InitialSaveFile((u8)i);
            /* fall through */
        case 8:
            clearSaveData((u8)i);
            entry->status = 0;
            break;
        }
    }
    Knife_mediaWrite();
}

// fileSelUIView_updateFileselScreen(FileSelUIView *) (0x020a8904, size 0x474): redraws the file select screen: the cursor
// entries, the frames and values of the three files, the palette of the selected row, then sends both screens and the
// text characters to VRAM.
void fileSelUIView_updateFileselScreen(FileSelUIView *self) {
    FileSelDrawTable table = fileSel_slotDrawTable;
    MultiSioEntry *file;
    u8 *buffer;
    u32 slot;
    u32 values[10];
    s32 top;
    u8 *bgBuffer;

    for (u32 slot = 0; slot < 3; slot++) {
        if (fsFileCheck(slot)) {
            fileSelUIViewCtrl_addOamEntry_0ad964(&fileSelCtrl, slot);
        }
    }
    if (self->needsRedraw == 0) {
        return;
    }
    self->needsRedraw = 0;
    MI_CpuCopy8((u8 *)screenResources.bg[1].info.scrChunk->rawData, (u8 *)fileSelCtrl.bg1ScreenBuffer, 0x600);
    MI_CpuCopy8((u8 *)screenResources.bg[2].info.scrChunk->rawData, (u8 *)fileSelCtrl.bg2ScreenBuffer, 0x600);
    screenResources.work->bgBuffer = (u8 *)fileSelCtrl.bg1ScreenBuffer;
    buffer = (u8 *)fileSelCtrl.bg2ScreenBuffer;
    for (slot = 0; slot < 3; slot++) {
        MI_CpuFill8(values, 0, sizeof(values));
        if (fsFileCheck(slot)) {
            viewTextTargets[slot].msgId = slot + 0x2328;
            top = slot * 6 + 4;
            set_bg_char_16_16(screenResources.work->bgBuffer, 0x13, top, 3, 0x78);
            set_bg_char_8_8(screenResources.work->bgBuffer, 0x15, slot * 6 + 5, 1, 0x55);
            file = &saveSlots[slot];
            values[0] = file->w18;
            values[1] = file->h06;
            if (file->word00 & 2) {
                values[2] = 1;
            }
            if (file->word00 & 1) {
                values[3] = 1;
            }
            if (file->word00 & 0x200) {
                values[4] = 1;
            }
            if (file->word00 & 0x400) {
                values[5] = 1;
            }
            if (file->word00 & 0x1000) {
                values[6] = 1;
            }
            if ((file->b05 >> 2) & 3) {
                values[7] = (file->b05 >> 2) & 3;
            }
            if (file->b05 & 3) {
                values[8] = file->b05 & 3;
            }
            if ((file->b05 >> 4) & 3) {
                values[9] = (file->b05 >> 4) & 3;
            }
            bgBuffer = screenResources.work->bgBuffer;
            for (u32 column = 0; column < 10; column++) {
                table.entry[column].draw(table.entry[column].x, table.entry[column].y + slot * 6, values[column],
                                         bgBuffer);
            }
        } else {
            for (u32 column = 0; column < 10; column++) {
                set_bg_char_8_8(buffer, column + 8, slot * 6 + 6, 4, 0x22);
                set_bg_char_8_8(buffer, column + 8, slot * 6 + 7, 4, 0x42);
            }
            top = slot * 6 + 4;
            for (u32 column = 0; column < 3; column++) {
                set_bg_char_8_8(buffer, column + 0x1a, slot * 6 + 4, 4, 2);
                set_bg_char_8_8(buffer, column + 0x1a, slot * 6 + 5, 4, 0x22);
            }
        }
        if ((s8)self->cursor == slot) {
            set_bg_pal_xywh(buffer, 2, top, 0x1c, 4, 4);
        } else if (self->base.viewStack[self->base.stackIndex]->viewId == 1) {
            set_bg_NULL_xywh(buffer, 2, slot * 6 + 4, 0x1c, 4);
            set_bg_NULL_xywh(screenResources.work->bgBuffer, 2, slot * 6 + 4, 0x1c, 4);
        } else {
            set_bg_pal_xywh(buffer, 2, top, 0x1c, 4, 3);
        }
        if ((s8)self->cursor == slot || self->base.viewStack[self->base.stackIndex]->viewId != 1) {
            subtask_redraw_text(slot);
        }
    }
    DC_FlushRange(screenResources.work->bgBuffer, 0x600);
    DC_FlushRange(buffer, 0x600);
    subTaskSendScr(1, screenResources.work->bgBuffer, 0, 0x600);
    subTaskSendScr(2, buffer, 0, 0x600);
    DC_FlushRange((u8 *)fileSelCtrl.bgCharBuffer + 0x6400, 0xa80);
    subTaskSendBgChar(1, (u8 *)fileSelCtrl.bgCharBuffer + 0x6400, 0x6400, 0xa80);
}
