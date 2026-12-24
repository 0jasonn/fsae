#include "engine/functions.h"
#include "global.h"
#include "ui/widget/baseduiview.h"
#include "ui/playstyleselui.h"
#include "ui/session_flags.h"
#include "ui/view_construction.h"
#include "engine/screen_globals.h"

// Functions in this file (plain names from the debug build, C linkage):
//   playStyleSelUIView_initialize (0x020aab80), playStyleSelUIView_viewWillApper (0x020aac30)

extern u8 data_0217e6f0[];

// Recognize standard non-allocating placement construction in this fixed storage.
#pragma use_simple_stdpnew on

inline void *operator new(size_t, void *storage) throw() {
    return storage;
}

// playStyleSelUIView initialize: constructs the two static child views once, initialises the base view and sets the
// root and second views
void playStyleSelUIView_initialize(PlayStyleSelUIView *self) {
    if ((data_0217e2d4.playStyleRoot & 1) == 0) {
        ::new (&data_0217e2d4.playStyleBase) basedUIView;
        data_0217e2d4.playStyleRoot |= 1;
    }
    if ((data_0217e2d4.playStyleChild & 1) == 0) {
        ::new (&data_0217e498) groupCreateUIView;
        data_0217e2d4.playStyleChild |= 1;
    }
    basedUIView_initialize(&self->base);
    self->base.unk_04 = 2;
    self->rootView = &data_0217e2d4.playStyleBase;
    self->secondView = &data_0217e498;
    self->rootView->vfunc0();
    self->secondView->vfunc0();
    basedUIView_setRootView(&self->base, self->rootView);
    self->entryCount = 0;
    self->unk_5d = 0;
}

// playStyleSelUIView viewWillApper (0x020aac30): a pending selection with code 3 or 4 pushes the second view and returns;
// otherwise the pending flag clears, the saved entry is popped (or unk_5e cleared), and the title dialog is shown
void playStyleSelUIView_viewWillApper(PlayStyleSelUIView *self) {
    u8 *pending = &data_0217d30c;
    s32 isEmpty;

    if (*pending != 0) {
        s8 codeSigned = (s8)(((s8 *)((u8 *)&data_0217d23c))[0xd1] - 3);
        u8 code = (u8)codeSigned;

        if (code <= 1) {
            basedUIView_push_view((basedUIView *)data_0217e6f0, self->secondView);
            return;
        }
        *pending = 0;
    }
    isEmpty = (self->entryCount == 0);
    if (isEmpty) {
        self->unk_5e = 0;
    } else {
        self->unk_5e = 1;
        self->entryCount--;
        self->unk_5d = (u8)self->entries[self->entryCount];
    }
    if (func_02019968() == 0) {
        self->unk_5d = 1;
        knife_title_dialogDisp(0x7ef);
        return;
    }
    knife_title_dialogDisp(0x83b);
}
