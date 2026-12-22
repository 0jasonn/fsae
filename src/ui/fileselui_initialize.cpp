#include "engine/functions.h"
#include "engine/multisio_save.h"
#include "game/fs_api.h"
#include "ui/fileselui_view.h"
#include "ui/view_construction.h"

// Functions in this file:
//   fileSelUIView_initialize (0x020a74fc)

// Recognize standard non-allocating placement construction in this fixed storage.
#pragma use_simple_stdpnew on

inline void *operator new(size_t, void *storage) throw() {
    return storage;
}

// Constructs the local static child views once, links them to the view and requests the file select music
void fileSelUIView_initialize(FileSelUIView *self) {
    if ((data_0217e2d4.fileSelectChild & 1) == 0) {
        ::new (&data_0217e384) nameEntryUIView;
        data_0217e2d4.fileSelectChild |= 1;
    }
    if ((data_0217e2d4.fileSelectRoot & 1) == 0) {
        ::new (&data_0217e2d4.fileSelectBase) basedUIView;
        data_0217e2d4.fileSelectRoot |= 1;
    }
    if ((data_0217e2d4.fileSelectMode & 1) == 0) {
        ::new (&data_0217e434) modeSelUIView;
        data_0217e2d4.fileSelectMode |= 1;
    }
    basedUIView_initialize(&self->base);
    self->objA = &data_0217e2d4.fileSelectBase;
    self->objB = &data_0217e434;
    self->objC = &data_0217e384;
    self->base.unk_04 = 0;
    self->objA->vfunc0();
    self->objB->vfunc0();
    self->objC->vfunc0();
    self->flag40 = multiSioSelect.index;
    self->flag41 = 0;
    self->value48 = 0;
    self->flag43 = 0;
    SoundReq(0x193);
    fsLoadFiles();
    basedUIView_setRootView(&self->base, self->objA);
}
