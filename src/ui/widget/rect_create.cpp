#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/rect_create.h"

extern u8 scrollIndicatorVtable[];

void *ScrollIndicator_init(ScrollIndicator *self) {
    UIPanel_init((void *)self);
    *(void **)self = scrollIndicatorVtable;
    self->contentHeight = 0;
    self->viewHeight = 0;
    self->scrollY = 0;
    return self;
}
