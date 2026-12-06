#ifndef UI_WIDGET_TEXT_BOX_PANE_H
#define UI_WIDGET_TEXT_BOX_PANE_H
#include "ui/widget/pane.h"

// These resource-backed pointers are borrowed: the layout and text chunks must remain alive.
typedef struct TextBoxSpec {
    u8 header[8];
    s16 x, y, w, h;
    u16 textIndex;
    u16 field12;
    s16 field14, field16, field18, field1a;
    u16 field1c;
    u8 field1e, flags;
    s16 field20, field22, field24, field26;
    u8 entries[1];
} TextBoxSpec;

typedef struct TextBoxPane : PaneBase {
    const void *text;
    s16 field24, field26;
    u16 field28;
    s16 field2a, field2c, field2e, field30;
    const void *entries;
    u16 field38;
    u8 field3a;
    s16 field3c, field3e, field40, field42;
    struct { u8 mode : 2; u8 reserved : 6; } flags;
} TextBoxPane;
extern u8 data_02126b48[];
#endif
