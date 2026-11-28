#include "ui/widget/ctrl_select.h"
#include "ui/widget/ctrl_scroll.h"
#include "ui/widget/menu.h"

extern "C" void func_020bb788(void *ptr, u16 mode) {
    CtrlSelectObj *self = (CtrlSelectObj *)ptr;
    self->mode = mode;
    switch (mode) {
    case 0:
        self->sideTargetX = 0x89;
        ((CtrlPanel *)self->unk_8c)->setSelected(0);
        ((CtrlPanel *)self->unk_90)->setSelected(1);
        break;
    case 2:
        self->sideTargetX = 0x89;
        ((CtrlPanel *)self->unk_8c)->setSelected(0);
        ((CtrlPanel *)self->unk_90)->setSelected(0);
        break;
    case 1:
        self->sideTargetX = 0;
        ((CtrlPanel *)self->unk_8c)->setSelected(1);
        ((CtrlPanel *)self->unk_90)->setSelected(0);
        break;
    }
    if (self->sideTargetX != ((CtrlPanel *)self->sliderB)->x)
        Menu_AcquirePoolEntry(self->pool, 3, 0x80);
    else
        Ctrl_setStateValue(self);
}

