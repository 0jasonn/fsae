#include "engine/functions.h"
#include "ui/widget/uiobj_init.h"
#include "engine/arc_resource_accessor.h"

// ArcResourceAccessor_ctor (0x020b7218): constructor, no root directory and no variant.

extern u8 arcResourceAccessorVtable[];

void *ArcResourceAccessor_ctor(void *selfv) {
    ArcResourceAccessor *self = (ArcResourceAccessor *)selfv;

    ResourceAccessor_ctor(self);
    self->vtable = arcResourceAccessorVtable;
    self->variant = 0;
    self->isAttached = 0;
    return self;
}
