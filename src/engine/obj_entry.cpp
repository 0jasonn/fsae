#include "engine/functions.h"
#include "global.h"
#include "engine/obj_entry_api.h"

// One entry of the table (0x30 bytes)
typedef struct ObjEntry {
    u8 unk_00[0x24];
    s32 unk_24;
    u32 unk_28;
    u32 unk_2c;
} ObjEntry;

typedef struct ObjEntryTable {
    u8 unk_00[8];
    ObjEntry *entries; // 0x08
} ObjEntryTable;

extern "C" ObjEntryTable data_02186fd0;

// ObjEntry_Get (provisional name): the 0x30-byte entry at index in the table whose base pointer is at +8 of data_02186fd0.
u8 *ObjEntry_Get(u32 index) {
    return (u8 *)&data_02186fd0.entries[index];
}

// ObjEntry_Setup (provisional name): the entry at index gets -1 at +0x24 and the words a and b at +0x28 and +0x2c.
void ObjEntry_Setup(u32 index, u32 a, u32 b) {
    ObjEntry *entry;

    entry = (ObjEntry *)ObjEntry_Get(index);
    entry->unk_24 = -1;
    entry->unk_28 = a;
    entry->unk_2c = b;
}

