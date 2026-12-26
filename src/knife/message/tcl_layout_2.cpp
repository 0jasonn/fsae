#include "engine/functions.h"
#include "knife/message/tcl_layout.h"

// TclText_DrawLines (0x020c68dc, provisional name): draws the text line by line from (x, y). Lines advance across the
// writing direction given by step; each line is moved along it to align it at the end or centre of width.
void TclText_DrawLines(const TclLayoutDrawer *self, s32 x, s32 y, s32 width, s32 palette, u32 flags, const u16 *text, TclLayoutStep step) {
    s32 line;
    s32 lineAdvance;
    s32 lineDx;
    s32 offset;
    const u16 *cursor;
    s32 lineDy;
    s32 lineX;
    s32 lineY;

    lineAdvance = self->lineSpacing + ((s8 *)self->source->data)[1];
    lineDx = lineAdvance * -step.dy;
    lineDy = lineAdvance * step.dx;
    line = 0;
    cursor = text;
    if (cursor != NULL) {
        do {
            lineX = x + line * lineDx;
            lineY = y + line * lineDy;
            if (flags & TCL_ALIGN_LINE_END) {
                offset = width - TextBox_MeasureSegment((u8 *)self->source, self->charSpacing, (u32)cursor, NULL);
                lineX += offset * step.dx;
                lineY += offset * step.dy;
            } else if (flags & TCL_ALIGN_LINE_CENTER) {
                offset = (width + 1) / 2 - (TextBox_MeasureSegment((u8 *)self->source, self->charSpacing, (u32)cursor, NULL) + 1) / 2;
                lineX += offset * step.dx;
                lineY += offset * step.dy;
            }
            TclText_DrawLine(self, lineX, lineY, palette, cursor, &cursor, step);
            line++;
        } while (cursor != NULL);
    }
}

// Size of the text block in pixels.
static inline TclTextSize MeasureText(const TclLayoutDrawer *self, const u16 *text) {
    TclTextSize size;
    size = TextBox_MeasureBlock(self->source, self->charSpacing, self->lineSpacing, (u32)text);
    return size;
}

// TclText_DrawBlock (0x020c6a2c, provisional name): draws the text with its box placed around (x, y) according to the alignment
// flags; step gives the writing direction.
void TclText_DrawBlock(const TclLayoutDrawer *self, s32 x, s32 y, s32 palette, u32 flags, const u16 *text, TclLayoutStep step) {
    TclTextSize box = MeasureText(self, text);
    s32 offset;
    if (flags & TCL_ALIGN_H_CENTER) {
        offset = -(box.width + 1) / 2;
        x += offset * step.dx;
        y += offset * step.dy;
    } else if (flags & TCL_ALIGN_H_END) {
        offset = -box.width;
        x += offset * step.dx;
        y += offset * step.dy;
    }
    if (flags & TCL_ALIGN_V_CENTER) {
        offset = -(box.height + 1) / 2;
        x += offset * -step.dy;
        y += offset * step.dx;
    } else if (flags & TCL_ALIGN_V_END) {
        offset = -box.height;
        x += offset * -step.dy;
        y += offset * step.dx;
    }
    TclText_DrawLines(self, x, y, box.width, palette, flags, text, step);
}

// TclText_DrawBlockAligned (0x020c6b50): moves the origin along the cross direction to align the block within
// a box of the given height (end or centre), then draws the lines.
void TclText_DrawBlockAligned(TclLayoutDrawer *self, s32 x, s32 y, s32 width, s32 height, s32 palette, u32 flags, const u16 *text, TclLayoutStep step) {
    s32 offset;

    if (flags & TCL_ALIGN_BOX_V_END) {
        offset = height - TextBox_MeasureHeight(self->source, self->lineSpacing, text);
        x += offset * -step.dy;
        y += offset * step.dx;
    } else if (flags & TCL_ALIGN_BOX_V_CENTER) {
        offset = (height + 1) / 2 - (TextBox_MeasureHeight(self->source, self->lineSpacing, text) + 1) / 2;
        x += offset * -step.dy;
        y += offset * step.dx;
    }
    TclText_DrawLines(self, x, y, width, palette, flags, text, step);
}
