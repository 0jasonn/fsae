#include "engine/functions.h"
#include "engine/entry_update_api.h"

extern "C" EntryRec data_020df5dc[3];

s32 Entries_ProcessAll() {
    s32 result = 0;
    s32 index = 1;
    EntryRec *entry = data_020df5dc;
    while (entry != NULL) {
        if (entry->flags.mode != 0 && Entry_Update((u8 *)entry) != 0) {
            result = -1;
        }
        if (index < 3) {
            entry = &data_020df5dc[index++];
        } else {
            entry = NULL;
        }
    }
    return result;
}
