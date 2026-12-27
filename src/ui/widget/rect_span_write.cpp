#include "ui/widget/menu_update_backgrounds.h"
#include "ui/widget/menu.h"

// Provisional ring-buffer view. Split each write at the 0x100-row boundary.
void MenuList_writeRows(void *owner, const s16 *pos, MenuSpanCallback writeSpan) {
    MenuList *self = (MenuList *)owner;
    s16 start = self->viewTop;
    s16 end = self->drawnTop;
    s16 limit = self->drawnBottom;
    s16 lo;
    s16 hi;
    s32 mask;
    s32 index;
    s32 width;
    s32 span;

    if (end <= start) {
        hi = start + pos[1];
        s16 clippedEnd = end + pos[1];
        if (limit <= clippedEnd) {
            clippedEnd = limit;
        }
        lo = start + pos[0];
        if (clippedEnd <= lo) {
            clippedEnd = lo;
        }
        lo = clippedEnd;
    } else {
        lo = start + pos[0];
        hi = end + pos[0];
    }

    width = (s16)(hi - lo);
    mask = self->bufferHeight - 1;
    index = lo & mask;
    if (width <= 0) {
        return;
    }
    do {
        span = 0x100 - (index & 0xff);
        if (width <= span) {
            span = width;
        }
        writeSpan((u8 *)self->buffer + ((index * self->bufferWidth) * 2),
                  (index & 0xff) << 9, span << 9);
        width -= span;
        index = (index + span) & mask;
    } while (width > 0);
}
