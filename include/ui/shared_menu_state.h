#ifndef UI_SHARED_MENU_STATE_H
#define UI_SHARED_MENU_STATE_H

#include "types.h"

// Shared state storage used by the file, group, and name-entry menus.
extern u8 data_021806f0[];

// One text target of a UI view (0x34 bytes): where the text is drawn in the cell buffer
typedef struct UIViewTextTarget {
    s32 msgId;       // 0x00
    u8 unk_04[4];
    u8 *cellBase;    // 0x08: cell buffer + cellIndex * 0x20
    s32 cellIndex;   // 0x0c
    s32 column;      // 0x10: first column of the text (cells)
    s32 row;         // 0x14
    s32 height;      // 0x18
    s32 unk_1c;      // 2 for the name entry screen
    u8 unk_20[4];
    s16 offsetX;     // 0x24: pixel offset inside the first cell
    s16 offsetY;     // 0x26
    u8 unk_28[0x0c];
} UIViewTextTarget;

extern UIViewTextTarget nameEntryTextTargets[]; // 0x47 text targets of the name entry screen

#endif
