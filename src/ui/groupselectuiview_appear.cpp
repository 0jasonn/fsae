#include "engine/functions.h"
#include "global.h"
#include "knife/app/knife_app.h"
#include "knife/message/setuprt.h"
#include "ui/groupselectuiview.h"
#include "engine/screen_globals.h"

// Functions in this file:
//   groupSelectUIView_viewWillApper (0x020b10d4)

// groupSelectUIView::viewWillApper (0x020b10d4): sets the text renderer up with the view as text getter, clears the
// room slots, picks the start state from the lobby scan flag and sets the sub screen layers
extern "C" void groupSelectUIView_viewWillApper(groupSelectUIView *self) {
    *(void **)(data_021265e0 + 0x48) = data_02181660;
    Knife::Message::SetupTextRenderer((Knife::Message::TextRenderSceneInfo *)data_021265e0,
                                      (Knife::Message::Language)KnifeApp_getCurrentLanguage(KnifeApp_getInstance()),
                                      self);

    MI_CpuFill(self->slots, 0, sizeof(self->slots));
    u8 *pending = &data_0217d30c;
    if (*pending == 2 && (s8)((u8 *)&data_0217d23c)[0xd2] == -1)
        self->scanFlag = 1;
    *pending = 0;

    self->waitFrames = 0;
    self->selectedRoom = 0;
    self->roomCount = 0;
    self->dialogId = -1;
    if (self->scanFlag != 0)
        self->state = 8;
    else
        self->state = 0;

    *(volatile u32 *)0x04001000 = (*(volatile u32 *)0x04001000 & ~0x1f00) | 0x1900;
}
