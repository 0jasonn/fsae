#include "engine/functions.h"
#include "global.h"
#include "ui/modeselui_view.h"
#include "ui/modeselui.h"

// Functions in this file (plain names from the debug build, C linkage):
//   modeSelUIView_viewWillApper (0x020a8ff0), modeSelUIView_leave (0x020a9048), modeSelUIView_moveIn and modeSelUIView_moveOut
//   (move(0) and move(1) wrappers, names kept because src/game/modeselui.cpp refers to them), modeSelUIView_update
//   (0x020aaaf8), modeSelUIView_vfunc2 (0x020aab7c)

// modeSelUIView_moveIn (0x020a9494): modeSelUIView::move(0)
void modeSelUIView_moveIn(void *self) {
    modeSelUIView_move((ModeSelUIView *)self, 0);
}

// modeSelUIView_moveOut (0x020a94a4): modeSelUIView::move(1)
void modeSelUIView_moveOut(void *self) {
    modeSelUIView_move((ModeSelUIView *)self, 1);
}
