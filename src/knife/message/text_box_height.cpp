#include "engine/functions.h"
#include "global.h"
#include "knife/message/tcl_layout.h"

// NNSi_G2dFontGetTextHeight (0x020c5020): number of lines (1 plus each newline) times the line height, without the spacing
// after the last line.
s32 NNSi_G2dFontGetTextHeight(TclTextSource *source, s32 lineSpacing, const u16 *text) {
    const u16 *cursor;
    s32 lines;
    u16 (*reader)(const u16 **);
    reader = source->readChar;
    cursor = text;
    TclTextSize size = { 0, 0 }; // unused, but the original zeroes it
    u16 c;

    lines = 1;
    while ((c = reader(&cursor)) != 0) {
        if (c == '\n') {
            lines++;
        }
    }
    return lines * (lineSpacing + source->data->lineHeight) - lineSpacing;
}
