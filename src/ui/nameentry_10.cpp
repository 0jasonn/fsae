#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/view_construction.h"

// Functions in this file (original names from the debug build):
//   nameEntryUIView::jpMojiCheck(unsigned short) (0x020af978)

extern "C" {
s32 nameEntryUIView_IsDakuonConvertable(void *self, u16 ch);
s32 nameEntryUIView_IsHandakuonConvertable(void *self, u16 ch);
u16 nameEntryUIView_DakuonConvert(void *self, u16 ch);
u16 nameEntryUIView_HandakuonConvert(void *self, u16 ch);
}

// nameEntryUIView::jpMojiCheck (0x020af978): when the character is the voiced (0x309b) or semi-voiced (0x309c) sound
// mark, combines it with the last character of the name; other characters are returned unchanged
u16 nameEntryUIView_jpMojiCheck(void *selfv, u16 ch) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    u16 last;
    u16 result;

    if (ch != 0x309b && ch != 0x309c) {
        return ch;
    }
    if (self->nameLength == 0) {
        return 0;
    }
    last = self->name[self->nameLength - 1];
    if (ch == 0x309c) {
        if (nameEntryUIView_IsHandakuonConvertable(self, last) == 0) {
            return 0;
        }
        result = nameEntryUIView_HandakuonConvert(self, last);
    } else {
        if (nameEntryUIView_IsDakuonConvertable(self, last) == 0) {
            return 0;
        }
        result = nameEntryUIView_DakuonConvert(self, last);
    }
    self->nameLength = self->nameLength - 1;
    return result;
}
