#ifndef KNIFE_SUBTASK_DIALOG_BLOCK_H
#define KNIFE_SUBTASK_DIALOG_BLOCK_H

// State of the dialog shown over the screen (bss data_0217e604) and the table of the dialogs.

#include "types.h"
#include "knife/comm/msgscrn.h"

// Palette set, message and sound of a dialog
typedef struct DialogSpec {
    u16 style;  // bits 4..7: palette set
    u16 textId;
    u16 sound;
} DialogSpec;

typedef struct DialogBlock {
    u8 unk_00[4];
    u32 vramSlot;               // 0x04: word saved from data_02117e60, restored by subtask_dialogDelete
    u32 screenExternal;         // 0x08: nonzero when the screen buffer must be sent
    s8 tileX;                   // 0x0c: rectangle of the dialog, in tiles
    s8 tileY;                   // 0x0d
    s8 tileWidth;               // 0x0e
    s8 tileHeight;              // 0x0f
    volatile u32 charsExternal; // 0x10: nonzero when the character buffer must be sent
    u8 unk_14[0x48 - 0x14];
    KnifeMsgScrn scrn;          // 0x48: scrn.screenBuffer is the screen buffer of the dialog
} DialogBlock;

extern DialogBlock data_0217e604;
extern const DialogSpec data_020de9f8[];

#endif
