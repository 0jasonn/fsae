#include "engine/functions.h"
#include "ui/widget/ui_element.h"

extern u8 scrollButtonVtable[];

// ScrollButton_init (provisional name): constructor of ScrollButton
void *ScrollButton_init(void *selfv) {
    ScrollButton *self = (ScrollButton *)selfv;

    UIPanel_init(self);
    *(void **)self = scrollButtonVtable;
    self->pressedIndex = -1;
    self->contentHeight = 0;
    self->viewHeight = 0;
    self->scrollY = 0;
    return self;
}
