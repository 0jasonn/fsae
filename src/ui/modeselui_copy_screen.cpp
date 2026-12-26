#include "ui/modeselui.h"
#include "engine/functions.h"
#include "sdk/mi/mi_memory.h"
#include "sdk/os/dc_cache.h"
#include "game/setbg.h"
#include "knife/subtask/subtask.h"

// modeSelUIView::updateCopyFileselScreen() (0x020a9aa0): when the screen is marked dirty, redraws the two BG screens of
// the copy target list (one 10 column name field and 3 cell icon per file, the chosen row in another palette, unused
// rows cleared) and sends them
void modeSelUIView_updateCopyFileselScreen(ModeSelUIView *self) {
    u8 *buffer;
    u32 slot;
    u32 count;
    u32 column;
    s32 drawn;
    ModeSelWork **work = (ModeSelWork **)&subTaskWork;
    ScreenResources *resources;
    u8 **bg1Ref;
    u8 **bg2Ref;

    if (self->needsRedraw == 0) {
        return;
    }
    self->needsRedraw = 0;
    resources = &screenResources;
    bg1Ref = (u8 **)&fileSelBuffers.bg1;
    bg2Ref = &fileSelBg2Buffer;
    // palette sources of the two screens (ScreenResources + 0xb0 and + 0xd0), after their 0xc byte headers
    MIi_CpuCopyFast(*(u8 **)((u8 *)resources + 0xb0) + 0xc, *bg1Ref, 0x600);
    MIi_CpuCopyFast(*(u8 **)((u8 *)resources + 0xd0) + 0xc, *bg2Ref, 0x600);
    (*work)->bgBuffer = *bg1Ref;
    buffer = *bg2Ref;
    drawn = 0;
    for (slot = 0; slot < self->fileCount; slot++, drawn++) {
        for (column = 0; column < 10; column++) {
            set_bg_char_8_8(buffer, column + 8, (slot * 6) + 6, 0xd, 0x22);
            set_bg_char_8_8(buffer, column + 8, (slot * 6) + 7, 0xd, 0x42);
        }
        for (column = 0; column < 3; column++) {
            set_bg_char_8_8(buffer, column + 0x1a, (slot * 6) + 4, 4, 2);
            set_bg_char_8_8(buffer, column + 0x1a, (slot * 6) + 5, 4, 0x22);
        }
        if (self->cursor == slot) {
            set_bg_pal_xywh(buffer, 2, (slot * 6) + 4, 0x1c, 4, 4);
        } else {
            set_bg_pal_xywh(buffer, 2, (slot * 6) + 4, 0x1c, 4, 3);
        }
        subtask_redraw_text(drawn);
    }
    for (count = self->fileCount; count < 3; count++) {
        set_bg_NULL_xywh(buffer, 2, count * 6 + 4, 0x1c, 4);
    }
    DC_FlushRange((*work)->bgBuffer, 0x600);
    subTaskSendScr(1, (*work)->bgBuffer, 0, 0x600);
    DC_FlushRange(buffer, 0x600);
    subTaskSendScr(2, buffer, 0, 0x600);
}
