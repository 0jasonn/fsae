#include "engine/functions.h"
#include "game/zmem.h"
#include "global.h"

// zMalloc / zFree module. The block table at zmemHeap holds a u16 entry count, followed by 4-byte entries {u16 start,
// u16 end} (offsets from the table base). zMalloc is in zmem_malloc.cpp.

// Removes the table entry of block, moving the last entry into its place.
void zFree(void *block) {
    u16 *table = (u16 *)zmemHeap;
    u16 i = 0;
    u16 count = table[0];
    u16 *entry = table + 1;
    u16 offset = (u16)((u8 *)block - (u8 *)table);

    for (; i < count; i++) {
        if (entry[0] == offset) {
            u16 *tbl = (u16 *)zmemHeap;
            u16 *last = (u16 *)zmemHeap - 1 + count * 2;
            entry[0] = last[0];
            last[0] = 0;
            entry[1] = last[1];
            last[1] = 0;
            count--;
            tbl[0] = count;
            return;
        }
        entry += 2;
    }
}
