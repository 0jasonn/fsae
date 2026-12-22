#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/pane.h"
#include "ui/widget/pane_b_api.h"

// pane_b: functions Pane_visitNoop, Pane_getClassInfo, Picture_init (0x020b5840 to 0x020b5850), all matching.

// Pane_visitNoop(self, arg) (0x020b5840, provisional name): visit of the Pane, does nothing
extern "C" void Pane_visitNoop(Pane *self, void *arg);
void Pane_visitNoop(Pane *self, void *arg) {
}

// Pane_getClassInfo() (0x020b5844, provisional name): vtable slot 0 of Pane, returns the class info of Pane
void *Pane_getClassInfo(void) {
    return data_02126a60;
}

// Picture_init(self, spec, ctx) (0x020b5850, provisional name): constructor of Picture. The base Pane is built from spec,
// the item is the entry spec->id of the table of ctx
Pane *Picture_init(Pane *self, const PaneSpec *spec, const void *ctx) {
    Pane_init(self, spec, (void *)ctx);
    self->vtable = data_02126ac4;
    self->items = NULL;
    self->items = &((const PaneCtx *)ctx)->table->base[spec->id];
    self->itemCount = spec->count;
    return self;
}
