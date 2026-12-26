#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/subtask/subtask.h"
#include "sdk/mi/mi_memory.h"
#include "ui/nameentryui.h"
#include "ui/shared_menu_state.h"

// opt_propagation off keeps the three base pointers in the registers the ROM uses.
#pragma opt_propagation off

// nameEntryUIView::loadScreen (0x020af8c8): draws the title character of the selected keyboard, redraws the screen and
// sends the background and the character screen
void nameEntryUIView_loadScreen(void *self) {
    u8 *state = data_021806f0;
    NameEntryLoadTable table = nameEntrySlotCharTable;
    u8 *work = nameEntryBgInfo;

    set_bg_char_16_16(*(u8 **)(work + 0x14) + 0xc, 2, 2, 4, table.entry[state[0x53d]]);
    nameEntryUIView_updateScreen(self, 0);
    MIi_CpuCopyFast(*(u8 **)(work + 0x14) + 0xc, *(void **)(state + 0x6ac), *(u32 *)(*(u8 **)(work + 0x14) + 8));
    subTaskSendScr(2, *(u8 **)(state + 0x600) + 0xc, 0, *(u32 *)(*(u8 **)(state + 0x600) + 8));
}
#pragma opt_propagation reset
