#include "ui/modeselui_view.h"

// Recognize standard non-allocating placement construction in this fixed storage.
#pragma use_simple_stdpnew on

inline void *operator new(size_t, void *storage) throw() {
    return storage;
}

void modeSelUIView_initialize(ModeSelUIView *self) {
    if ((uiViewGuards.modeSelectPlayStyle & 1) == 0) {
        ::new (&modeSelPlayStyleView) playStyleSelUIView;
        uiViewGuards.modeSelectPlayStyle |= 1;
    }

    basedUIView_initialize(&self->base);
    self->child = &modeSelPlayStyleView;
    self->cursor = 0;
    self->state = 0;
    self->needsRedraw = 0;
    self->base.viewId = 1;
    self->child->vfunc0();
    self->savedPosYCount = 0;
}

#pragma use_simple_stdpnew reset
