#ifndef KNIFE_MESSAGE_SELECTIONDIALOG_H
#define KNIFE_MESSAGE_SELECTIONDIALOG_H

#include "engine/entity.h"

// One selectable entry of the selection dialog: the cell position of its first tile (32 cells per row)
typedef struct KnifeSelectEntry {
    s32 cellX;
    s32 cellY;
} KnifeSelectEntry;

// Selection dialog (Knife::Message::selectionDialog). Only the fields the functions matched so far use are named.
typedef struct KnifeSelectDialog {
    u8 selectState;     // 0x00: state of the entry selection, 3 once the choice is made
    u8 unk_01[0x02];
    u8 count;           // 0x03: number of entries
    s8 selected;        // 0x04: index of the selected entry
    u8 unk_05;
    u8 result;          // 0x06: the choice, returned by getResult while the state is 6
    u8 visible;         // 0x07: 1 while the dialog is shown
    KnifeSelectEntry entries[4]; // 0x08
    u8 msgScrn[0x38];   // 0x28: copy of the message screen info
    u16 *entryTiles;    // 0x60: tile buffer the entries are written to
    u16 msgId;
    s8 visibleRequest; // 0x66: requested visibility (setVisible)
    s8 state;           // 0x67: 0 idle, 6 finished, others while open or closing
    u8 initialSelection;
    u8 unk_69;
    u8 highlightPalette;
    u8 unk_6b[0x6e - 0x6b];
    s16 offsetY;        // 0x6e: y of the frame (tiles)
    s16 widthCells;
    s16 heightCells;
    s16 timer;          // 0x74: animation time, 0x1000 when complete
    s16 speed;          // 0x76
    u32 fillColor;
} KnifeSelectDialog;

// Half the frame size with its border, in tiles
static inline s32 HalfCells(s16 size) {
    return size / 2 + 1;
}

// Frame size at the animation time (0x1000: full size)
static inline s16 ScaleSize(s16 value, s16 time) {
    return (value * time) >> 12;
}

extern "C" {
void Knife_Message_selectionDialog_close(void *a);
void Knife_Message_selectionDialog_doModal(void *dialog, u16 msgId, s32 a, u8 b, u8 c);
BOOL Knife_Message_selectionDialog_isModal(const void *a);
void Knife_Message_selectionDialog_stop(void *a);
BOOL Knife_Message_selectionDialog_update_close(void *a);
BOOL Knife_Message_selectionDialog_update_open(void *a);
}

extern KnifeSelectDialog pauseDialogWindow; // the dialog of the pause menu and of the lobby

#endif
