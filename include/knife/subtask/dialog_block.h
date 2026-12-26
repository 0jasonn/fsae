#ifndef KNIFE_SUBTASK_DIALOG_BLOCK_H
#define KNIFE_SUBTASK_DIALOG_BLOCK_H

// State of the dialog shown over the screen (bss subtaskDialog) and the table of the dialogs. The block also holds the
// root view of the file select screen and the guard words of its two local static views.

#include "types.h"
#include "ui/widget/baseduiview.h"
#include "knife/comm/msgscrn.h"

// Palette set, message and sound of a dialog
typedef struct DialogSpec {
    u16 style;  // bits 4..7: palette set
    u16 textId;
    u16 sound;
} DialogSpec;

typedef struct DialogBlock {
    u32 fileViewGuard;          // 0x00: bit 0 set once fileSelViewStorage is constructed
    u32 vramSlot;               // 0x04: word saved from data_02117e60, restored by subtask_dialogDelete
    u32 screenExternal;         // 0x08: nonzero when the screen buffer must be sent
    s8 tileX;                   // 0x0c: rectangle of the dialog, in tiles
    s8 tileY;                   // 0x0d
    s8 tileWidth;               // 0x0e
    s8 tileHeight;              // 0x0f
    volatile u32 charsExternal; // 0x10: nonzero when the character buffer must be sent
    u32 rootViewGuard;          // 0x14: bit 0 set once rootView is constructed
    basedUIView rootView;       // 0x18: root child view of the file select screen
    KnifeMsgScrn scrn;          // 0x48: scrn.screenBuffer is the screen buffer of the dialog
} DialogBlock;

extern DialogBlock subtaskDialog;
extern const DialogSpec dialogSpecTable[];

#endif
