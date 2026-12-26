#include "ui/fileselui.h"
#include "engine/functions.h"
#include "global.h"
#include "ui/widget/baseduiview.h"
#include "ui/playstyleselui.h"
#include "ui/session_flags.h"
#include "ui/view_construction.h"
#include "engine/screen_globals.h"

// Functions in this file (plain names from the debug build, C linkage):
//   playStyleSelUIView_initialize (0x020aab80), playStyleSelUIView_viewWillApper (0x020aac30)


// Recognize standard non-allocating placement construction in this fixed storage.
#pragma use_simple_stdpnew on

inline void *operator new(size_t, void *storage) throw() {
    return storage;
}

// playStyleSelUIView initialize: constructs the two static child views once, initialises the base view and sets the
// root and second views
void playStyleSelUIView_initialize(PlayStyleSelUIView *self) {
    if ((uiViewGuards.playStyleRoot & 1) == 0) {
        ::new (&uiViewGuards.playStyleBase) basedUIView;
        uiViewGuards.playStyleRoot |= 1;
    }
    if ((uiViewGuards.playStyleChild & 1) == 0) {
        ::new (&playStyleGroupCreateView) groupCreateUIView;
        uiViewGuards.playStyleChild |= 1;
    }
    basedUIView_initialize(&self->base);
    self->base.viewId = 2;
    self->rootView = &uiViewGuards.playStyleBase;
    self->secondView = &playStyleGroupCreateView;
    self->rootView->vfunc0();
    self->secondView->vfunc0();
    basedUIView_setRootView(&self->base, self->rootView);
    self->entryCount = 0;
    self->cursor = 0;
}

// playStyleSelUIView viewWillApper (0x020aac30): a pending selection with code 3 or 4 pushes the second view and returns;
// otherwise the pending flag clears, the saved entry is popped (or state cleared), and the title dialog is shown
void playStyleSelUIView_viewWillApper(PlayStyleSelUIView *self) {
    u8 *pending = &menuReturnFlag;
    s32 isEmpty;

    if (*pending != 0) {
        s8 codeSigned = (s8)(((s8 *)((u8 *)&screenFlags))[0xd1] - 3);
        u8 code = (u8)codeSigned;

        if (code <= 1) {
            basedUIView_push_view(&fileSelCtrl.base, self->secondView);
            return;
        }
        *pending = 0;
    }
    isEmpty = (self->entryCount == 0);
    if (isEmpty) {
        self->state = 0;
    } else {
        self->state = 1;
        self->entryCount--;
        self->cursor = (u8)self->entries[self->entryCount];
    }
    if (OS_IsAvailableWireless() == 0) {
        self->cursor = 1;
        knife_title_dialogDisp(0x7ef);
        return;
    }
    knife_title_dialogDisp(0x83b);
}
