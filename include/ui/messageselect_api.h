#ifndef UI_MESSAGESELECT_API_H
#define UI_MESSAGESELECT_API_H

// Functions defined in src/game/messageselect*.cpp.

#include "engine/entity.h"

typedef struct KnifeMessageSelectItem {
    u32 value;   // 0x00 (+8 of the list)
    u32 label;   // 0x04 (+0xc of the list)
} KnifeMessageSelectItem;

// Select list state (Knife::Message::MessageSelect, original name of the class)
typedef struct KnifeMessageSelect {
    u8 state;                       // 0x00: 0 idle, 1 counting down, 2 waiting for a key, 3 choice made
    u8 cursor;                      // 0x01
    u8 inputDelay;                  // 0x02: countdown of state 1, 10 after setup
    u8 count;                       // 0x03: number of items
    s8 selected;                    // 0x04: selected entry
    u8 mode;                        // 0x05: third argument of setup
    u8 result;                      // 0x06: the choice
    s8 visible;                     // 0x07: 1 while the list is shown
    KnifeMessageSelectItem items[0x10]; // 0x08
} KnifeMessageSelect;

extern "C" {
void Knife_Message_MessageSelect_init(void *a);
void Knife_Message_MessageSelect_update(void *self);
}

#endif
