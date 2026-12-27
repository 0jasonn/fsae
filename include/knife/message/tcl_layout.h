#ifndef KNIFE_MESSAGE_TCL_LAYOUT_H
#define KNIFE_MESSAGE_TCL_LAYOUT_H

#include "types.h"
#include "knife/message/tcl_text.h"
#include "knife/message/text_box_api.h"

// Layout flags of the TCL text layer (TextCanvas_DrawText / DrawBlockAligned / DrawLines)
#define TCL_ALIGN_BOX_V_CENTER 0x80
#define TCL_ALIGN_BOX_V_END    0x100
#define TCL_ALIGN_H_CENTER     0x10
#define TCL_ALIGN_H_END        0x20
#define TCL_ALIGN_V_CENTER     0x02
#define TCL_ALIGN_V_END        0x04
#define TCL_ALIGN_LINE_END     0x800
#define TCL_ALIGN_LINE_CENTER  0x400

// Drawer of the TCL layout layer: the character source and the spacing added between characters and lines.
typedef struct TclLayoutDrawer {
    void *renderer;            // 0x00
    TclTextSource *source;     // 0x04
    s32 charSpacing;           // 0x08
    s32 lineSpacing;           // 0x0c
} TclLayoutDrawer;

// Direction in which text advances (-1, 0 or 1 per axis); passed by value
typedef struct TclLayoutStep {
    s8 dx;
    s8 dy;
} TclLayoutStep;

typedef struct TclTextSize {
    s32 width;
    s32 height;
} TclTextSize;

extern "C" {
TclTextSize NNSi_G2dFontGetTextRect(TclTextSource *source, s32 charSpacing, s32 lineSpacing, u32 state);
s32 NNSi_G2dFontGetTextHeight(TclTextSource *source, s32 lineSpacing, const u16 *text);
void TextCanvas_DrawLine(const TclLayoutDrawer *self, s32 x, s32 y, s32 palette, const u16 *text, const u16 **next, TclLayoutStep step);
void TextCanvas_DrawLines(const TclLayoutDrawer *self, s32 x, s32 y, s32 width, s32 palette, u32 flags, const u16 *text, TclLayoutStep step);
void TextCanvas_DrawText(const TclLayoutDrawer *self, s32 x, s32 y, s32 palette, u32 flags, const u16 *text, TclLayoutStep step);
void TextCanvas_DrawTextRect(TclLayoutDrawer *self, s32 x, s32 y, s32 width, s32 height, s32 palette, u32 flags, const u16 *text, TclLayoutStep step);
}

#endif
