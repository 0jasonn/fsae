#ifndef ENGINE_ENTRY_UPDATE_API_H
#define ENGINE_ENTRY_UPDATE_API_H

#include "engine/entity.h"

typedef struct EntryFlagWord {
    u32 unk_b0 : 2;
    u32 kind : 3;            // bits 2..4: kind 1 means done
    u32 unk_b5 : 2;
    u32 mode : 3;            // bits 7..9: must be nonzero
    u32 unk_b10 : 22;
} EntryFlagWord;

typedef struct EntryStateWord {
    u32 state : 3;           // low three bits: the entry state
    u32 unk_b3 : 29;
} EntryStateWord;

typedef struct EntryRec {
    u8 unk_00[4];
    EntryFlagWord flags;     // 0x04
    EntryStateWord stateWord; // 0x08
    u8 unk_0c;
    u8 finished;             // 0x0d: set when the timer step reports an error
    u8 unk_0e[0x0a];
    u32 value;               // 0x18
    u8 unk_1c[0x0c];
    s32 delta;               // 0x28
    u8 unk_2c[0x20];
} EntryRec;

extern "C" {
s32 Entry_Update(u8 *entry);
}

#endif
