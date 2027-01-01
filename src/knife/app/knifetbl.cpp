#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/vgroup.h"
#include "game/load_lists.h"

// Knife_DataLoad_Tbl_Init (0x02029f10): for each table head, fills in the missing sizes of its entries. The entries of
// one table continue while bit 31 of the key is set.
void Knife_DataLoad_Tbl_Init(void) {
    u32 i;
    DataLoadEntry *entry;
    u32 more;
    s32 size;

    for (i = 0; i < 0x2b; i++) {
        entry = (DataLoadEntry *)dataLoadLists[i];
        if (entry != NULL) {
            do {
                more = (entry->key >> 24) & 0x80;
                if (entry->size == 0) {
                    KnifeApp_getZeldaResource_08dde0(KnifeApp_getInstance(), &size, entry->key & 0xffffff);
                    entry->size = size;
                }
                entry++;
            } while (more != 0);
        }
    }
}

// Knife_objvram_init (0x02029f7c): the same as Knife_DataLoad_Tbl_Init for the 0x92 objvram tables of 8-byte entries.
void Knife_objvram_init(void) {
    u32 i;
    VGroupRequest *entry;
    u32 key;
    s32 size;

    for (i = 0; i < 0x92; i++) {
        entry = (VGroupRequest *)vgroupRequestTable[i]; // the sizes are filled in place
        if (entry != NULL) {
            do {
                key = entry->key;
                if (entry->size == 0) {
                    KnifeApp_getZeldaResource_08dde0(KnifeApp_getInstance(), &size, key & 0xffffff);
                    entry->size = size;
                }
                entry++;
            } while ((key & 0x80000000) != 0);
        }
    }
}
