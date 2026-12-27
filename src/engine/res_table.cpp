#include "engine/functions.h"
#include "global.h"

// ResTable_Relocate (ResTable_Relocate, provisional name): adds the table address to the table pointer at +4 and to each of
// the u32 offsets the table holds (count at +0).
// Counted table of offsets, addresses after ResTable_Relocate
typedef struct ResOffsetTable {
    u16 count;    // 0x00
    u16 unk_02;
    u32 *offsets; // 0x04
} ResOffsetTable;

extern "C" void ResTable_Relocate(u8 *table);
void ResTable_Relocate(u8 *table) {
    u16 i;
    u32 *offsets;

    *(u32 *)&((ResOffsetTable *)table)->offsets += (u32)table;
    for (i = 0; i < ((ResOffsetTable *)table)->count; i++) {
        offsets = ((ResOffsetTable *)table)->offsets;
        offsets[i] = (u32)(table + offsets[i]);
    }
}
