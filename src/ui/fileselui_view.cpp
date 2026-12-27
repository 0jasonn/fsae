#include "engine/functions.h"
#include "global.h"
#include "ui/fileselui_view.h"
#include "engine/screen_globals.h"

// Functions in this file (plain names from the debug build, C linkage):
//   fileSelUIView_viewWillApper (0x020a761c)


// fileSelUIView::viewWillApper() (0x020a761c): with the lobby flag set, the first child enters; otherwise the saved
// entry is taken from the list, sent, and the top view enters
void fileSelUIView_viewWillApper(FileSelUIView *self) {
    NNSG2dCharacterData *sendEntry;

    if (screenFlags.lobbyResult != 0) {
        ((basedUIView *)self->modeSelView)->enter();
        return;
    }
    s32 empty = (self->savedStateCount == 0);

    if (empty) {
        self->state = 0;
    } else {
        self->savedStateCount--;
        self->state = (u8)((u32 *)self->savedStates)[self->savedStateCount];
        sendEntry = screenResources.bg[1].info.charChunk;
        subTaskSendBgChar(1, sendEntry->pRawData, 0, sendEntry->szByte);
    }
    self->needsRedraw = 1;
    fileSelUIView_setupTextRender(self);
    ((basedUIView *)self->base.viewStack[self->base.stackIndex])->enter();
}
