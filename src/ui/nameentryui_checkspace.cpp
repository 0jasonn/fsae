#include "engine/functions.h"
#include "global.h"
#include "ui/nameentryui_checkspace.h"
#include "ui/view_construction.h"

// nameEntryUIView::checkSpace() const (0x020af344): returns 1 when any of the entered characters (the count
// is a signed byte) is not a space (0x20). The count is read again every pass (volatile access).
s32 nameEntryUIView_checkSpace(void *selfv) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    u32 i;

    for (i = 0; i < (u32) * (volatile s8 *)&self->nameLength; i++) {
        if (self->name[i] != 0x20) {
            return 1;
        }
    }
    return 0;
}
