#ifndef UI_WIDGET_SLIDER_H
#define UI_WIDGET_SLIDER_H

#include "ui/widget/ui_element.h"
#include "engine/entity.h"

// What ItemsPanel_handleInput found in one frame
typedef struct SliderEvent {
    u8 select;     // 0x00
    u8 cancel;     // 0x01
    u8 back;       // 0x02
    u8 moved;      // 0x03
    u8 wrapped;    // 0x04
} SliderEvent;

extern "C" {
s32 ItemsPanel_handleInput(ItemsPanel *self, SliderEvent *event, const struct MenuInput *input);
void ItemsPanel_markSelectedRow(void *self, s32 selected);
s32 ItemsPanel_scrollToPage(ItemsPanel *self, s16 position);
s32 ItemsPanel_findHit(const ItemsPanel *self, s16 *pos); // rect_hit_rows.cpp: the child under pos, or -1
}

#endif
