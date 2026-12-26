#include "engine/functions.h"
#include "global.h"
#include "types.h"

// Functions in this file (provisional name for a func_ address):
//   Knife_Comm_selectDataTable (0x020ae540): Knife_Comm_selectDataTable, returns one of two rodata tables by the flag

extern "C" const void *Knife_Comm_selectDataTable(s32 unused, s32 flag);
extern const u8 nameEntryUpperCharTable[];
extern const u8 nameEntryLowerCharTable[];

// Knife_Comm_selectDataTable (0x020ae540): returns nameEntryLowerCharTable when flag is set, nameEntryUpperCharTable otherwise
const void *Knife_Comm_selectDataTable(s32 unused, s32 flag) {
    const void *table;

    table = nameEntryUpperCharTable;
    if (flag != 0) {
        table = nameEntryLowerCharTable;
    }
    return table;
}
