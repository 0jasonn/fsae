#ifndef UI_WIDGET_RECT_FLAGS_H
#define UI_WIDGET_RECT_FLAGS_H

#include "types.h"

// Shared rectangle flag byte: bit 0 freezes bounds, bit 2 records a hit.
typedef struct RectFlagBits {
    u8 frozen : 1;
    u8 unk_bit1 : 1;
    u8 hit : 1;
    u8 rest : 5;
} RectFlagBits;

#endif
