#ifndef UI_WIDGET_SLIDER_H
#define UI_WIDGET_SLIDER_H

#include "ui/widget/rect_flags.h"
#include "engine/entity.h"

typedef struct SliderChild {
    void *vtable;          // 0x00
    u8 unk_04[0xc];
    RectFlagBits flags;    // 0x10
    u8 unk_11[0x29 - 0x11];
    u8 selected;          // 0x29: selection flag of a visible row
} SliderChild;

typedef struct Slider {
    u8 unk_00[4];
    s16 posX;               // 0x04
    s16 posY;               // 0x06
    s16 sizeX;              // 0x08
    s16 sizeY;              // 0x0a
    u8 unk_0c[4];
    RectFlagBits flags;     // 0x10: bit 0 freezes the slider
    u8 unk_11[3];
    SliderChild **children; // 0x14
    u16 childCount;         // 0x18
    u8 unk_1a[2];
    s32 textSources;             // 0x1c
    u8 unk_20[2];
    s16 scaled;             // 0x22: position * step
    volatile u16 step;      // 0x24: also the visible row count, read again for ring indexing
    s16 position;           // 0x26
    u16 count;              // 0x28
    s16 selectedIndex;      // 0x2a: -1 when no item is selected
    s16 heldChild;          // 0x2c: the child the pen was put down on, -1 when none
    u8 unk_2e[2];
    SliderChild **rows;     // 0x30: visible children in the row ring
    s16 *rowItems;          // 0x34: item shown by each row, 0xffff (-1) when none
    s16 scroll;             // 0x38: input is ignored until it reaches result
    s16 result;             // 0x3a
    u8 enabled;              // 0x3c
} Slider;

// What Slider_handleInput found in one frame
typedef struct SliderEvent {
    u8 select;     // 0x00
    u8 cancel;     // 0x01
    u8 back;       // 0x02
    u8 moved;      // 0x03
    u8 wrapped;    // 0x04
} SliderEvent;

extern "C" {
s32 Slider_handleInput(Slider *self, SliderEvent *event, const struct MenuInput *input);
void SliderRing_setSelectedChild(void *self, s32 selected);
s32 Slider_setPositionChecked(Slider *self, s16 position);
s32 Slider_findHitChild(const Slider *self, s16 *pos); // rect_hit_rows.cpp: the child under pos, or -1
}

#endif
