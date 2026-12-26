#include "engine/functions.h"
#include "ui/widget/pane.h"

// Window_init(self, owner, spec, ctx) (provisional): constructor of Window. The base Pane is built from spec, the item
// array is allocated and each item takes the table entry and the kind of the matching record
extern "C" Pane *Window_init(Pane *self, void *owner, const PaneSpec *spec, void *ctx) {
    s32 i;
    Pane_init(self, spec, ctx);
    self->vtable = data_02126b00;
    self->fillColor = spec->id;
    self->itemCount = 0;
    self->items = NULL;
    if (spec->count != 0) {
        Window_allocItems(self, owner, spec->count);
        for (i = 0; i < self->itemCount; i++) {
            const PaneRecord *record = &spec->records[i];
            ((PaneItem *)self->items)[i].source = &((PaneCtx *)ctx)->table->base[record->id];
            ((PaneItem *)self->items)[i].kind = record->kind;
        }
    }
    return self;
}
