#include "ui/widget/ctrl_select.h"
#include "ui/widget/ctrl_scroll.h"
#include "ui/widget/menu.h"

extern "C" void ManualTocPanel_setMode(void *ptr, u16 mode) {
    ManualTocPanel *self = (ManualTocPanel *)ptr;
    self->mode = mode;
    switch (mode) {
    case 0:
        self->sideTargetX = 0x89;
        self->showListButton->setEnabled(0);
        self->showSubListButton->setEnabled(1);
        break;
    case 2:
        self->sideTargetX = 0x89;
        self->showListButton->setEnabled(0);
        self->showSubListButton->setEnabled(0);
        break;
    case 1:
        self->sideTargetX = 0;
        self->showListButton->setEnabled(1);
        self->showSubListButton->setEnabled(0);
        break;
    }
    if (self->sideTargetX != self->subPages->offsetX)
        Menu_AcquirePoolEntry(self->soundPool, 3, 0x80);
    else
        ManualTocPanel_updateOffsetTarget(self);
}
