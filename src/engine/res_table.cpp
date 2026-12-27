#include "engine/functions.h"
#include "global.h"

// Counted table of offsets, addresses after ResTable_Relocate
typedef struct ResOffsetTable {
    u16 count;    // 0x00
    u16 unk_02;
    u32 *offsets; // 0x04
} ResOffsetTable;

extern "C" void ResTable_Relocate(u8 *table);
// Adds the table's address to its offsets pointer and to each of its count offsets. (Provisional name.)
void ResTable_Relocate(u8 *table) {
    u16 i;
    u32 *offsets;

    *(u32 *)&((ResOffsetTable *)table)->offsets += (u32)table;
    for (i = 0; i < ((ResOffsetTable *)table)->count; i++) {
        offsets = ((ResOffsetTable *)table)->offsets;
        offsets[i] = (u32)(table + offsets[i]);
    }
}
