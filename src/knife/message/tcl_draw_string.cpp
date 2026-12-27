#include "engine/functions.h"
#include "knife/message/tcl_layout.h"

// TextCanvas_DrawLine (0x020c6828): draws the characters of text up to a 0 or a newline, moving by the advance plus the
// character spacing along step for each one; next receives the position after a newline, or NULL
void TextCanvas_DrawLine(const TclLayoutDrawer *self, s32 x, s32 y, s32 palette, const u16 *text, const u16 **next, TclLayoutStep step) {
    TclTextSource *source = self->source;
    const u16 *cursor = text;
    u16 (*readChar)(const u16 **cursor) = source->readChar;
    s32 spacing = self->charSpacing;
    u16 ch;
    s32 advance;

    ch = readChar(&cursor);
    while (ch != 0) {
        if (ch == 0x0a) {
            break;
        }
        advance = spacing + NNS_G2dCharCanvasDrawChar(self->renderer, source, x, y, palette, ch);
        x += advance * step.dx;
        y += advance * step.dy;
        ch = readChar(&cursor);
    }
    if (next != NULL) {
        *next = (ch == 0x0a) ? cursor : NULL;
    }
}
