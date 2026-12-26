#include "ui/widget/ctrl_select.h"
#include "ui/widget/ctrl_scroll.h"
#include "ui/widget/menu.h"

extern "C" void Ctrl_setMode(void *ptr, u16 mode) {
    CtrlSelectObj *self = (CtrlSelectObj *)ptr;
    self->mode = mode;
    switch (mode) {
    case 0:
        self->sideTargetX = 0x89;
        ((CtrlPanel *)self->showListButton)->setSelected(0);
        ((CtrlPanel *)self->showSubListButton)->setSelected(1);
        break;
    case 2:
        self->sideTargetX = 0x89;
        ((CtrlPanel *)self->showListButton)->setSelected(0);
        ((CtrlPanel *)self->showSubListButton)->setSelected(0);
        break;
    case 1:
        self->sideTargetX = 0;
        ((CtrlPanel *)self->showListButton)->setSelected(1);
        ((CtrlPanel *)self->showSubListButton)->setSelected(0);
        break;
    }
    if (self->sideTargetX != ((CtrlPanel *)self->sliderB)->x)
        Menu_AcquirePoolEntry(self->pool, 3, 0x80);
    else
        Ctrl_setStateValue(self);
}
