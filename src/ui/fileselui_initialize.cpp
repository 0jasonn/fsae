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
    self->baseView = &data_0217e2d4.fileSelectBase;
    self->modeSelView = &data_0217e434;
    self->nameEntryView = &data_0217e384;
    self->base.viewId = 0;
    self->baseView->vfunc0();
    self->modeSelView->vfunc0();
    self->nameEntryView->vfunc0();
    self->cursor = multiSioSelect.index;
    self->state = 0;
    self->savedStateCount = 0;
    self->needsRedraw = 0;
    SoundReq(0x193);
    fsLoadFiles();
    basedUIView_setRootView(&self->base, self->baseView);
}
