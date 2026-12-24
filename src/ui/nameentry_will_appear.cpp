#include "engine/functions.h"
#include "ui/nameentryui.h"
#include "global.h"
#include "ui/view_construction.h"
#include "ui/setuptext.h"
#include "ui/widget/uiobject.h"
#include "knife/app/knife_app.h"
#include "ui/fileselui.h"

extern u8 data_021806f0[];
#define CTRL ((FileSelUIViewCtrl *)data_0217e6f0)

// Stops the move of o and places it at p (whole pixels)
static inline void SetPos(UIObject *o, const UIPos2 &p) {
    o->durationFP = 0;
    o->pos.x = p.x << 12;
    o->pos.y = p.y << 12;
}

// nameEntryUIView::viewWillApper (0x020ae634): clears the input state, sets up the text renderer and puts the
// selection cursor on the selected entry
void nameEntryUIView_viewWillApper(nameEntryUIView *self) {
    u8 *obj = (u8 *)self;
    s32 language;

    obj[0x49] = 0;
    obj[0x42] = 0;
    *(u16 *)(obj + 0x4a) = 0;
    obj[0x46] = 0;
    obj[0x44] = 0;
    obj[0x45] = 0;
    obj[0x48] = 0;
    MI_CpuFill8(obj + 0x34, 0, 0xe);
    language = KnifeApp_getCurrentLanguage(KnifeApp_getInstance());
    MIi_CpuClearFast(0, (void *)*(u32 *)(data_021806f0 + 0x6b4), 0x8000);
    *(u32 *)(data_0212510c + 0x38) = *(u32 *)(data_021806f0 + 0x6ac);
    Knife::Message::SetupTextRenderer((const Knife::Message::TextRenderSceneInfo *)data_0212510c, (Knife::Message::Language)language, (Knife::Message::IExTextGetter *)(KnifeTextProvider *)self);
    UIPos2 p = nameEntryUIView_getPosFromSelIndex(self);
    SetPos(&CTRL->uiObjects[25], p);
    CTRL->uiObjects[25].active = 2;
    CTRL->uiObjects[37].active = 2;
    *(volatile u32 *)0x4001000 = (*(volatile u32 *)0x4001000 & ~0x1f00) | 0x1900;
}
