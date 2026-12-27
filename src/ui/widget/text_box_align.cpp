#include "engine/functions.h"
#include "ui/widget/text_box_pane.h"

// The explicit branches preserve the three return blocks in the original selectors.
s32 TextBox_getHorizontalAlignment(void *self) {
    u8 alignment = ((TextBoxPane *)self)->align & 0xf;

    if (alignment == 0) {
        goto zero;
    }
    if (alignment == 1) {
        goto one;
    }
    if (alignment == 2) {
        goto two;
    }
zero:
    return 0;
one:
    return 1;
two:
    return 2;
}

// Vertical alignment of the text box from the high nibble of align: 0, 1 or 2 (0 for other values).
s32 TextBox_getVerticalAlignment(void *self) {
    u8 alignment = ((TextBoxPane *)self)->align >> 4;

    if (alignment == 0) {
        goto zero;
    }
    if (alignment == 1) {
        goto one;
    }
    if (alignment == 2) {
        goto two;
    }
zero:
    return 0;
one:
    return 1;
two:
    return 2;
}

// Resolves the alignment flag (0x020b7028). A zero flag selects the fallback.
s32 TextBox_getAlignment(void *self) {
    u32 alignment;

    alignment = ((TextBoxPane *)self)->flags.mode;
    switch (alignment) {
    case 0:
    default:
        return TextBox_getHorizontalAlignment(self);
    case 1:
        return 0;
    case 2:
        return 1;
    case 3:
        return 2;
    }
}
