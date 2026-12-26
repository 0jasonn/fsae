#include "engine/functions.h"
#include "global.h"
#include "ui/modeselui_view.h"
#include "ui/modeselui.h"

// Functions in this file (plain names from the debug build, C linkage):
//   modeSelUIView_viewWillApper (0x020a8ff0), modeSelUIView_leave (0x020a9048), modeSelUIView_moveIn and modeSelUIView_moveOut
//   (move(0) and move(1) wrappers, names kept because src/game/modeselui.cpp refers to them), modeSelUIView_update
//   (0x020aaaf8), modeSelUIView_vfunc2 (0x020aab7c)

// modeSelUIView::update() (0x020aaaf8): runs the handler of the current state (1 to 5) and stores the state it returns;
// a pending dialog number in pendingMessageId is shown first
void modeSelUIView_update(ModeSelUIView *self) {
    s32 next;

    switch (self->state) {
    case 1:
        next = modeSelUIView_updateApper(self);
        break;
    case 2:
        next = modeSelUIView_updateMain(self);
        break;
    case 3:
        next = modeSelUIView_updateDisapper(self);
        break;
    case 4:
        next = modeSelUIView_updateCopy(self);
        break;
    case 5:
        next = modeSelUIView_updateRemove(self);
        break;
    }
    if (self->pendingMessageId != 0) {
        knife_title_dialogDisp(self->pendingMessageId);
        self->pendingMessageId = 0;
    }
    if (next != 0) {
        self->step = 0;
        self->state = (u8)next;
    }
}

// modeSelUIView slot 2 (0x020aab7c): empty
void modeSelUIView_vfunc2(void *self) {
}
