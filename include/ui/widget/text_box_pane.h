#ifndef UI_WIDGET_TEXT_BOX_PANE_H
#define UI_WIDGET_TEXT_BOX_PANE_H
#include "ui/widget/pane.h"

// These resource-backed pointers are borrowed: the layout and text chunks must remain alive.
typedef struct TextBoxSpec {
    u8 header[8];
    s16 x, y, w, h;
    u16 textIndex;
    u16 lineCount;
    s16 field14, fontSize, charSpacing, lineGap;
    u16 color;
    u8 align, flags;
    s16 marginLeft, marginRight, marginTop, marginBottom;
    u8 entries[1];
} TextBoxSpec;

// One line of the text: its size, the offset of its first glyph and its length
typedef struct TextBoxLine {
    s16 width;
    s16 height;
    s16 offsetY;
    u16 length;
} TextBoxLine;

// The text pane (class TextBox of the library)
typedef struct TextBoxPane : PaneBase {
    /* 20 */ const u16 *text;
    /* 24 */ s16 contentWidth;  // of the widest line
    /* 26 */ s16 contentHeight; // of all lines with the gaps
    /* 28 */ u16 color;
    /* 2a */ s16 field2a;
    /* 2c */ s16 fontSize;      // DrawInfo_getFont picks one of three fonts by it
    /* 2e */ s16 lineGap;
    /* 30 */ s16 charSpacing;
    /* 34 */ TextBoxLine *lines;
    /* 38 */ u16 lineCount;
    /* 3a */ u8 align;
    /* 3c */ s16 marginLeft;
    /* 3e */ s16 marginRight;
    /* 40 */ s16 marginTop;
    /* 42 */ s16 marginBottom;
    /* 44 */ union {
        struct {
            u8 mode : 2;
            u8 reserved : 6;
        } flags;
        u8 lineAlign;
    };
} TextBoxPane;
extern u8 textBoxVtable[];
#endif
