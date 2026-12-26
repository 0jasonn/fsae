#include "engine/functions.h"
#include "ui/groupcreateui.h"
#include "ui/view_construction.h"
#include "ui/groupselectuiview.h"

// Recognize standard non-allocating placement construction in this fixed storage.
#pragma use_simple_stdpnew on

inline void *operator new(size_t, void *storage) throw() {
    return storage;
}

// groupCreateUIView_initialize (0x020ab524): constructs the two static child views once, initialises the base view and
// sets the root view
void groupCreateUIView_initialize(GroupCreateUIView *self) {
    if ((data_0217e2d4.groupCreateChild & 1) == 0) {
        ::new (&data_0217e4fc) groupSelectUIView;
        data_0217e2d4.groupCreateChild |= 1;
    }
    if ((data_0217e2d4.groupCreateRoot & 1) == 0) {
        ::new (&data_0217e2d4.groupCreateBase) basedUIView;
        data_0217e2d4.groupCreateRoot |= 1;
    }
    basedUIView_initialize(&self->base);
    self->rootView = &data_0217e2d4.groupCreateBase;
    self->secondView = (basedUIView *)(UIView *)&data_0217e4fc;
    self->rootView->vfunc0();
    self->secondView->vfunc0();
    self->base.viewId = 3;
    basedUIView_setRootView(&self->base, self->rootView);
    self->cursor = 0;
    self->hasConnectError = 0;
    self->timer = 0;
    self->state = 0;
    self->entryCount = 0;
}

#pragma use_simple_stdpnew reset
