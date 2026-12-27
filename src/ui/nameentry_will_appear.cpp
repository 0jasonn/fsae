#include "engine/functions.h"
#include "ui/nameentryui.h"
#include "global.h"
#include "ui/view_construction.h"
#include "ui/setuptext.h"
#include "ui/widget/uiobject.h"
#include "knife/app/knife_app.h"
#include "ui/fileselui.h"

#define CTRL (&fileSelCtrl)

// Stops the move of o and places it at p (whole pixels)
static inline void SetPos(UIObject *o, const UIPos2 &p) {
    o->durationFP = 0;
    o->pos.x = p.x << 12;
    o->pos.y = p.y << 12;
}

// nameEntryUIView::viewWillApper (0x020ae634): clears the input state, sets up the text renderer and puts the
// selection cursor on the selected entry
void nameEntryUIView_viewWillApper(nameEntryUIView *self) {
    s32 language;

    self->exitState = 0;
    self->nameLength = 0;
    self->selIndex = 0;
    self->group = 0;
    self->cursorMove = 0;
    self->blinkTimer = 0;
    self->redrawTimer = 0;
    MI_CpuFill8(self->name, 0, sizeof(self->name));
    language = KnifeApp_getCurrentLanguage(KnifeApp_getInstance());
    MIi_CpuClearFast(0, fileSelCtrl.bgCharBuffer, 0x8000);
    nameEntryTextSceneInfo.objBuffers[1] = fileSelCtrl.bg1ScreenBuffer;
    Knife::Message::SetupTextRenderer(&nameEntryTextSceneInfo, (Knife::Message::Language)language, (Knife::Message::IExTextGetter *)(KnifeTextProvider *)self);
    UIPos2 p = nameEntryUIView_getPosFromSelIndex(self);
    SetPos(&CTRL->uiObjects[25], p);
    CTRL->uiObjects[25].priority = 2;
    CTRL->uiObjects[37].priority = 2;
    *(volatile u32 *)0x4001000 = (*(volatile u32 *)0x4001000 & ~0x1f00) | 0x1900;
}
