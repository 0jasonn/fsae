#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/subtask/subtask.h"
#include "sdk/mi/mi_memory.h"
#include "ui/nameentryui.h"
#include "ui/shared_menu_state.h"
#include "ui/fileselui.h"

// opt_propagation off keeps the three base pointers in the registers the ROM uses.
#pragma opt_propagation off

// nameEntryUIView::loadScreen (0x020af8c8): draws the title character of the selected keyboard, redraws the screen and
// sends the background and the character screen
void nameEntryUIView_loadScreen(void *self) {
    NameEntryLoadTable table = nameEntrySlotCharTable;
    BGInfo *info = &nameEntryBgInfo;

    set_bg_char_16_16((u8 *)info->scrChunk->rawData, 2, 2, 4, table.entry[fileSelCtrl.selectedSlot]);
    nameEntryUIView_updateScreen(self, 0);
    NNSG2dScreenData *scr = info->scrChunk;
    MIi_CpuCopyFast(scr->rawData, fileSelCtrl.bg1ScreenBuffer, scr->szByte);
    scr = fileSelCtrl.slotsA[2].info.scrChunk;
    subTaskSendScr(2, scr->rawData, 0, scr->szByte);
}
#pragma opt_propagation reset
