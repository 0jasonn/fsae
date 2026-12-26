#ifndef UI_WIDGET_TEXT_BOX_PANE_H
#define UI_WIDGET_TEXT_BOX_PANE_H
#include "ui/widget/pane.h"

// These resource-backed pointers are borrowed: the layout and text chunks must remain alive.
typedef struct TextBoxSpec {
    u8 header[8];
    s16 x, y, w, h;
    u16 textIndex;
    u16 lineCount;
    s16 field14, fontIndex, charSpacing, lineGap;
    u16 color;
    u8 align, flags;
    s16 marginLeft, marginRight, marginTop, marginBottom;
    u8 entries[1];
} TextBoxSpec;

typedef struct TextBoxPane : PaneBase {
    const void *text;
    s16 contentWidth, contentHeight;
    u16 color;
    s16 field2a, fontIndex, lineGap, charSpacing;
    const void *entries;
    u16 lineCount;
    u8 align;
    s16 marginLeft, marginRight, marginTop, marginBottom;
    struct { u8 mode : 2; u8 reserved : 6; } flags;
} TextBoxPane;
extern u8 textBoxVtable[];
#endif
