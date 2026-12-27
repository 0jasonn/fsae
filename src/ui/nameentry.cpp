#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/baseduiview.h"
#include "ui/shared_menu_state.h"
#include "knife/message/text_tokenizer.h"
#include "ui/view_construction.h"
#include "ui/fileselui.h"

// Functions in this file (original names from the debug build):
//   nameEntryUIView::getText(Knife::Message::Text*, unsigned long, Knife::Message::Language) (0x020ae558),
//   nameEntryUIView::initialize() (0x020ae5bc)

extern "C" {
u32 Knife_Message_getCESObject_021770b4(const void *a);
const void *Knife_Comm_selectDataTable(s32 unused, s32 flag);
}


extern "C" s32 nameEntryUIView_getText(void *self, Knife::Message::Text *out, u32 index, s32 language);
extern "C" void nameEntryUIView_initialize(nameEntryUIView *self);

// nameEntryUIView::getText (0x020ae558): ids 0x2328 to 0x232d are the name characters of the view, other ids come from the
// table of the character set
s32 nameEntryUIView_getText(void *selfv, Knife::Message::Text *out, u32 index, s32 language) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    s32 slot;
    u32 handle;
    const u16 *str;
    const u16 *table;

    slot = (s32)index - 0x2328;
    if (slot >= 0 && slot < 6) {
        handle = Knife_Message_getCESObject_021770b4(self);
        str = &self->name[slot];
    } else {
        table = (const u16 *)Knife_Comm_selectDataTable((s32)self, self->charSet);
        handle = Knife_Message_getCESObject_021770b4(table);
        str = table + (slot - 6);
    }
    out->ces = (Knife::Message::ICharacterEncodingScheme *)handle;
    out->data = str;
    out->size = 2;
    return 1;
}

// nameEntryUIView::initialize (0x020ae5bc): initialises the base view, the flags and the 0x47 name entries
void nameEntryUIView_initialize(nameEntryUIView *self) {
    u32 off;
    u32 i;
    u8 *el;
    u32 value;
    UIViewTextTarget *item;

    basedUIView_initialize((basedUIView *)self);
    self->viewId = 5;
    self->exitState = 0;
    self->selIndex = 0;
    self->charSet = 0;
    self->group = 0;
    el = (u8 *)fileSelCtrl.bgCharBuffer;
    off = 0;
    for (i = 0; i < 0x47; i++) {
        value = off + 0x240;
        item = &nameEntryTextTargets[i];
        item->cellIndex = value;
        item->height = 2;
        item->unk_1c = 2;
        item->cellBase = el + (value << 5);
        off += 4;
    }
}
