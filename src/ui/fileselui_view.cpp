#include "engine/functions.h"
#include "global.h"
#include "ui/fileselui_view.h"
#include "engine/screen_globals.h"

// Functions in this file (plain names from the debug build, C linkage):
//   fileSelUIView_viewWillApper (0x020a761c)


// fileSelUIView::viewWillApper() (0x020a761c): with the lobby flag set, the first child enters; otherwise the saved
// entry is taken from the list, sent, and the top view enters
void fileSelUIView_viewWillApper(FileSelUIView *self) {
    u8 *sendEntry;

    if (((u8 *)&screenFlags)[0xd0] != 0) {
        ((basedUIView *)self->modeSelView)->enter();
        return;
    }
    s32 empty = (self->savedStateCount == 0);

    if (empty) {
        self->state = 0;
    } else {
        self->savedStateCount--;
        self->state = (u8)((u32 *)self->savedStates)[self->savedStateCount];
        sendEntry = *(u8 **)(((u8 *)&screenResources) + 0xa8);
        subTaskSendBgChar(1, *(void **)(sendEntry + 0x14), 0, *(u32 *)(sendEntry + 0x10));
    }
    self->needsRedraw = 1;
    fileSelUIView_setupTextRender(self);
    ((basedUIView *)self->base.viewStack[self->base.stackIndex])->enter();
}
